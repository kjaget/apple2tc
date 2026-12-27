// The links through a relay, against a scripted relay in memory: whole games of three through
// both links, and games with one direct and two relay guests, equal to the offline game as in
// n_session; the relay disappears and comes back; each refusal; and a relay that sends wrong
// guest numbers, frames before RelayReady and frames above the limit.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "../net/RelayLink.hpp"
#include "NetGame.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"

namespace {

using namespace eos::checks;
namespace net = eos::net;
using net::Bytes;
using net::LinkEvent;
using Kind = net::LinkEvent::Kind;

const std::string kKey = "a key of the relay, 0123";

// ---------------------------------------------------------------------------------------------
// The relay of the script: it does what a good one does, and what it is told to do instead.

class FakeRelay {
public:
  bool down{}; // no connection can be made
  bool mute{}; // reads and answers nothing
  std::string refuseHost; // the answer to RelayHost instead of RelayReady
  std::string refuseGuest;
  std::string key{kKey};
  std::string code; // of the open game
  unsigned hostDials{}, guestDials{};
  std::vector<std::string> hostCodes; // of every RelayHost

  net::OpenRelay hostOpener() {
    return [this] {
      ++hostDials;
      if (down)
        return net::RelayDial{nullptr, [] { return std::string("The relay is down."); }};
      auto pair = net::MemoryLink::pair(net::limits::kRelayHostFrame, net::kRelayToHostFrame);
      closeHost();
      host_ = std::move(pair.first);
      return net::RelayDial{std::move(pair.second), {}};
    };
  }

  net::OpenRelay guestOpener() {
    return [this] {
      ++guestDials;
      if (down)
        return net::RelayDial{nullptr, [] { return std::string("The relay is down."); }};
      auto pair = net::MemoryLink::pair(net::limits::kClientFrame, net::limits::kHostFrame);
      joining_.push_back(std::move(pair.first));
      return net::RelayDial{std::move(pair.second), {}};
    };
  }

  void tick() {
    if (mute)
      return;
    pollHost();
    pollJoining();
    pollGuests();
  }

  // Ends every connection, as a relay that stops.
  void stop() {
    closeHost();
    for (auto &link : joining_)
      link->close(net::MemoryLink::kConnection);
    joining_.clear();
    for (auto &[number, link] : guests_)
      link->close(net::MemoryLink::kConnection);
    guests_.clear();
  }

  void toHost(const net::RelayMessage &message) {
    rawToHost(net::relayFrame(message));
  }
  void rawToHost(const Bytes &frame) {
    EOS_REQUIRE(host_);
    host_->send(net::MemoryLink::kConnection, frame);
  }
  void rawToGuest(const Bytes &frame) {
    for (auto &link : joining_)
      link->send(net::MemoryLink::kConnection, frame);
    for (auto &[number, link] : guests_)
      link->send(net::MemoryLink::kConnection, frame);
  }

private:
  void closeHost() {
    if (host_)
      host_->close(net::MemoryLink::kConnection);
    host_.reset();
    code.clear();
  }

  static net::RelayMessage read(const Bytes &whole, std::uint32_t limit) {
    const auto frame = net::unframe(whole, limit);
    EOS_REQUIRE(frame);
    const auto message = net::decodeRelay(frame->type, frame->content);
    EOS_REQUIRE(message);
    return *message;
  }

  void pollHost() {
    if (!host_)
      return;
    std::vector<LinkEvent> events;
    host_->poll(events);
    for (const LinkEvent &event : events) {
      if (event.kind == Kind::kClosed) {
        host_.reset();
        code.clear();
        for (auto &[number, link] : guests_)
          link->close(net::MemoryLink::kConnection);
        guests_.clear();
        return;
      }
      if (event.kind != Kind::kFrame)
        continue;
      const auto message = read(event.frame, net::limits::kRelayHostFrame);
      if (const auto *open = std::get_if<net::RelayHost>(&message)) {
        hostCodes.push_back(open->code);
        next_ = 1; // the numbers of a game
        const std::string no = open->key != key ? net::kRelayWrongKey : refuseHost;
        if (!no.empty()) {
          toHost(net::RelayRefused{no});
          closeHost();
          return;
        }
        code = open->code;
        toHost(net::RelayReady{});
      } else if (const auto *closed = std::get_if<net::GuestClosed>(&message)) {
        const auto found = guests_.find(closed->guest);
        if (found != guests_.end()) {
          found->second->close(net::MemoryLink::kConnection);
          guests_.erase(found);
        }
      } else if (const auto *data = std::get_if<net::GuestFrame>(&message)) {
        const auto found = guests_.find(data->guest);
        if (found != guests_.end())
          found->second->send(net::MemoryLink::kConnection, data->frame);
      } else if (const auto *ping = std::get_if<net::RelayPing>(&message)) {
        toHost(net::RelayPong{ping->value});
      } else {
        EOS_REQUIRE(std::holds_alternative<net::RelayPong>(message));
      }
    }
  }

