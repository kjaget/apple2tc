// TCP links over 127.0.0.1 (P17 T6): 8 connections, 20000 frames of random sizes each way
// (std::mt19937, fixed seeds), a reader that stops, a peer that closes in a frame, frames
// outside the limit, nobody listening, a full send queue, close() with data waiting, closed
// connections that the other side leaves open.
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "../net/socket/Socket.hpp"
#include "../net/socket/TcpLink.hpp"
#include "../net/wire/Frame.hpp"
#include "../net/wire/MemoryLink.hpp"
#include "Require.hpp"

namespace {

using eos::net::Bytes;
using eos::net::ConnId;
using eos::net::LinkEvent;
using eos::net::TcpConnection;
using eos::net::TcpListener;
namespace sock = eos::net::sock;
using Kind = LinkEvent::Kind;
using Clock = std::chrono::steady_clock;

// Runs step until done() is true; fails after 15 s.
void until(const std::function<bool()> &done, const std::function<void()> &step) {
  const auto end = Clock::now() + std::chrono::seconds(15);
  while (!done()) {
    EOS_REQUIRE(Clock::now() < end);
    const auto before = Clock::now();
    step();
    if (Clock::now() - before < std::chrono::microseconds(50))
      std::this_thread::sleep_for(std::chrono::microseconds(200));
  }
}

std::string local(std::uint16_t port) {
  return "127.0.0.1:" + std::to_string(port);
}

// A frame whose type and content follow from the generator.
Bytes randomFrame(std::mt19937 &rng, std::uint32_t limit) {
  std::size_t size = rng() % 1000;
  if (rng() % 100 == 0 || size >= limit)
    size = rng() % limit; // n = size + 1 is at most limit
  if (rng() % 2000 == 0)
    size = limit - 1;
  const auto type = static_cast<std::uint8_t>(rng());
  Bytes content(size);
  std::uint32_t word = static_cast<std::uint32_t>(rng());
  for (std::size_t i = 0; i < size; ++i) {
    content[i] = static_cast<std::uint8_t>(word >> 24U);
    word = word * 1664525U + 1013904223U;
  }
  return eos::net::encodeFrame(type, content);
}

// One direction of one connection: what was sent is what a second generator says arrives.
struct Stream {
  std::mt19937 out;
  std::mt19937 in;
  std::uint32_t limit;
  std::size_t sent{};
  std::size_t received{};
  std::size_t waiting{}; // bytes sent and not received

