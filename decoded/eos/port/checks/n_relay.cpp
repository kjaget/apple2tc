// The relay's core in memory with a made-up clock: two games side by side, every limit at its
// value and one above, a slow guest, a host that leaves, codes and keys, and random input from
// both sides (std::mt19937, fixed seeds). Each connection is a MemoryLink pair.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "../net/wire/Frame.hpp"
#include "../net/wire/MemoryLink.hpp"
#include "../net/wire/RelayMessages.hpp"
#include "../relay/RelayCore.hpp"
#include "Require.hpp"

namespace {

using eos::net::Bytes;
using eos::net::ConnId;
using eos::net::LinkEvent;
using eos::net::MemoryLink;
using eos::net::RelayMessage;
using eos::relay::RelayCore;
using eos::relay::RelayEvent;
using eos::relay::RelayLimits;
namespace net = eos::net;

const std::string kKey = "key-of-the-first-host";
const std::string kOtherKey = "key-of-the-other-host";
constexpr ConnId kOne = MemoryLink::kConnection;
constexpr std::uint64_t kStart = 1000000;

// A listening link made of memory pairs.
class Hub final : public net::Link {
public:
  struct Far {
    ConnId id{};
    std::unique_ptr<MemoryLink> link;
  };

  Far connect(const std::string &address) {
    auto pair = MemoryLink::pair();
    const ConnId id = next_++;
    ends_[id] = {std::move(pair.first), address};
    return {id, std::move(pair.second)};
  }

  void poll(std::vector<LinkEvent> &events) override {
    for (auto it = ends_.begin(); it != ends_.end();) {
      std::vector<LinkEvent> mine;
      it->second.link->poll(mine);
      bool closed = false;
      for (LinkEvent &event : mine) {
        event.id = it->first;
        event.peer = it->second.address;
        closed = closed || event.kind == LinkEvent::Kind::kClosed;
        events.push_back(std::move(event));
      }
      if (closed)
        it = ends_.erase(it);
      else
        ++it;
    }
  }
  void send(ConnId id, const Bytes &frame) override {
    const auto it = ends_.find(id);
    if (it != ends_.end())
      it->second.link->send(kOne, frame);
  }
  void close(ConnId id) override {
    const auto it = ends_.find(id);
    if (it == ends_.end())
      return;
    it->second.link->close(kOne);
    ends_.erase(it);
  }
  void setLimits(ConnId id, std::uint32_t receiveFrame, std::size_t outbound) override {
    const auto it = ends_.find(id);
    if (it != ends_.end())
      it->second.link->setLimits(kOne, receiveFrame, outbound);
  }

private:
  struct End {
    std::unique_ptr<MemoryLink> link;
    std::string address;
  };
  std::map<ConnId, End> ends_;
  ConnId next_{1};
};

// A host or a guest: its end of a connection and what it has read and not looked at.
struct Peer {
  ConnId id{};
  std::unique_ptr<MemoryLink> link;
  std::vector<Bytes> frames;
  bool closed{};

  void pull() {
    std::vector<LinkEvent> events;
    link->poll(events);
    for (LinkEvent &event : events) {
      if (event.kind == LinkEvent::Kind::kFrame)
        frames.push_back(std::move(event.frame));
      closed = closed || event.kind == LinkEvent::Kind::kClosed;
    }
  }
  std::vector<Bytes> take() {
    pull();
    std::vector<Bytes> out;
    out.swap(frames);
    return out;
  }
  // The frames without the relay's pings.
  std::vector<Bytes> news() {
    std::vector<Bytes> out;
    for (Bytes &frame : take()) {
      if (frame.size() != 9 || frame[4] != 5)
        out.push_back(std::move(frame));
    }
    return out;
  }
  void send(const Bytes &bytes) {
    link->send(kOne, bytes);
  }
  void send(const RelayMessage &message) {
    send(net::relayFrame(message));
  }
  bool open() {
    pull();
    return !closed;
  }
};

struct World {
  Hub hub;
  RelayCore relay;
  std::uint64_t now{kStart};
  std::vector<RelayEvent> log;
  std::uint32_t addresses{};