  void pollJoining() {
    for (auto it = joining_.begin(); it != joining_.end();) {
      std::vector<LinkEvent> events;
      (*it)->poll(events);
      bool done = false;
      for (const LinkEvent &event : events) {
        if (event.kind == Kind::kClosed) {
          done = true;
        } else if (event.kind == Kind::kFrame && !done) {
          const auto message = read(event.frame, net::limits::kClientFrame);
          const auto *join = std::get_if<net::RelayJoin>(&message);
          EOS_REQUIRE(join);
          std::string no = refuseGuest;
          if (no.empty() && (!host_ || code != join->code))
            no = net::kRelayNoGame;
          if (!no.empty()) {
            (*it)->send(net::MemoryLink::kConnection, net::relayFrame(net::RelayRefused{no}));
            (*it)->close(net::MemoryLink::kConnection);
          } else {
            const std::uint16_t number = next_++;
            toHost(net::GuestOpened{number, "10.0.0." + std::to_string(number)});
            (*it)->send(net::MemoryLink::kConnection, net::relayFrame(net::RelayReady{}));
            guests_.emplace(number, std::move(*it));
          }
          done = true;
          break;
        }
      }
      it = done ? joining_.erase(it) : std::next(it);
    }
  }

  void pollGuests() {
    for (auto it = guests_.begin(); it != guests_.end();) {
      std::vector<LinkEvent> events;
      it->second->poll(events);
      bool gone = false;
      for (const LinkEvent &event : events) {
        if (event.kind == Kind::kFrame) {
          toHost(net::GuestFrame{it->first, event.frame});
        } else if (event.kind == Kind::kClosed) {
          toHost(net::GuestClosed{it->first});
          gone = true;
        }
      }
      it = gone ? guests_.erase(it) : std::next(it);
    }
  }

  std::unique_ptr<net::MemoryLink> host_;
  std::vector<std::unique_ptr<net::MemoryLink>> joining_;
  std::map<std::uint16_t, std::unique_ptr<net::MemoryLink>> guests_;
  std::uint16_t next_{1};
};

// ---------------------------------------------------------------------------------------------
// A host with its player, maybe a direct guest, and guests through the relay.

struct Table {
  struct Guest {
    std::unique_ptr<net::RelayGuestLink> link; // empty: the host's player or a direct guest
    std::unique_ptr<net::ClientSession> session;
    std::string name;
  };

  FakeRelay relay;
  net::MemoryLink::Pair own = net::MemoryLink::pair();
  net::MemoryLink::Pair direct = net::MemoryLink::pair();
  net::RelayHostLink hostLink{relay.hostOpener(), kKey, ""};
  std::unique_ptr<net::HostSession> host;
  std::vector<Guest> clients;
  std::uint64_t now{1000};

  Table(const eos::game::SetupGame &setup, unsigned seed) {
    host = std::make_unique<net::HostSession>(
        setup,
        randomBytes(seed),
        *own.first,
        std::vector<net::Link *>{direct.first.get(), &hostLink},
        testBuild());
    hostLink.setCode(host->code());
    pump();
  }

