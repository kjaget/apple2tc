// TCP links over 127.0.0.1 (P17 T6): 8 connections, 20000 frames of random sizes each way
// (std::mt19937, fixed seeds), a reader that stops, a peer that closes in a frame, frames
// outside the limit, nobody listening, a full send queue, close() with data waiting.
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

} // namespace

int main() {
  testTargets();
  testTraffic();
  testStoppedReaderAndClose();
  testBadPeers();
  testNobody();
  testFullQueue();
  testConnectionLimit();
  std::printf("n_socket: ok\n");
  return 0;
}