  explicit World(const RelayLimits &limits = {}) : relay(hub, {kKey, kOtherKey}, limits) {
    tick();
  }
  void tick(std::uint64_t later = 0) {
    now += later;
    relay.tick(now);
    for (RelayEvent &event : relay.takeEvents())
      log.push_back(std::move(event));
  }
  // An address no other connection of this world has.
  std::string fresh() {
    const std::uint32_t n = ++addresses;
    return "10." + std::to_string(n >> 16U) + "." + std::to_string((n >> 8U) & 255U) + "." +
        std::to_string(n & 255U);
  }
  Peer connect(const std::string &address = {}) {
    Hub::Far far = hub.connect(address.empty() ? fresh() : address);
    Peer peer;
    peer.id = far.id;
    peer.link = std::move(far.link);
    // Only the relay's limits are under test, not those of the far ends.
    peer.link->setLimits(kOne, net::limits::kHostFrame, 64u * 1024u * 1024u);
    tick();
    return peer;
  }
  // The text of the last event of this kind about the connection; empty when there is none.
  std::string why(RelayEvent::Kind kind, ConnId id) const {
    for (auto it = log.rbegin(); it != log.rend(); ++it) {
      if (it->kind == kind && it->connection == id)
        return it->text;
    }
    return {};
  }
};

RelayMessage read(const Bytes &frame) {
  const auto parsed = net::unframe(frame, net::limits::kRelayHostFrame);
  EOS_REQUIRE(parsed);
  const auto message = net::decodeRelay(parsed->type, parsed->content);
  EOS_REQUIRE(message);
  return *message;
}

// "" when the peer was told it is ready; else what it was refused with (it is then closed).
std::string answer(Peer &peer) {
  const std::vector<Bytes> frames = peer.news();
  EOS_REQUIRE(frames.size() == 1);
  const RelayMessage message = read(frames[0]);
  if (const auto *refused = std::get_if<net::RelayRefused>(&message)) {
    EOS_REQUIRE(!peer.open());
    return refused->text;
  }
  EOS_REQUIRE(std::holds_alternative<net::RelayReady>(message) && peer.open());
  return {};
}

Peer ask(World &w, const RelayMessage &message, const std::string &address) {
  Peer peer = w.connect(address);
  peer.send(message);
  w.tick();
  return peer;
}

Peer hostPeer(World &w, const std::string &code, const std::string &address = {}) {
  Peer peer = ask(w, net::RelayHost{net::kRelayProtocol, kKey, code}, address);
  EOS_REQUIRE(answer(peer).empty());
  return peer;
}

struct Guest {
  Peer peer;
  std::uint16_t number{};
};

Guest guestOf(World &w, Peer &host, const std::string &code, const std::string &address = {}) {
  Guest guest;
  const std::string from = address.empty() ? w.fresh() : address;
  guest.peer = ask(w, net::RelayJoin{net::kRelayProtocol, code}, from);
  EOS_REQUIRE(answer(guest.peer).empty());
  const std::vector<Bytes> frames = host.news();
  EOS_REQUIRE(frames.size() == 1);
  const RelayMessage message = read(frames[0]);
  const auto *opened = std::get_if<net::GuestOpened>(&message);
  EOS_REQUIRE(opened && opened->address == from);
  guest.number = opened->guest;
  return guest;
}

std::string joinAnswer(World &w, const std::string &code, const std::string &address = {}) {
  Peer peer = ask(w, net::RelayJoin{net::kRelayProtocol, code}, address);
  return answer(peer);
}

std::string hostAnswer(
    World &w,
    const std::string &key,
    const std::string &code,
    const std::string &address = {}) {
  Peer peer = ask(w, net::RelayHost{net::kRelayProtocol, key, code}, address);
  return answer(peer);
}

// A frame of the game of this size in all (at least 5).
Bytes gameFrame(std::size_t size, std::uint8_t mark = 2) {
  return net::encodeFrame(mark, Bytes(size - 5, mark));
}

// A guest's frame reaches the host of its game, and the host's frame reaches the guest.
void passes(World &w, Peer &host, Guest &guest) {
  const Bytes up = gameFrame(40, 3);
  guest.peer.send(up);
  w.tick();
  const std::vector<Bytes> at = host.news();
  EOS_REQUIRE(at.size() == 1);
  const RelayMessage message = read(at[0]);
  const auto *wrapped = std::get_if<net::GuestFrame>(&message);
  EOS_REQUIRE(wrapped && wrapped->guest == guest.number && wrapped->frame == up);
  const Bytes down = gameFrame(50, 4);
  host.send(net::GuestFrame{guest.number, down});
  w.tick();
  const std::vector<Bytes> back = guest.peer.news();
  EOS_REQUIRE(back.size() == 1 && back[0] == down);
}

Bytes randomGameFrame(std::mt19937 &rng, std::size_t most) {
  Bytes content(rng() % most);
  for (std::uint8_t &byte : content)
    byte = static_cast<std::uint8_t>(rng());
  return net::encodeFrame(static_cast<std::uint8_t>(rng()), content);
}

void testTwoGames() {
  World w;
  std::mt19937 rng(18101U);
  Peer hosts[2] = {hostPeer(w, "AAAAAA"), hostPeer(w, "BBBBBB")};
  std::vector<Guest> guests[2];
  for (int i = 0; i < 3; ++i) {
    guests[0].push_back(guestOf(w, hosts[0], "AAAAAA"));
    guests[1].push_back(guestOf(w, hosts[1], "bbbbbb"));
  }
  // What each end is to get, in order.
  std::vector<Bytes> upSent[2][3], upGot[2][3], downSent[2][3], downGot[2][3];
  std::size_t frames = 0;
  for (int step = 0; step < 400; ++step) {
    for (int g = 0; g < 2; ++g) {
      for (int i = 0; i < 3; ++i) {
        for (std::uint32_t n = rng() % 4; n > 0; --n) {
          upSent[g][i].push_back(randomGameFrame(rng, rng() % 50 == 0 ? 1000 : 200));
          guests[g][i].peer.send(upSent[g][i].back());
        }
        for (std::uint32_t n = rng() % 3; n > 0; --n) {
          const std::size_t most = rng() % 300 == 0 ? net::limits::kHostFrame : 1500;
          downSent[g][i].push_back(randomGameFrame(rng, most));
          hosts[g].send(net::GuestFrame{guests[g][i].number, downSent[g][i].back()});
        }
      }
    }
    w.tick(100);
    for (int g = 0; g < 2; ++g) {
      for (const Bytes &frame : hosts[g].news()) {
        const RelayMessage message = read(frame);
        const auto *wrapped = std::get_if<net::GuestFrame>(&message);
        EOS_REQUIRE(wrapped);
        int i = 0;
        while (i < 3 && guests[g][i].number != wrapped->guest)
          ++i;
        EOS_REQUIRE(i < 3);
        upGot[g][i].push_back(wrapped->frame);
      }
      for (int i = 0; i < 3; ++i) {
        for (Bytes &frame : guests[g][i].peer.news())
          downGot[g][i].push_back(std::move(frame));
      }
    }
  }
  for (int g = 0; g < 2; ++g) {
    EOS_REQUIRE(hosts[g].open());
    for (int i = 0; i < 3; ++i) {
      EOS_REQUIRE(guests[g][i].peer.open());
      EOS_REQUIRE(upGot[g][i] == upSent[g][i] && downGot[g][i] == downSent[g][i]);
      frames += upGot[g][i].size() + downGot[g][i].size();
    }
  }
  std::printf("two games, three guests each: %zu frames whole and in order\n", frames);
}

void testCounts() {
  {
    World w;
    Peer waiting = w.connect();
    w.tick(5000);
    EOS_REQUIRE(waiting.open());
    w.tick(1);
    EOS_REQUIRE(!waiting.open());
  }
  {
    World w;
    std::vector<Peer> hosts;
    for (int i = 0; i < 50; ++i)
      hosts.push_back(hostPeer(w, "G" + std::to_string(10000 + i)));
    EOS_REQUIRE(w.relay.games() == 50);
    EOS_REQUIRE(hostAnswer(w, kKey, "ONEMOR") == "The relay is full.");
  }
  {
    World w;
    Peer host = hostPeer(w, "ABCDEF");
    std::vector<Guest> guests;
    for (int i = 0; i < 8; ++i)
      guests.push_back(guestOf(w, host, "ABCDEF"));
    EOS_REQUIRE(joinAnswer(w, "ABCDEF") == "The relay is full.");
    // A place that is free again is taken, with a new number.
    host.send(net::GuestClosed{guests[0].number});
    w.tick();
    EOS_REQUIRE(!guests[0].peer.open() && host.news().empty());
    EOS_REQUIRE(guestOf(w, host, "ABCDEF").number == 9);
    guests[1].peer.link->close(kOne);
    w.tick();
    const std::vector<Bytes> at = host.news();
    EOS_REQUIRE(at.size() == 1);
    const RelayMessage message = read(at[0]);
    const auto *closed = std::get_if<net::GuestClosed>(&message);
    EOS_REQUIRE(closed && closed->guest == guests[1].number);
  }
  {
    World w;
    std::vector<Peer> peers;
    for (int i = 0; i < 16; ++i)
      peers.push_back(w.connect("192.0.2.1"));
    for (Peer &peer : peers)
      EOS_REQUIRE(peer.open());
    Peer more = w.connect("192.0.2.1");
    EOS_REQUIRE(answer(more) == "The relay is full.");
    for (int i = 0; i < 16; ++i)
      peers.push_back(w.connect("2001:db8:0:1::" + std::to_string(i + 1)));
    Peer same = w.connect("2001:0db8:0000:0001:ffff:ffff:ffff:ffff");
    EOS_REQUIRE(answer(same) == "The relay is full.");
    Peer other = w.connect("2001:db8:0:2::1");
    EOS_REQUIRE(other.open());
  }
  {
    World w;
    std::vector<Peer> peers;
    for (int i = 0; i < 500; ++i)
      peers.push_back(w.connect());
    EOS_REQUIRE(w.relay.connections() == 500);
    for (Peer &peer : peers)
      EOS_REQUIRE(peer.open());
    Peer more = w.connect();
    EOS_REQUIRE(more.open() && more.frames.empty());
    EOS_REQUIRE(answer(peers[0]) == "The relay is full.");
    EOS_REQUIRE(w.relay.connections() == 500);
    for (std::size_t i = 1; i < peers.size(); ++i)
      EOS_REQUIRE(peers[i].open() && peers[i].frames.empty());
  }
  EOS_REQUIRE(eos::relay::countedAddress("::1") == eos::relay::countedAddress("::2"));
  EOS_REQUIRE(
      eos::relay::countedAddress("fe80::1%eth0") == eos::relay::countedAddress("fe80::9%eth1"));
  EOS_REQUIRE(eos::relay::countedAddress("1::") != eos::relay::countedAddress("::1"));
  EOS_REQUIRE(eos::relay::countedAddress("192.0.2.1") == "192.0.2.1");
  std::printf("first message, games, guests, connections: at each limit and one above\n");
}

void testWrongAttempts() {
  const std::string tooMany = "Too many attempts. Try again later.";
  {
    World w;
    Peer host = hostPeer(w, "ABCDEF");
    for (int i = 0; i < 20; ++i)
      EOS_REQUIRE(joinAnswer(w, "WRONG1", "192.0.2.5") == "No game with this code.");
    EOS_REQUIRE(joinAnswer(w, "ABCDEF", "192.0.2.5") == tooMany);
    guestOf(w, host, "ABCDEF", "192.0.2.6");
    w.tick(30000);
    host.send(net::RelayPong{});
    w.tick(29999);
    EOS_REQUIRE(joinAnswer(w, "ABCDEF", "192.0.2.5") == tooMany);
    w.tick(1);
    host.take(); // the silent guest of the other address has been closed
    guestOf(w, host, "ABCDEF", "192.0.2.5");
    // 19 wrong codes, and the twentieth when the first ones are a minute old.
    for (int i = 0; i < 19; ++i)
      EOS_REQUIRE(joinAnswer(w, "WRONG1", "2001:db8::1") == "No game with this code.");
    w.tick(30000);
    host.send(net::RelayPong{});
    w.tick(30000);
    host.send(net::RelayPong{});
    EOS_REQUIRE(joinAnswer(w, "WRONG1", "2001:db8::2") == "No game with this code.");
    host.take();
    guestOf(w, host, "ABCDEF", "2001:db8::3");
  }
  {
    World w;
    const std::string wrong = "not-the-relay-key";
    for (int i = 0; i < 5; ++i)
      EOS_REQUIRE(hostAnswer(w, wrong, "ABCDEF", "192.0.2.7") == "Wrong relay key.");
    EOS_REQUIRE(hostAnswer(w, kKey, "ABCDEF", "192.0.2.7") == tooMany);
    w.tick(599999);
    EOS_REQUIRE(hostAnswer(w, kKey, "ABCDEF", "192.0.2.7") == tooMany);
    w.tick(1);
    EOS_REQUIRE(hostAnswer(w, kKey, "ABCDEF", "192.0.2.7").empty());
  }
  {
    // The addresses of one /64 count as one.
    World w;
    for (int i = 0; i < 20; ++i) {
      const std::string from = "2001:db8:0:3::" + std::to_string(i + 1);
      EOS_REQUIRE(joinAnswer(w, "WRONG1", from) == "No game with this code.");
    }
    EOS_REQUIRE(joinAnswer(w, "WRONG1", "2001:db8:0:3::99") == tooMany);
    EOS_REQUIRE(joinAnswer(w, "WRONG1", "2001:db8:0:4::1") == "No game with this code.");
    for (int i = 0; i < 5; ++i) {
      const std::string from = "2001:db8:0:5::" + std::to_string(i + 1);
      EOS_REQUIRE(hostAnswer(w, "not-the-relay-key", "ABCDEF", from) == "Wrong relay key.");
    }
    EOS_REQUIRE(hostAnswer(w, kKey, "ABCDEF", "2001:db8:0:5::99") == tooMany);
    EOS_REQUIRE(hostAnswer(w, kKey, "ABCDEF", "2001:db8:0:6::1").empty());
  }
  std::printf("wrong codes and wrong keys: at each limit and one above\n");
}

// Strangers that say nothing take every place that is free.
void fill(World &w, std::vector<Peer> &strangers, std::size_t most) {
  while (w.relay.connections() < most)
    strangers.push_back(w.connect());
  EOS_REQUIRE(w.relay.connections() == most);
}

// The strangers that were told the relay is full and closed; the others were told nothing.
std::size_t sentAway(std::vector<Peer> &strangers) {
  std::size_t gone = 0;
  for (Peer &peer : strangers) {
    if (peer.open()) {
      EOS_REQUIRE(peer.frames.empty());
    } else {
      EOS_REQUIRE(answer(peer) == "The relay is full.");
      ++gone;
      peer.frames.clear();
    }
  }
  return gone;
}

void testFull() {
  const std::string full = "The relay is full.";
  {
    // Full of silent strangers, hosts and guests get in, also those who come back.
    RelayLimits limits;
    limits.connections = 8;
    World w(limits);
    std::vector<Peer> strangers;
    fill(w, strangers, 8);
    Peer host = hostPeer(w, "ABCDEF");
    fill(w, strangers, 8);
    Guest guest = guestOf(w, host, "ABCDEF");
    passes(w, host, guest);
    guest.peer.link->close(kOne);
    w.tick();
    EOS_REQUIRE(host.news().size() == 1); // GuestClosed
    fill(w, strangers, 8);
    Guest back = guestOf(w, host, "ABCDEF");
    passes(w, host, back);
    host.link->close(kOne);
    w.tick();
    EOS_REQUIRE(!back.peer.open() && w.relay.games() == 0);
    fill(w, strangers, 8);
    Peer again = hostPeer(w, "ABCDEF");
    EOS_REQUIRE(w.relay.connections() == 8 && w.relay.games() == 1 && again.open());
    // One made room for each of the four.
    std::size_t gone = 0;
    for (Peer &peer : strangers)
      gone += peer.open() ? 0 : 1;
    EOS_REQUIRE(gone == 4);
  }
  // Every connection belongs to a game; then with one stranger among them.
  for (const std::size_t silent : {std::size_t{0}, std::size_t{1}}) {
    RelayLimits limits;
    limits.connections = 4 + silent;
    World w(limits);
    Peer first = hostPeer(w, "AAAAAA");
    Guest one = guestOf(w, first, "AAAAAA");
    Peer second = hostPeer(w, "BBBBBB");
    Guest two = guestOf(w, second, "BBBBBB");
    std::vector<Peer> strangers;
    w.tick(1);
    fill(w, strangers, limits.connections);
    w.tick(1);
    Peer more = w.connect();
    if (silent == 0) {
      EOS_REQUIRE(answer(more) == full);
    } else {
      EOS_REQUIRE(more.open() && more.frames.empty() && sentAway(strangers) == 1);
    }
    EOS_REQUIRE(w.relay.connections() == limits.connections && w.relay.games() == 2);
    passes(w, first, one);
    passes(w, second, two);
  }
  {
    // Over the limit of its address: refused, and nobody makes room for it.
    RelayLimits limits;
    limits.connections = 4;
    limits.connectionsPerAddress = 2;
    World w(limits);
    std::vector<Peer> strangers;
    for (const char *from : {"192.0.2.1", "192.0.2.1", "192.0.2.2", "192.0.2.2"})
      strangers.push_back(w.connect(from));
    Peer more = w.connect("192.0.2.1");
    EOS_REQUIRE(answer(more) == full);
    EOS_REQUIRE(sentAway(strangers) == 0 && w.relay.connections() == 4);
  }
  {
    // Oldest first; one that hosts or joins meanwhile is left out.
    RelayLimits limits;
    limits.connections = 4;
    World w(limits);
    std::vector<Peer> peers;
    for (int i = 0; i < 4; ++i) {
      w.tick(10);
      peers.push_back(w.connect());
    }
    peers[0].send(net::RelayHost{net::kRelayProtocol, kKey, "ABCDEF"});
    w.tick();
    EOS_REQUIRE(answer(peers[0]).empty());
    peers[2].send(net::RelayJoin{net::kRelayProtocol, "ABCDEF"});
    w.tick();
    EOS_REQUIRE(answer(peers[2]).empty());
    const auto next = [&w, &peers] {
      w.tick(10);
      peers.push_back(w.connect());
      EOS_REQUIRE(w.relay.connections() == 4);
    };
    next();
    EOS_REQUIRE(answer(peers[1]) == full && peers[3].open() && peers[4].open());
    next();
    EOS_REQUIRE(answer(peers[3]) == full && peers[4].open() && peers[5].open());
    next();
    EOS_REQUIRE(answer(peers[4]) == full && peers[5].open() && peers[6].open());
    EOS_REQUIRE(peers[0].open() && peers[2].open());
  }
  std::printf("a full relay: the oldest silent connection makes room, no game's ever does\n");
}

// Sends count frames at once; true when the connection is still open after them.
bool flood(World &w, Peer &peer, const Bytes &frame, int count) {
  for (int i = 0; i < count; ++i)
    peer.send(frame);
  w.tick();
  return peer.open();
}

void testRates() {
  {
    World w;
    Peer host = hostPeer(w, "ABCDEF");
    Guest a = guestOf(w, host, "ABCDEF");
    EOS_REQUIRE(flood(w, a.peer, gameFrame(5), 200));
    w.tick(1000);
    EOS_REQUIRE(flood(w, a.peer, gameFrame(5), 50));
    EOS_REQUIRE(!flood(w, a.peer, gameFrame(5), 1));
    EOS_REQUIRE(w.why(RelayEvent::Kind::kClosed, a.peer.id) == "Sent too much.");
    host.take();

    Guest b = guestOf(w, host, "ABCDEF");
    EOS_REQUIRE(flood(w, b.peer, gameFrame(1024), 64));
    w.tick(1000);
    EOS_REQUIRE(flood(w, b.peer, gameFrame(1024), 16));
    EOS_REQUIRE(!flood(w, b.peer, gameFrame(5), 1));
    host.take();

    Guest c = guestOf(w, host, "ABCDEF");
    EOS_REQUIRE(flood(w, c.peer, gameFrame(1028), 1)); // n = 1024
    EOS_REQUIRE(!flood(w, c.peer, gameFrame(1029), 1));
    EOS_REQUIRE(host.open());
  }
  {
    World w;
    Peer host = hostPeer(w, "ABCDEF");
    const Bytes pong = net::relayFrame(net::RelayPong{});
    EOS_REQUIRE(flood(w, host, pong, 1000));
    w.tick(1000);
    EOS_REQUIRE(flood(w, host, pong, 400));
    EOS_REQUIRE(!flood(w, host, pong, 1));
  }
  {
    World w;
    Peer host = hostPeer(w, "ABCDEF");
    // To a guest that is not there: 256 KB each.
    const Bytes large = net::relayFrame(net::GuestFrame{77, gameFrame(256 * 1024 - 11)});
    EOS_REQUIRE(large.size() == 256 * 1024);
    EOS_REQUIRE(flood(w, host, large, 16));
    w.tick(1000);
    EOS_REQUIRE(flood(w, host, large, 2));
    EOS_REQUIRE(!flood(w, host, net::relayFrame(net::RelayPong{}), 1));
  }
  {
    World w;
    Peer host = hostPeer(w, "ABCDEF");
    const std::uint32_t most = net::limits::kRelayHostFrame;
    EOS_REQUIRE(!flood(w, host, net::encodeFrame(70, Bytes(most - 1, 0)), 1));
    EOS_REQUIRE(w.why(RelayEvent::Kind::kClosed, host.id) == "Not a message of a host.");
    Peer next = hostPeer(w, "ABCDEF");
    EOS_REQUIRE(!flood(w, next, net::encodeFrame(70, Bytes(most, 0)), 1));
    EOS_REQUIRE(w.why(RelayEvent::Kind::kClosed, next.id) == "The connection ended.");
  }
  std::printf("frames, bytes and frame sizes of guests and hosts: at each limit and one above\n");
}

void testWaiting() {
  {
    World w;
    Peer host = hostPeer(w, "ABCDEF");
    Guest slow = guestOf(w, host, "ABCDEF");
    Guest other = guestOf(w, host, "ABCDEF");
    for (int i = 0; i < 16; ++i)
      host.send(net::GuestFrame{slow.number, gameFrame(64 * 1024)});
    w.tick();
    EOS_REQUIRE(w.relay.connections() == 3); // 1 MB waits
    host.send(net::GuestFrame{slow.number, gameFrame(5)});
    w.tick();
    w.tick();
    EOS_REQUIRE(w.relay.connections() == 2 && !slow.peer.open());
    const std::vector<Bytes> at = host.news();
    EOS_REQUIRE(at.size() == 1 && std::holds_alternative<net::GuestClosed>(read(at[0])));
    passes(w, host, other);
  }
  // 4 MB to a host that does not read: once exactly full, once a byte more.
  for (const std::size_t over : {std::size_t{0}, std::size_t{1}}) {
    World w;
    Peer host = hostPeer(w, "ABCDEF");
    std::uint64_t pinged = w.now;
    std::vector<Guest> guests;
    for (int i = 0; i < 8; ++i)
      guests.push_back(guestOf(w, host, "ABCDEF"));
    std::size_t waiting = 0;
    const auto tick = [&](std::uint64_t later) {
      w.tick(later);
      if (w.now - pinged >= 5000) {
        pinged = w.now;
        waiting += 9;
      }
    };
    // A guest's frame of size bytes waits for the host as size + 11 bytes.
    const std::size_t target = 4u * 1024u * 1024u + over;
    std::size_t turn = 0;
    while (waiting < target) {
      const std::size_t left = target - waiting;
      const std::size_t size = left >= 2 * 1035 ? 1024 : (left > 1035 ? left / 2 : left) - 11;
      guests[turn % 8].peer.send(gameFrame(size));
      waiting += size + 11;
      ++turn;
      tick(0);
      if (turn % 400 == 0) {
        tick(4000);
        host.send(net::RelayPong{});
      }
    }
    EOS_REQUIRE(waiting == target);
    w.tick();
    EOS_REQUIRE(w.relay.games() == (over == 0 ? 1u : 0u));
  }
  std::printf("waiting to be sent, to a guest and to a host: at each limit and one above\n");
}

void testTimes() {
  {
    World w;
    Peer host = hostPeer(w, "ABCDEF");
    Guest guest = guestOf(w, host, "ABCDEF");
    w.tick(4999);
    EOS_REQUIRE(host.take().empty());
    w.tick(1);
    std::vector<Bytes> at = host.take();
    EOS_REQUIRE(at.size() == 1 && std::holds_alternative<net::RelayPing>(read(at[0])));
    host.send(net::RelayPing{42});
    w.tick();
    at = host.take();
    EOS_REQUIRE(at.size() == 1);
    const RelayMessage message = read(at[0]);
    const auto *pong = std::get_if<net::RelayPong>(&message);
    EOS_REQUIRE(pong && pong->value == 42);
    // The guest was last heard at the start, the host just now.
    w.tick(40000);
    EOS_REQUIRE(guest.peer.open());
    w.tick(1);
    EOS_REQUIRE(!guest.peer.open() && host.open());
    w.tick(4999);
    EOS_REQUIRE(host.open());
    w.tick(1);
    EOS_REQUIRE(!host.open() && w.relay.games() == 0);
  }
  {
    World w;
    const std::uint64_t opened = w.now;
    Peer host = hostPeer(w, "ABCDEF");
    Guest guest = guestOf(w, host, "ABCDEF");
    const std::uint64_t end = opened + 24u * 60u * 60u * 1000u;
    while (w.now < end) {
      const std::uint64_t left = end - w.now;
      w.tick(left < 40000 ? left : 40000);
      host.send(net::RelayPong{});
      guest.peer.send(gameFrame(5));
      w.tick();
      host.take();
    }
    EOS_REQUIRE(w.now == end && host.open() && guest.peer.open());
    w.tick(1);
    EOS_REQUIRE(!host.open() && !guest.peer.open() && w.relay.games() == 0);
  }
  std::printf("silence, pings and the life of a game: at each limit and one above\n");
}

void testGames() {
  World w;
  Peer host = hostPeer(w, "ABCDEF");
  Guest first = guestOf(w, host, "ABCDEF");
  Guest second = guestOf(w, host, "abcdef");
  EOS_REQUIRE(hostAnswer(w, kKey, "ABCDEF") == "This code is in use.");
  EOS_REQUIRE(hostAnswer(w, kOtherKey, "abcdef") == "This code is in use.");
  passes(w, host, first);

  // The key of the game is removed: the game goes on, a new one needs a key that is left.
  w.relay.setKeys({kOtherKey});
  passes(w, host, second);
  guestOf(w, host, "ABCDEF");
  EOS_REQUIRE(hostAnswer(w, kKey, "GHJKMN") == "Wrong relay key.");
  EOS_REQUIRE(hostAnswer(w, kOtherKey, "GHJKMN").empty());
  w.relay.setKeys({kKey, kOtherKey});

  // Other versions, and messages out of place.
  Peer old = ask(w, net::RelayJoin{2, "ABCDEF"}, {});
  EOS_REQUIRE(answer(old) == "This relay has another version.");
  Peer newer = ask(w, net::RelayHost{7, kKey, "PQRSTU"}, {});
  EOS_REQUIRE(answer(newer) == "This relay has another version.");
  Peer odd = ask(w, net::RelayReady{}, {});
  EOS_REQUIRE(!odd.open() && odd.frames.empty());

  // The host leaves: its guests are closed and the code is free.
  host.link->close(kOne);
  w.tick();
  EOS_REQUIRE(!first.peer.open() && !second.peer.open());
  EOS_REQUIRE(joinAnswer(w, "ABCDEF") == "No game with this code.");
  Peer again = hostPeer(w, "ABCDEF");
  Guest back = guestOf(w, again, "ABCDEF");
  EOS_REQUIRE(back.number == 1);

  w.relay.closeAll("The relay stops.");
  w.tick();
  for (Peer *peer : {&again, &back.peer}) {
    const std::vector<Bytes> at = peer->news();
    EOS_REQUIRE(at.size() == 1 && !peer->open());
    const RelayMessage message = read(at[0]);
    const auto *refused = std::get_if<net::RelayRefused>(&message);
    EOS_REQUIRE(refused && refused->text == "The relay stops.");
  }
  EOS_REQUIRE(w.relay.games() == 0 && w.relay.connections() == 0);

  std::size_t opened = 0;
  std::size_t closed = 0;
  for (const RelayEvent &event : w.log) {
    opened += event.kind == RelayEvent::Kind::kGameOpened ? 1 : 0;
    closed += event.kind == RelayEvent::Kind::kGameClosed ? 1 : 0;
    for (const std::string &secret : {kKey, kOtherKey, std::string("ABCDEF")}) {
      EOS_REQUIRE(event.text.find(secret) == std::string::npos);
      EOS_REQUIRE(event.address.find(secret) == std::string::npos);
    }
  }
  EOS_REQUIRE(opened == 3 && closed == 3);
  std::printf("a code twice, a key removed, another version, the host leaves, all closed\n");
}

// The fields the log needs: the index of the key a game was opened with, and the bytes of the
// frames a game took in, from its host and its guests.
void testEventFields() {
  World w;
  Peer host = ask(w, net::RelayHost{net::kRelayProtocol, kOtherKey, "QWERTY"}, {});
  EOS_REQUIRE(answer(host).empty());
  Guest guest = guestOf(w, host, "QWERTY");
  passes(w, host, guest);
  const std::size_t wrapped =
      net::relayFrame(net::GuestFrame{guest.number, gameFrame(50, 4)}).size();
  const std::size_t sent = gameFrame(40, 3).size() + wrapped;

  host.link->close(kOne);
  w.tick();
  bool opened = false;
  bool closed = false;
  for (const RelayEvent &event : w.log) {
    if (event.kind == RelayEvent::Kind::kGameOpened && event.connection == host.id) {
      EOS_REQUIRE(event.key == 1); // kOtherKey is the second key
      opened = true;
    }
    if (event.kind == RelayEvent::Kind::kGameClosed && event.connection == host.id) {
      EOS_REQUIRE(event.bytes == sent);
      closed = true;
    }
  }
  EOS_REQUIRE(opened && closed);
  std::printf("the key index of a game, and the bytes it took in\n");
}

// Changes a recorded frame at random, or makes random bytes.
Bytes mangle(std::mt19937 &rng, const std::vector<Bytes> &recorded) {
  if (rng() % 10 == 0) {
    Bytes noise(1 + rng() % 64);
    for (std::uint8_t &byte : noise)
      byte = static_cast<std::uint8_t>(rng());
    return noise;
  }
  Bytes frame = recorded[rng() % recorded.size()];
  // One in three stays as it was.
  for (std::uint32_t changes = rng() % 3 == 0 ? 0 : 1 + rng() % 4; changes > 0; --changes) {
    const std::uint32_t kind = rng() % 8;
    const std::size_t at = rng() % frame.size();
    if (kind == 0 && frame.size() > 1) {
      frame.erase(frame.begin() + static_cast<std::ptrdiff_t>(at));
    } else if (kind == 1) {
      frame.insert(
          frame.begin() + static_cast<std::ptrdiff_t>(at), static_cast<std::uint8_t>(rng()));
    } else if (at >= 4 || kind == 2) { // the length is changed less often than the rest
      frame[at] = static_cast<std::uint8_t>(rng());
    }
  }
  return frame;
}

// 100000 frames from the hosts' side or the guests' side, beside a game that is left alone.
void testRandom(bool fromHost) {
  World w;
  std::mt19937 rng(fromHost ? 18102U : 18103U);
  Peer calm = hostPeer(w, "CALMCA");
  Guest friendOfCalm = guestOf(w, calm, "CALMCA");

  std::vector<Bytes> recorded;
  if (fromHost) {
    recorded = {
        net::relayFrame(net::RelayHost{net::kRelayProtocol, kKey, "NOISYG"}),
        net::relayFrame(net::GuestFrame{1, gameFrame(30)}),
        net::relayFrame(net::GuestFrame{2, gameFrame(300)}),
        net::relayFrame(net::GuestClosed{1}),
        net::relayFrame(net::RelayPing{1}),
        net::relayFrame(net::RelayPong{1})};
  } else {
    recorded = {
        net::relayFrame(net::RelayJoin{net::kRelayProtocol, "NOISYG"}),
        gameFrame(5),
        gameFrame(60),
        gameFrame(900),
        net::relayFrame(net::RelayPing{1})};
  }

  Peer host;
  Peer noisy;
  std::size_t connections = 0;
  for (int n = 0; n < 100000; ++n) {
    // The connection under test begins as it should, so that the frames reach past the start.
    if (fromHost && (!host.link || host.closed)) {
      host = w.connect();
      host.send(recorded[0]);
      ++connections;
      w.tick();
      EOS_REQUIRE(answer(host).empty());
      guestOf(w, host, "NOISYG");
    } else if (!fromHost) {
      if (!host.link || host.closed)
        host = hostPeer(w, "NOISYG");
      if (!noisy.link || noisy.closed) {
        noisy = w.connect();
        ++connections;
        if (rng() % 4 != 0)
          noisy.send(recorded[0]);
      }
    }
    Peer &target = fromHost ? host : noisy;
    target.send(mangle(rng, recorded));
    w.tick(20);
    target.pull();
    target.frames.clear();
    if (!fromHost) {
      // The host of the noisy game reads and answers.
      host.pull();
      host.frames.clear();
      if (n % 500 == 0)
        host.send(net::RelayPong{});
    }
    if (n % 500 == 0) {
      calm.send(net::RelayPong{});
      passes(w, calm, friendOfCalm);
    }
    EOS_REQUIRE(w.relay.games() <= 2 && w.relay.connections() <= 500);
    w.log.clear();
  }
  passes(w, calm, friendOfCalm);
  std::printf(
      "random frames from %s: 100000 sent over %zu connections, the other game unharmed\n",
      fromHost ? "hosts" : "guests",
      connections);
}

} // namespace

int main() {
  testTwoGames();
  testCounts();
  testFull();
  testWrongAttempts();
  testRates();
  testWaiting();
  testTimes();
  testGames();
  testEventFields();
  testRandom(true);
  testRandom(false);
  std::printf("n_relay: ok\n");
  return 0;
}