  void add(const std::string &name, net::Link &link) {
    Guest guest;
    guest.name = name;
    guest.session = std::make_unique<net::ClientSession>(link, host->code(), name, testBuild());
    clients.push_back(std::move(guest));
    pump();
  }
  void addRelay(const std::string &name) {
    Guest guest;
    guest.name = name;
    guest.link = std::make_unique<net::RelayGuestLink>(relay.guestOpener(), host->code());
    guest.session =
        std::make_unique<net::ClientSession>(*guest.link, host->code(), name, testBuild());
    clients.push_back(std::move(guest));
    pump();
  }
  // A new link and session for a guest of the relay, with its token.
  void rejoin(std::size_t i) {
    Guest &guest = clients[i];
    const net::Token token = guest.session->token();
    guest.link = std::make_unique<net::RelayGuestLink>(relay.guestOpener(), host->code());
    guest.session = std::make_unique<net::ClientSession>(
        *guest.link, host->code(), guest.name, testBuild(), token);
    pump();
  }

  void tickClient(std::size_t i) {
    Guest &guest = clients[i];
    if (guest.link)
      guest.link->setTime(now);
    guest.session->tick(now);
  }
  void tickHost() {
    hostLink.setTime(now);
    host->tick(now);
    if (hostLink.takeCodeInUse() && host->newCode())
      hostLink.setCode(host->code());
  }
  void pump(std::uint64_t step = 1) {
    for (int i = 0; i < 8; ++i) {
      now += step;
      for (std::size_t c = 0; c < clients.size(); ++c)
        tickClient(c);
      relay.tick();
      tickHost();
    }
  }
  // Time goes on in steps that keep everybody heard.
  void wait(std::uint64_t ms) {
    for (std::uint64_t passed = 0; passed < ms; passed += 8000)
      pump(1000);
  }
};

bool hasView(const Table &table, const net::ClientSession &client) {
  return saved(client.game().state()) ==
      saved(net::seatView(table.host->game().state(), client.seat()));
}

// ---------------------------------------------------------------------------------------------
// Whole games.

constexpr unsigned kSeeds = 3;
constexpr unsigned kQuarters = 6;
constexpr unsigned kMoves = 30; // accepted per seat and quarter
constexpr unsigned kAttempts = 3000;

template <typename T, typename = void>
struct NamesStation : std::false_type {};
template <typename T>
struct NamesStation<T, std::void_t<decltype(T::station)>> : std::true_type {};

int stationOf(const Command &command, const GameState &state) {
  return std::visit(
      [&](const auto &value) -> int {
        if constexpr (NamesStation<std::decay_t<decltype(value)>>::value)
          return state.stations.at(value.station).id.value();
        else
          return -1;
      },
      command);
}

void translate(Command &command, int id, const GameState &state) {
  std::visit(
      [&](auto &value) {
        if constexpr (NamesStation<std::decay_t<decltype(value)>>::value) {
          std::size_t i = 0;
          while (i < state.stations.size() && state.stations[i].id.value() != id)
            ++i;
          EOS_REQUIRE(i < state.stations.size());
          value.station = i;
        }
      },
      command);
}

struct Played {
  Command command;
  int station{-1};
};

struct Totals {
  std::size_t quarters{}, moves{}, takeBacks{};
};

// One quarter: random sides act until the host settles, and the result is the offline game's.
void quarter(
    Table &table,
    Controller &offline,
    std::mt19937 &random,
    bool shuttles,
    Totals &totals) {
  const std::size_t people = table.clients.size();
  std::array<std::vector<Played>, kPlayers> played;
  std::array<unsigned, kPlayers> attempts{};
  std::array<bool, kPlayers> tookBack{};
  for (std::size_t p = 0; p < people; ++p) {
    auto &client = *table.clients[p].session;
    EOS_REQUIRE(client.seat() == p && client.hasTurn() && !client.ended());
    EOS_REQUIRE(hasView(table, client));
  }
  const auto before = table.host->game().state().quarter;
  for (unsigned step = 0; table.host->game().state().quarter == before; ++step) {
    EOS_REQUIRE(step < 200000);
    table.now += random() % 20;
    const std::size_t who = random() % (2 * people + 2);
    if (who == 2 * people) {
      table.tickHost();
    } else if (who == 2 * people + 1) {
      table.relay.tick();
    } else if (who >= people) {
      table.tickClient(who - people);
    } else {
      auto &client = *table.clients[who].session;
      if (client.ended())
        continue;
      if (played[who].size() < kMoves && attempts[who] < kAttempts) {
        while (attempts[who] < kAttempts) {
          ++attempts[who];
          const Command command = randomCommand(random, client.game().state(), who, shuttles);
          const GameState state = client.game().state();
          if (!client.apply(command).accepted)
            continue;
          played[who].push_back({command, stationOf(command, state)});
          break;
        }
      } else {
        EOS_REQUIRE(client.endQuarter());
        bool othersPlay = false;
        for (std::size_t q = 0; q < people; ++q)
          othersPlay = othersPlay || !table.clients[q].session->ended();
        if (!tookBack[who] && othersPlay && random() % 3 == 0) {
          tookBack[who] = true;
          ++totals.takeBacks;
          EOS_REQUIRE(client.takeBack());
        }
      }
    }
  }
  table.pump();

  for (std::size_t p = 0; p < people; ++p) {
    for (auto &one : played[p]) {
      translate(one.command, one.station, offline.game().state());
      EOS_REQUIRE(offline.process(one.command));
    }
    totals.moves += played[p].size();
  }
  EOS_REQUIRE(offline.process(Command{NextQuarter{}}));
  ++totals.quarters;
  EOS_REQUIRE(saved(offline.game().state()) == saved(table.host->game().state()));
  for (std::size_t p = 0; p < people; ++p) {
    auto &client = *table.clients[p].session;
    EOS_REQUIRE(client.status() == net::ClientSession::Status::kJoined);
    EOS_REQUIRE(!client.takeRefusal());
    EOS_REQUIRE(hasView(table, client));
  }
  EOS_REQUIRE(table.host->refusedAtSettle() == 0);
  EOS_REQUIRE(table.host->differences() == 0);
}

// The host's player, `direct` guests over a direct link and two through the relay.
struct Game {
  eos::game::SetupGame setup;
  Table table;
  Controller offline;