  Stream(std::uint32_t seed, std::uint32_t frameLimit) : out(seed), in(seed), limit(frameLimit) {}
  template <typename Send>
  void fill(std::size_t count, Send send) {
    while (sent < count && waiting < 512 * 1024) {
      const Bytes frame = randomFrame(out, limit);
      waiting += frame.size();
      ++sent;
      send(frame);
    }
  }
  void take(const Bytes &frame) {
    EOS_REQUIRE(frame == randomFrame(in, limit));
    waiting -= frame.size();
    ++received;
  }
};

struct Client {
  std::unique_ptr<TcpConnection> link;
  ConnId hostId{};
  bool open{};
};

std::vector<Client> connectClients(TcpListener &host, std::size_t count) {
  std::vector<Client> clients(count);
  // One at a time, so that the host's id belongs to the client.
  for (Client &client : clients) {
    client.link = std::make_unique<TcpConnection>(local(host.port()));
    until(
        [&] { return client.open && client.hostId != 0; },
        [&] {
          std::vector<LinkEvent> events;
          client.link->poll(events);
          for (const LinkEvent &event : events) {
            EOS_REQUIRE(event.kind == Kind::kOpened && event.peer == "127.0.0.1");
            client.open = true;
          }
          events.clear();
          host.poll(events);
          for (const LinkEvent &event : events) {
            EOS_REQUIRE(event.kind == Kind::kOpened && event.peer == "127.0.0.1");
            client.hostId = event.id;
          }
        });
  }
  return clients;
}

void testTraffic() {
  constexpr std::size_t kClients = 8;
  constexpr std::size_t kFrames = 20000 / kClients;
  TcpListener host(0);
  EOS_REQUIRE(host.ok() && host.port() != 0);
  std::vector<Client> clients = connectClients(host, kClients);
  std::vector<Stream> up;
  std::vector<Stream> down;
  for (std::uint32_t i = 0; i < kClients; ++i) {
    up.emplace_back(1000 + i, eos::net::limits::kClientFrame);
    down.emplace_back(2000 + i, eos::net::limits::kHostFrame);
  }
  std::size_t received = 0;
  std::vector<LinkEvent> events;
  until(
      [&] { return received == 2 * kClients * kFrames; },
      [&] {
        for (std::size_t i = 0; i < kClients; ++i) {
          up[i].fill(kFrames, [&](const Bytes &f) { clients[i].link->send(1, f); });
          down[i].fill(kFrames, [&](const Bytes &f) { host.send(clients[i].hostId, f); });
          events.clear();
          clients[i].link->poll(events);
          for (const LinkEvent &event : events) {
            EOS_REQUIRE(event.kind == Kind::kFrame);
            down[i].take(event.frame);
            ++received;
          }
        }
        events.clear();
        host.poll(events);
        for (const LinkEvent &event : events) {
          EOS_REQUIRE(event.kind == Kind::kFrame);
          std::size_t i = 0;
          while (i < kClients && clients[i].hostId != event.id)
            ++i;
          EOS_REQUIRE(i < kClients);
          up[i].take(event.frame);
          ++received;
        }
      });
  std::printf("traffic: %zu connections, %zu frames each way\n", kClients, kClients * kFrames);
}

// The reader stops; the sender keeps polling. Then close() with data waiting: all of it
// arrives, then kClosed, and the closing side hears nothing.
void testStoppedReaderAndClose() {
  TcpListener host(0);
  std::vector<Client> clients = connectClients(host, 1);
  const Bytes frame = eos::net::encodeFrame(7, Bytes(200000, 0x5A));
  constexpr std::size_t kFrames = 9; // below the 2 MB of the queue
  for (std::size_t i = 0; i < kFrames; ++i)
    host.send(clients[0].hostId, frame);
  std::vector<LinkEvent> events;
  const auto pause = Clock::now() + std::chrono::milliseconds(300);
  until(
      [&] { return Clock::now() >= pause; },
      [&] {
        host.poll(events);
        EOS_REQUIRE(events.empty());
      });
  host.close(clients[0].hostId);
  std::size_t frames = 0;
  bool closed = false;
  until(
      [&] { return closed; },
      [&] {
        std::vector<LinkEvent> mine;
        clients[0].link->poll(mine);
        for (const LinkEvent &event : mine) {
          if (event.kind == Kind::kFrame) {
            EOS_REQUIRE(!closed && event.frame == frame);
            ++frames;
          } else {
            EOS_REQUIRE(event.kind == Kind::kClosed);
            closed = true;
          }
        }
        host.poll(events);
        EOS_REQUIRE(events.empty());
      });
  EOS_REQUIRE(frames == kFrames);
  EOS_REQUIRE(!clients[0].link->error().empty());
  std::printf("stopped reader, then close: %zu frames whole, then closed\n", frames);
}

// Bytes from a peer that is no TcpConnection: one good frame, then bad ones.
void testRawPeer(const char *what, const Bytes &bytes, bool closeAfter, std::size_t good) {
  TcpListener host(0);
  sock::Socket peer;
  const sock::Connect started = sock::connectTcp(sock::ipv4Address(0x7F000001U, host.port()), peer);
  EOS_REQUIRE(started == sock::Connect::kPending || started == sock::Connect::kDone);
  until([&] { return sock::connectResult(peer) == sock::Connect::kDone; }, [] {});
  std::size_t done = 0;
  EOS_REQUIRE(sock::sendSome(peer, bytes.data(), bytes.size(), done) == sock::Io::kOk);
  EOS_REQUIRE(done == bytes.size());
  if (closeAfter)
    peer.close();
  std::size_t frames = 0;
  bool opened = false;
  bool closed = false;
  until(
      [&] { return closed; },
      [&] {
        std::vector<LinkEvent> events;
        host.poll(events);
        for (const LinkEvent &event : events) {
          EOS_REQUIRE(!closed);
          opened = opened || event.kind == Kind::kOpened;
          frames += event.kind == Kind::kFrame ? 1 : 0;
          closed = event.kind == Kind::kClosed;
        }
      });
  EOS_REQUIRE(opened && frames == good);
  std::printf("%s: %zu frame(s), then closed\n", what, frames);
}

void testBadPeers() {
  const Bytes frame = eos::net::encodeFrame(3, Bytes{1, 2, 3});
  const auto after = [&](const Bytes &tail) {
    Bytes all = frame;
    all.insert(all.end(), tail.begin(), tail.end());
    return all;
  };
  Bytes half = eos::net::encodeFrame(3, Bytes(500, 9));
  half.resize(200);
  testRawPeer("closed in a frame", after(half), true, 1);
  testRawPeer("length 1025 from a client", after({0x01, 0x04, 0, 0}), false, 1);
  testRawPeer("length 0", after({0, 0, 0, 0}), false, 1);
  testRawPeer("length 4294967295", after({0xFF, 0xFF, 0xFF, 0xFF}), false, 1);

  TcpListener host(0);
  std::vector<Client> clients = connectClients(host, 1);
  host.send(clients[0].hostId, eos::net::encodeFrame(1, Bytes(eos::net::limits::kHostFrame, 0)));
  bool closed = false;
  until(
      [&] { return closed; },
      [&] {
        std::vector<LinkEvent> events;
        host.poll(events);
        events.clear();
        clients[0].link->poll(events);
        for (const LinkEvent &event : events) {
          EOS_REQUIRE(event.kind == Kind::kClosed);
          closed = true;
        }
      });
  std::printf("frame above the host's limit: closed\n");
}

// The error of a connection that never opens.
std::string failure(const std::string &target, std::uint64_t timeoutMs) {
  TcpConnection link(target, eos::net::limits::kHostFrame, timeoutMs);
  bool closed = false;
  until(
      [&] { return closed; },
      [&] {
        std::vector<LinkEvent> events;
        link.poll(events);
        for (const LinkEvent &event : events) {
          EOS_REQUIRE(event.kind == Kind::kClosed);
          closed = true;
        }
      });
  return link.error();
}

void testNobody() {
  std::uint16_t port = 0;
  {
    TcpListener host(0);
    port = host.port();
    // A second listener cannot have the port.
    TcpListener second(port);
    EOS_REQUIRE(!second.ok() && !second.error().empty());
  }
  EOS_REQUIRE(
      failure(local(port), eos::net::kConnectMs) ==
      local(port) + " refused the connection. Is the game open there?");
  EOS_REQUIRE(failure(local(port), 0) == "No answer from " + local(port) + ".");
  EOS_REQUIRE(
      failure("127.0.0.1:0", 1000) ==
      "\"127.0.0.1:0\" is not an address. Use name, name:port or [address]:port.");
  std::printf("nobody listening, no answer, not an address: the texts\n");
}

void testTargets() {
  const auto is = [](const char *text, const char *host, std::uint16_t port) {
    const auto target = eos::net::parseTarget(text);
    return target && target->host == host && target->port == port;
  };
  EOS_REQUIRE(is("name", "name", 24642));
  EOS_REQUIRE(is("name:5", "name", 5));
  EOS_REQUIRE(is("[::1]:65535", "::1", 65535));
  EOS_REQUIRE(is("[fe80::2]", "fe80::2", 24642));
  EOS_REQUIRE(is("::1", "::1", 24642));
  for (const char *bad :
       {"", ":1", "a:", "a:0", "a:65536", "a:1x", "a:123456", "[::1", "[::1]x", "[]:2", "a b"})
    EOS_REQUIRE(!eos::net::parseTarget(bad));
  std::printf("targets parsed\n");
}

// The peer does not read: the queue fills and the host ends the connection.
void testFullQueue() {
  TcpListener host(0);
  std::vector<Client> clients = connectClients(host, 1);
  const Bytes frame = eos::net::encodeFrame(1, Bytes(200000, 1));
  std::size_t sent = 0;
  bool closed = false;
  until(
      [&] { return closed; },
      [&] {
        EOS_REQUIRE(sent < 500); // the system's buffers hold far less than 100 MB
        host.send(clients[0].hostId, frame);
        ++sent;
        std::vector<LinkEvent> events;
        host.poll(events);
        for (const LinkEvent &event : events) {
          EOS_REQUIRE(event.kind == Kind::kClosed && event.id == clients[0].hostId);
          closed = true;
        }
      });
  EOS_REQUIRE(sent * frame.size() > eos::net::limits::kOutboundBytes);
  std::printf("full send queue: closed\n");
}

void testConnectionLimit() {
  TcpListener host(0);
  std::vector<Client> clients = connectClients(host, eos::net::limits::kConnectionsPerHost);
  TcpConnection extra(local(host.port()));
  bool closed = false;
  until(
      [&] { return closed; },
      [&] {
        std::vector<LinkEvent> events;
        host.poll(events);
        EOS_REQUIRE(events.empty());
        extra.poll(events);
        for (const LinkEvent &event : events)
          closed = closed || event.kind == Kind::kClosed;
      });
  std::printf("connection %zu: closed at once\n", eos::net::limits::kConnectionsPerHost + 1);
}

// MemoryLink: an end's limits change on an open connection.
void testMemoryLimits() {
  using eos::net::MemoryLink;
  constexpr ConnId kOne = MemoryLink::kConnection;
  const auto drain = [](MemoryLink &link) {
    std::vector<LinkEvent> events;
    link.poll(events);
    return events;
  };
  const Bytes large = eos::net::encodeFrame(1, Bytes(1999, 1)); // n = 2000
  {
    auto ends = MemoryLink::pair();
    drain(*ends.first);
    drain(*ends.second);
    ends.first->setLimits(kOne, 2000, 100000);
    ends.second->send(kOne, large);
    auto events = drain(*ends.first);
    EOS_REQUIRE(events.size() == 1 && events[0].frame == large);
    ends.second->send(kOne, eos::net::encodeFrame(1, Bytes(2000, 1)));
    events = drain(*ends.first);
    EOS_REQUIRE(events.size() == 1 && events[0].kind == Kind::kClosed);
  }
  {
    auto ends = MemoryLink::pair();
    drain(*ends.first);
    drain(*ends.second);
    ends.first->setLimits(kOne, 1024, 2 * large.size());
    ends.first->send(kOne, large);
    ends.first->send(kOne, large);
    EOS_REQUIRE(drain(*ends.second).size() == 2);
    ends.first->send(kOne, large);
    ends.first->send(kOne, large);
    ends.first->send(kOne, eos::net::encodeFrame(1, Bytes{}));
    const auto events = drain(*ends.second);
    EOS_REQUIRE(events.size() == 3 && events.back().kind == Kind::kClosed);
    const auto mine = drain(*ends.first);
    EOS_REQUIRE(mine.size() == 1 && mine[0].kind == Kind::kClosed);
  }
  std::printf("memory link limits changed: followed\n");
}

// Sends the frame from the client; true when the host gets it, false when it closes instead.
bool arrives(TcpListener &host, Client &client, const Bytes &frame) {
  client.link->send(TcpConnection::kConnection, frame);
  bool done = false;
  bool whole = false;
  until(
      [&] { return done; },
      [&] {
        std::vector<LinkEvent> events;
        client.link->poll(events);
        events.clear();
        host.poll(events);
        for (const LinkEvent &event : events) {
          EOS_REQUIRE(event.id == client.hostId);
          whole = event.kind == Kind::kFrame && event.frame == frame;
          EOS_REQUIRE(whole || event.kind == Kind::kClosed);
          done = true;
        }
      });
  return whole;
}

// TcpListener: the limits of one open connection change, the others keep theirs.
void testTcpLimits() {
  TcpListener host(0);
  std::vector<Client> clients = connectClients(host, 3);
  host.setLimits(clients[0].hostId, 2000, eos::net::limits::kOutboundBytes);
  EOS_REQUIRE(arrives(host, clients[0], eos::net::encodeFrame(1, Bytes(1999, 1))));
  EOS_REQUIRE(!arrives(host, clients[0], eos::net::encodeFrame(1, Bytes(2000, 1))));
  EOS_REQUIRE(!arrives(host, clients[1], eos::net::encodeFrame(1, Bytes(1999, 1))));
  // A frame larger than the outbound limit closes the connection.
  host.setLimits(clients[2].hostId, 1024, 1000);
  host.send(clients[2].hostId, eos::net::encodeFrame(1, Bytes(1000, 1)));
  bool closed = false;
  until(
      [&] { return closed; },
      [&] {
        std::vector<LinkEvent> events;
        host.poll(events);
        for (const LinkEvent &event : events) {
          EOS_REQUIRE(event.kind == Kind::kClosed && event.id == clients[2].hostId);
          closed = true;
        }
      });
  std::printf("TCP limits changed on open connections: followed\n");
}

// ListenOptions: one address to listen on, more connections than a game's host takes, its own
// limits for new connections; connections from two addresses of this machine.
void testListenOptions() {
  eos::net::ListenOptions options;
  options.address = "127.0.0.1";
  options.port = 0;
  options.receiveLimit = 3000;
  options.connections = 20;
  TcpListener host(options);
  EOS_REQUIRE(host.ok() && host.port() != 0);
  std::vector<Client> clients = connectClients(host, 17);
  EOS_REQUIRE(arrives(host, clients[16], eos::net::encodeFrame(1, Bytes(2999, 1))));
  for (const char *from : {"127.0.1.1", "127.0.1.2"}) {
    TcpConnection link(local(host.port()), eos::net::limits::kHostFrame, 10000, from);
    std::string seen;
    bool open = false;
    until(
        [&] { return open && !seen.empty(); },
        [&] {
          std::vector<LinkEvent> events;
          link.poll(events);
          for (const LinkEvent &event : events) {
            EOS_REQUIRE(event.kind == Kind::kOpened);
            open = true;
          }
          events.clear();
          host.poll(events);
          for (const LinkEvent &event : events) {
            if (event.kind == Kind::kOpened)
              seen = event.peer;
          }
        });
    EOS_REQUIRE(seen == from);
  }
  eos::net::ListenOptions bad;
  bad.address = "no address";
  bad.port = 0;
  TcpListener refused(bad);
  EOS_REQUIRE(!refused.ok() && !refused.error().empty());
  std::printf("listen options and source addresses: followed\n");
}

// A peer that does nothing by itself: it never reads and never ends the connection.
struct Silent {
  sock::Socket socket;
  ConnId hostId{};
  bool gone{}; // a send failed: the listener no longer has its end
};

Silent connectSilent(TcpListener &host) {
  Silent peer;
  const sock::Connect started =
      sock::connectTcp(sock::ipv4Address(0x7F000001U, host.port()), peer.socket);
  EOS_REQUIRE(started == sock::Connect::kPending || started == sock::Connect::kDone);
  until(
      [&] { return peer.hostId != 0 && sock::connectResult(peer.socket) == sock::Connect::kDone; },
      [&] {
        std::vector<LinkEvent> events;
        host.poll(events);
        for (const LinkEvent &event : events) {
          EOS_REQUIRE(event.kind == Kind::kOpened);
          peer.hostId = event.id;
        }
      });
  return peer;
}

// Polls the listener for a while; nothing must be reported.
void quiet(TcpListener &host, int ms) {
  const auto end = Clock::now() + std::chrono::milliseconds(ms);
  until(
      [&] { return Clock::now() >= end; },
      [&] {
        std::vector<LinkEvent> events;
        host.poll(events);
        EOS_REQUIRE(events.empty());
      });
}

// The client's frame reaches the host and the host's reaches the client.
void bothWays(TcpListener &host, Client &client) {
  const Bytes up = eos::net::encodeFrame(2, Bytes{1, 2, 3});
  const Bytes down = eos::net::encodeFrame(4, Bytes{5, 6});
  client.link->send(TcpConnection::kConnection, up);
  host.send(client.hostId, down);
  bool gotUp = false;
  bool gotDown = false;
  until(
      [&] { return gotUp && gotDown; },
      [&] {
        std::vector<LinkEvent> events;
        host.poll(events);
        for (const LinkEvent &event : events) {
          EOS_REQUIRE(event.kind == Kind::kFrame && event.id == client.hostId && event.frame == up);
          gotUp = true;
        }
        events.clear();
        client.link->poll(events);
        for (const LinkEvent &event : events) {
          EOS_REQUIRE(event.kind == Kind::kFrame && event.frame == down);
          gotDown = true;
        }
      });
}

// The next connection is closed at once, and the listener keeps as many streams as before.
void refusedAtOnce(TcpListener &host) {
  const std::size_t streams = host.streams();
  TcpConnection extra(local(host.port()));
  bool closed = false;
  until(
      [&] { return closed; },
      [&] {
        std::vector<LinkEvent> events;
        host.poll(events);
        EOS_REQUIRE(events.empty());
        extra.poll(events);
        for (const LinkEvent &event : events)
          closed = closed || event.kind == Kind::kClosed;
      });
  EOS_REQUIRE(host.streams() == streams);
}

eos::net::ListenOptions fewConnections(std::size_t connections) {
  eos::net::ListenOptions options;
  options.port = 0;
  options.connections = connections;
  return options;
}

// Closed connections that the other side leaves open fill the bound. A new one is still taken,
// and the one given up is the one closed first.
void testClosingBound() {
  constexpr std::size_t kConnections = 4;
  TcpListener host(fewConnections(kConnections));
  std::vector<Silent> peers;
  for (std::size_t i = 0; i < kConnections; ++i)
    peers.push_back(connectSilent(host));
  // Not the order of opening: the third goes first.
  constexpr std::size_t kFirstClosed = 2;
  for (const std::size_t i : {kFirstClosed, std::size_t{0}, std::size_t{3}, std::size_t{1}}) {
    host.close(peers[i].hostId);
    quiet(host, 2); // no two closed at the same instant
  }
  for (std::size_t i = 0; i < kConnections; ++i) {
    peers.push_back(connectSilent(host));
    host.close(peers.back().hostId);
    quiet(host, 2);
  }
  EOS_REQUIRE(host.streams() == 2 * kConnections);
  std::vector<Client> clients = connectClients(host, 1);
  EOS_REQUIRE(host.streams() == 2 * kConnections);
  bothWays(host, clients[0]);
  // A send fails only to a peer whose other end is gone altogether, not merely shut down.
  const auto probe = [&] {
    for (Silent &peer : peers) {
      const std::uint8_t byte = 0;
      std::size_t done = 0;
      if (!peer.gone && sock::sendSome(peer.socket, &byte, 1, done) == sock::Io::kClosed)
        peer.gone = true;
    }
    quiet(host, 10);
  };
  until([&] { return peers[kFirstClosed].gone; }, probe);
  for (int i = 0; i < 20; ++i)
    probe();
  for (std::size_t i = 0; i < peers.size(); ++i)
    EOS_REQUIRE(peers[i].gone == (i == kFirstClosed));
  std::printf("bound of closing connections: the one closed first made room\n");
}

// Open connections are never given up for a new one.
void testOpenAreKept() {
  constexpr std::size_t kConnections = 6;
  TcpListener host(fewConnections(kConnections));
  std::vector<Client> clients = connectClients(host, 3); // older than all that follow
  std::vector<Silent> peers;
  for (std::size_t i = 0; i < 8 * kConnections; ++i) {
    peers.push_back(connectSilent(host));
    host.close(peers.back().hostId);
    EOS_REQUIRE(host.streams() <= 2 * kConnections);
  }
  quiet(host, 20);
  for (Client &client : clients)
    bothWays(host, client);
  for (Client &client : connectClients(host, kConnections - clients.size()))
    clients.push_back(std::move(client));
  EOS_REQUIRE(host.streams() == 2 * kConnections);
  refusedAtOnce(host);
  for (Client &client : clients)
    bothWays(host, client);
  std::printf("open connections: kept, and one more than all of them closed at once\n");
}

// Below the bound a closed connection still delivers its last frame.
void testLastFrameBelowBound() {
  constexpr std::size_t kConnections = 4;
  TcpListener host(fewConnections(kConnections));
  std::vector<Client> clients = connectClients(host, 1);
  // What it sends is never given to the listener's owner: no poll of the listener before close().
  clients[0].link->send(TcpConnection::kConnection, eos::net::encodeFrame(2, Bytes(100, 2)));
  std::vector<LinkEvent> events;
  clients[0].link->poll(events);
  EOS_REQUIRE(events.empty());
  const Bytes last = eos::net::encodeFrame(7, Bytes(eos::net::limits::kHostFrame - 1, 0x5A));
  for (int i = 0; i < 4; ++i)
    host.send(clients[0].hostId, last);
  host.close(clients[0].hostId); // closed the longest of all
  // Others closing beside it, and a new one: one below the bound.
  std::vector<Silent> peers;
  for (std::size_t i = 0; i < 2 * kConnections - 3; ++i) {
    peers.push_back(connectSilent(host));
    host.close(peers.back().hostId);
  }
  peers.push_back(connectSilent(host));
  const std::size_t kept = host.streams(); // looked at when the frames are read
  quiet(host, 100);
  std::size_t frames = 0;
  bool closed = false;
  until(
      [&] { return closed; },
      [&] {
        std::vector<LinkEvent> mine;
        clients[0].link->poll(mine);
        for (const LinkEvent &event : mine) {
          if (event.kind == Kind::kFrame) {
            EOS_REQUIRE(!closed && event.frame == last);
            ++frames;
          } else {
            EOS_REQUIRE(event.kind == Kind::kClosed);
            closed = true;
          }
        }
        std::vector<LinkEvent> theirs;
        host.poll(theirs);
        EOS_REQUIRE(theirs.empty());
      });
  EOS_REQUIRE(frames == 4);
  EOS_REQUIRE(kept == 2 * kConnections - 1);
  std::printf("below the bound: the last frames arrive whole\n");
}

} // namespace

int main() {
  testMemoryLimits();
  testTcpLimits();
  testListenOptions();
  testTargets();
  testTraffic();
  testStoppedReaderAndClose();
  testBadPeers();
  testNobody();
  testFullQueue();
  testConnectionLimit();
  testClosingBound();
  testOpenAreKept();
  testLastFrameBelowBound();
  std::printf("n_socket: ok\n");
  return 0;
}