  Game(unsigned seed, std::size_t direct, bool shuttles)
      : setup(netSetup(seed, 3 + direct, shuttles)), table(setup, seed) {
    table.add(setup.players[0].name, *table.own.second);
    if (direct != 0)
      table.add(setup.players[1].name, *table.direct.second);
    table.addRelay(setup.players[1 + direct].name);
    table.addRelay(setup.players[2 + direct].name);
    EOS_REQUIRE(table.hostLink.state() == net::RelayHostLink::State::kOpen);
    for (const auto &guest : table.clients)
      EOS_REQUIRE(guest.session->status() == net::ClientSession::Status::kJoined);
    EOS_REQUIRE(table.host->start());
    table.pump();
    EOS_REQUIRE(offline.process(Command{setup}));
    EOS_REQUIRE(saved(offline.game().state()) == saved(table.host->game().state()));
    edit(offline, seed);
    EOS_REQUIRE(table.host->replaceStart(saved(offline.game().state())));
    table.pump();
  }
};

void games(std::size_t direct) {
  for (const bool shuttles : {false, true}) {
    Totals totals;
    for (unsigned seed = 0; seed < kSeeds; ++seed) {
      Game game(seed, direct, shuttles);
      std::mt19937 random(7000 + seed);
      for (unsigned q = 0; q < kQuarters; ++q) {
        if (game.offline.game().phase() == Phase::kMissionEnd)
          break;
        quarter(game.table, game.offline, random, shuttles, totals);
      }
    }
    std::cout << "n_relay_link: direct " << direct << ", relay 2, shuttles " << shuttles
              << ": quarters " << totals.quarters << ", moves " << totals.moves << ", take-backs "
              << totals.takeBacks << ", differences 0\n";
    EOS_REQUIRE(totals.moves > 0 && totals.takeBacks > 0);
  }
}

// ---------------------------------------------------------------------------------------------
// The relay disappears and comes back.

void disappears(bool silently) {
  Game game(4, 0, false);
  Table &table = game.table;
  std::mt19937 random(8000);
  Totals totals;
  quarter(table, game.offline, random, false, totals);
  // A move before the relay goes; it stays.
  EOS_REQUIRE(table.clients[1].session->endQuarter());
  table.pump();

  if (silently) {
    table.relay.mute = true;
    // Nothing from the relay for 45 s: a loss for the host's link.
    for (int i = 0; i < 44; ++i)
      table.pump(125);
    EOS_REQUIRE(table.hostLink.state() == net::RelayHostLink::State::kOpen);
    for (int i = 0; i < 2; ++i)
      table.pump(125);
    EOS_REQUIRE(table.hostLink.state() != net::RelayHostLink::State::kOpen);
    table.relay.stop();
    table.relay.mute = false;
    table.relay.down = true;
  } else {
    table.relay.down = true;
    table.relay.stop();
  }
  table.pump();
  EOS_REQUIRE(table.hostLink.state() != net::RelayHostLink::State::kOpen);
  for (std::size_t p = 1; p < 3; ++p) {
    EOS_REQUIRE(table.host->roster().seats[p].presence == net::Presence::kAway);
    EOS_REQUIRE(table.clients[p].session->status() == net::ClientSession::Status::kClosed);
  }
  const unsigned dials = table.relay.hostDials;
  table.wait(30000);
  EOS_REQUIRE(table.relay.hostDials > dials);
  EOS_REQUIRE(table.hostLink.text() == "The relay is down.");
  EOS_REQUIRE(table.clients[0].session->status() == net::ClientSession::Status::kJoined);

  table.relay.down = false;
  table.wait(8000);
  EOS_REQUIRE(table.hostLink.state() == net::RelayHostLink::State::kOpen);
  EOS_REQUIRE(table.relay.code == table.host->code());
  table.rejoin(1);
  table.rejoin(2);
  for (std::size_t p = 1; p < 3; ++p) {
    EOS_REQUIRE(table.clients[p].session->status() == net::ClientSession::Status::kJoined);
    EOS_REQUIRE(table.clients[p].session->seat() == p);
    EOS_REQUIRE(table.host->roster().seats[p].presence == net::Presence::kHere);
  }
  EOS_REQUIRE(table.clients[1].session->ended());
  EOS_REQUIRE(table.clients[1].session->takeBack());
  table.pump();
  quarter(table, game.offline, random, false, totals);
}

// ---------------------------------------------------------------------------------------------
// The links alone.

std::vector<LinkEvent> pollHost(net::RelayHostLink &link, std::uint64_t now) {
  std::vector<LinkEvent> events;
  link.setTime(now);
  link.poll(events);
  return events;
}

std::vector<LinkEvent> pollGuest(net::RelayGuestLink &link, std::uint64_t now) {
  std::vector<LinkEvent> events;
  link.setTime(now);
  link.poll(events);
  return events;
}

const std::string kCode = "ABCDEF";

// A host link that is open.
struct OpenHost {
  FakeRelay relay;
  net::RelayHostLink link{relay.hostOpener(), kKey, kCode};
  std::uint64_t now{1000};

  OpenHost() {
    step();
    step();
    EOS_REQUIRE(link.state() == net::RelayHostLink::State::kOpen && link.text() == "open");
  }
  std::vector<LinkEvent> step(std::uint64_t ms = 1) {
    now += ms;
    auto events = pollHost(link, now);
    relay.tick();
    return events;
  }
};

const Bytes kPingFrame = net::encodeFrame(5, {1, 2, 3, 4});

void guestNumbers() {
  OpenHost host;
  auto &relay = host.relay;
  relay.toHost(net::GuestOpened{7, "10.1.2.3"});
  relay.toHost(net::GuestFrame{7, kPingFrame});
  // Numbers that are not open: nothing happens.
  relay.toHost(net::GuestFrame{8, kPingFrame});
  relay.toHost(net::GuestClosed{9});
  auto events = host.step();
  EOS_REQUIRE(
      events.size() == 2 && events[0].kind == Kind::kOpened && events[0].peer == "10.1.2.3");
  EOS_REQUIRE(events[1].kind == Kind::kFrame && events[1].frame == kPingFrame);
  const net::ConnId first = events[0].id;
  relay.toHost(net::GuestOpened{8, "10.1.2.4"});
  events = host.step();
  EOS_REQUIRE(events.size() == 1);
  const net::ConnId second = events[0].id;
  EOS_REQUIRE(second != first);
  // A closed number gets nothing more.
  host.link.close(first);
  relay.toHost(net::GuestFrame{7, kPingFrame});
  EOS_REQUIRE(host.step().empty());
  EOS_REQUIRE(host.link.state() == net::RelayHostLink::State::kOpen);
  // A number used twice: the relay is broken, and every guest is closed.
  relay.toHost(net::GuestOpened{7, "10.1.2.3"});
  events = host.step();
  EOS_REQUIRE(events.size() == 1 && events[0].kind == Kind::kClosed && events[0].id == second);
  EOS_REQUIRE(host.link.state() == net::RelayHostLink::State::kLost);
  // The numbers begin again after the loss; the ids do not.
  host.step(net::kRelayRetryMs);
  host.step();
  EOS_REQUIRE(host.link.state() == net::RelayHostLink::State::kOpen);
  relay.toHost(net::GuestOpened{7, "10.1.2.3"});
  events = host.step();
  EOS_REQUIRE(events.size() == 1 && events[0].id != first && events[0].id != second);

  // More guests than any host takes: the rest is closed, the link stays.
  std::size_t opened = 0;
  for (std::uint16_t number = 100; number < 300; ++number)
    relay.toHost(net::GuestOpened{number, "x"});
  for (const LinkEvent &event : host.step())
    opened += event.kind == Kind::kOpened ? 1 : 0;
  EOS_REQUIRE(opened > 0 && opened < 200);
  EOS_REQUIRE(host.link.state() == net::RelayHostLink::State::kOpen);
}

void badFramesToHost() {
  const Bytes big = net::encodeFrame(2, Bytes(net::limits::kClientFrame, 0));
  Bytes two = kPingFrame;
  two.insert(two.end(), kPingFrame.begin(), kPingFrame.end());
  Bytes trailing = net::relayFrame(net::GuestClosed{1});
  trailing.push_back(0);
  ++trailing[0];
  const std::vector<Bytes> bad = {
      net::relayFrame(net::GuestFrame{1, big}), // above a guest's limit
      net::relayFrame(net::GuestFrame{1, two}), // not one frame
      net::relayFrame(net::GuestFrame{1, {1, 0}}),
      net::encodeFrame(70, Bytes(net::kRelayToHostFrame, 0)), // above the frame limit
      net::encodeFrame(99, {}),
      net::encodeFrame(2, {0}),
      trailing,
      net::relayFrame(net::RelayHost{net::kRelayProtocol, kKey, kCode}),
      net::relayFrame(net::RelayJoin{net::kRelayProtocol, kCode}),
      net::relayFrame(net::RelayReady{}), // a second one
      Bytes{0, 0, 0, 0, 0},
  };
  for (const Bytes &frame : bad) {
    OpenHost host;
    host.relay.toHost(net::GuestOpened{1, "a"});
    const auto opened = host.step();
    EOS_REQUIRE(opened.size() == 1);
    host.relay.rawToHost(frame);
    const auto events = host.step();
    EOS_REQUIRE(events.size() == 1 && events[0].kind == Kind::kClosed);
    EOS_REQUIRE(events[0].id == opened[0].id);
    EOS_REQUIRE(host.link.state() == net::RelayHostLink::State::kLost);
  }
  // The largest frame of a guest goes through.
  OpenHost host;
  const Bytes largest = net::encodeFrame(2, Bytes(net::limits::kClientFrame - 1, 0));
  host.relay.toHost(net::GuestOpened{1, "a"});
  host.relay.toHost(net::GuestFrame{1, largest});
  const auto events = host.step();
  EOS_REQUIRE(events.size() == 2 && events[1].frame == largest);
}

// A relay that answers RelayHost or RelayJoin with something else first.
void framesBeforeReady() {
  for (const Bytes &frame :
       {net::relayFrame(net::GuestOpened{1, "a"}),
        net::relayFrame(net::GuestFrame{1, kPingFrame}),
        net::relayFrame(net::GuestClosed{1})}) {
    FakeRelay relay;
    net::RelayHostLink link(relay.hostOpener(), kKey, kCode);
    EOS_REQUIRE(pollHost(link, 1000).empty()); // sends RelayHost
    relay.rawToHost(frame);
    EOS_REQUIRE(pollHost(link, 1001).empty());
    EOS_REQUIRE(link.state() == net::RelayHostLink::State::kLost);
  }
  for (const Bytes &frame :
       {kPingFrame,
        net::encodeFrame(19, {0, 0, 0, 0}),
        net::relayFrame(net::GuestClosed{1}),
        net::encodeFrame(19, Bytes(net::limits::kHostFrame, 0))}) { // above the limit
    FakeRelay relay;
    relay.mute = true;
    net::RelayGuestLink link(relay.guestOpener(), kCode);
    EOS_REQUIRE(pollGuest(link, 1000).empty()); // sends RelayJoin
    relay.rawToGuest(frame);
    const auto events = pollGuest(link, 1001);
    EOS_REQUIRE(events.size() == 1 && events[0].kind == Kind::kClosed);
    EOS_REQUIRE(link.state() == net::RelayGuestLink::State::kClosed && !link.text().empty());
  }
}

void hostRefusals() {
  // The wrong key: once, and never again.
  {
    FakeRelay relay;
    relay.key = "another key of the relay";
    net::RelayHostLink link(relay.hostOpener(), kKey, kCode);
    pollHost(link, 1000);
    relay.tick();
    pollHost(link, 1001);
    EOS_REQUIRE(link.state() == net::RelayHostLink::State::kWrongKey);
    EOS_REQUIRE(link.text() == net::kRelayWrongKey);
    for (std::uint64_t now = 2000; now < 200000; now += 1000)
      pollHost(link, now);
    EOS_REQUIRE(relay.hostDials == 1);
  }
  // A key that no relay takes is not sent at all.
  for (const std::string &key : {std::string("short"), std::string(65, 'k')}) {
    FakeRelay relay;
    net::RelayHostLink link(relay.hostOpener(), key, kCode);
    pollHost(link, 1000);
    EOS_REQUIRE(link.state() == net::RelayHostLink::State::kWrongKey && relay.hostDials == 0);
  }
  // Every other refusal: again every 5 s.
  for (const char *text :
       {net::kRelayFull, net::kRelayTooMany, net::kRelayOtherVersion, net::kRelayNoGame}) {
    FakeRelay relay;
    relay.refuseHost = text;
    net::RelayHostLink link(relay.hostOpener(), kKey, kCode);
    pollHost(link, 1000);
    relay.tick();
    pollHost(link, 1001);
    EOS_REQUIRE(link.state() == net::RelayHostLink::State::kLost && link.text() == text);
    pollHost(link, 1000 + net::kRelayRetryMs);
    EOS_REQUIRE(relay.hostDials == 1);
    pollHost(link, 1001 + net::kRelayRetryMs);
    EOS_REQUIRE(relay.hostDials == 2 && link.text() == "connecting");
    relay.refuseHost.clear();
    relay.tick();
    pollHost(link, 1002 + net::kRelayRetryMs);
    EOS_REQUIRE(link.state() == net::RelayHostLink::State::kOpen);
  }
  // No answer within 10 s.
  {
    FakeRelay relay;
    relay.mute = true;
    net::RelayHostLink link(relay.hostOpener(), kKey, kCode);
    pollHost(link, 1000);
    pollHost(link, 999 + net::kRelayAnswerMs);
    EOS_REQUIRE(link.state() == net::RelayHostLink::State::kConnecting);
    pollHost(link, 1000 + net::kRelayAnswerMs);
    EOS_REQUIRE(link.state() == net::RelayHostLink::State::kLost && !link.text().empty());
  }
  // The relay's Ping is answered.
  {
    OpenHost host;
    host.relay.toHost(net::RelayPing{5});
    EOS_REQUIRE(host.step().empty());
    for (int i = 0; i < 100; ++i)
      host.step(1000);
    EOS_REQUIRE(host.link.state() == net::RelayHostLink::State::kOpen);
    EOS_REQUIRE(host.relay.hostDials == 1);
  }
}

void codeInUse() {
  const auto setup = netSetup(1, 3, false);
  // In the lobby with no guest: five new codes, then the last one every 5 s.
  {
    Table table(setup, 1);
    table.relay.stop();
    table.relay.hostCodes.clear();
    table.relay.refuseHost = net::kRelayCodeInUse;
    const std::string first = table.host->code();
    table.wait(24000);
    const auto &codes = table.relay.hostCodes;
    EOS_REQUIRE(codes.size() >= 1 + net::kRelayNewCodes);
    std::size_t changes = 0;
    for (std::size_t i = 1; i < codes.size(); ++i)
      changes += codes[i] != codes[i - 1] ? 1 : 0;
    EOS_REQUIRE(changes <= net::kRelayNewCodes && table.host->code() != first);
    table.wait(60000);
    EOS_REQUIRE(codes.back() == table.host->code());
    changes = 0;
    for (std::size_t i = 1; i < codes.size(); ++i)
      changes += codes[i] != codes[i - 1] ? 1 : 0;
    EOS_REQUIRE(changes == net::kRelayNewCodes);
    table.relay.refuseHost.clear();
    table.wait(8000);
    EOS_REQUIRE(table.hostLink.state() == net::RelayHostLink::State::kOpen);
    EOS_REQUIRE(table.relay.code == table.host->code());
  }
  // After a guest has joined the code stays, also when the guest has left again.
  {
    Table table(setup, 2);
    table.add(setup.players[0].name, *table.own.second);
    EOS_REQUIRE(table.host->newCode()); // the host's own player does not count
    table.hostLink.setCode(table.host->code());
    table.pump();
    table.addRelay(setup.players[1].name);
    table.clients[1].session->leave();
    table.pump();
    const std::string code = table.host->code();
    EOS_REQUIRE(!table.host->newCode());
    table.relay.stop();
    table.relay.refuseHost = net::kRelayCodeInUse;
    const unsigned dials = table.relay.hostDials;
    table.wait(30000);
    EOS_REQUIRE(table.host->code() == code && table.relay.hostDials > dials + 1);
    EOS_REQUIRE(
        table.hostLink.text() == net::kRelayCodeInUse || table.hostLink.text() == "connecting");
  }
}

void guestRefusals() {
  for (const char *text :
       {net::kRelayNoGame, net::kRelayFull, net::kRelayTooMany, net::kRelayOtherVersion}) {
    FakeRelay relay;
    relay.refuseGuest = text;
    net::RelayGuestLink link(relay.guestOpener(), kCode);
    EOS_REQUIRE(pollGuest(link, 1000).empty());
    relay.tick();
    const auto events = pollGuest(link, 1001);
    EOS_REQUIRE(events.size() == 1 && events[0].kind == Kind::kClosed);
    EOS_REQUIRE(link.text() == text);
    EOS_REQUIRE(pollGuest(link, 100000).empty() && relay.guestDials == 1);
  }
  {
    FakeRelay relay;
    relay.mute = true;
    net::RelayGuestLink link(relay.guestOpener(), kCode);
    pollGuest(link, 1000);
    EOS_REQUIRE(pollGuest(link, 999 + net::kRelayAnswerMs).empty());
    const auto events = pollGuest(link, 1000 + net::kRelayAnswerMs);
    EOS_REQUIRE(events.size() == 1 && events[0].kind == Kind::kClosed && !link.text().empty());
  }
  {
    FakeRelay relay;
    relay.down = true;
    net::RelayGuestLink link(relay.guestOpener(), kCode);
    const auto events = pollGuest(link, 1000);
    EOS_REQUIRE(events.size() == 1 && link.text() == "The relay is down.");
  }
  {
    FakeRelay relay;
    net::RelayGuestLink link(relay.guestOpener(), "ABC");
    EOS_REQUIRE(pollGuest(link, 1000).size() == 1 && relay.guestDials == 0);
  }
}

} // namespace

int main() {
  games(0);
  games(1);
  disappears(false);
  disappears(true);
  std::cout << "n_relay_link: the relay disappears and comes back\n";
  hostRefusals();
  guestRefusals();
  codeInUse();
  std::cout << "n_relay_link: refusals\n";
  guestNumbers();
  badFramesToHost();
  framesBeforeReady();
  std::cout << "n_relay_link: a broken relay\n";
  std::cout << "n_relay_link passed\n";
  return 0;
}
