#pragma once

// The relay's games and limits. A host opens a game under a code, guests join it by the code, and
// the relay passes their frames between them. It works on a listening Link and is given the time;
// it has no sockets, files, threads or clock of its own, and it stores nothing.
//
// How a program uses it:
//
//   ListenOptions options;                      // net/socket/TcpLink.hpp
//   options.receiveLimit = limits.guestFrame;   // a stranger cannot make the relay hold much
//   options.outbound = limits.guestOutbound;
//   options.connections = limits.connections + spare; // so that the core gets the new ones also
//                                                     // when all are taken
//   TcpListener listener(options);              // check ok() and error()
//   RelayCore relay(listener, keys, limits);    // the listener outlives the core
//   loop: relay.tick(nowMs);                    // a clock that never goes back; often, every few
//                                               // milliseconds: it polls the listener
//         log(relay.takeEvents());              // after each tick
//   on a new key file: relay.setKeys(keys);
//   to stop: relay.closeAll("..."); then poll the listener until streams() is 0, or give up
//            after a few seconds.

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "../net/wire/Limits.hpp"
#include "../net/wire/Link.hpp"
#include "../net/wire/RelayMessages.hpp"

namespace eos::relay {

struct RelayLimits {
  std::uint64_t firstMessageMs = 5000;
  std::size_t games = 50;
  std::size_t guestsPerGame = 8;
  // With all of these taken, a new connection takes the place of the oldest one that has not sent
  // its first message; it is refused when every one belongs to a game.
  std::size_t connections = 500;
  std::size_t connectionsPerAddress = 16;
  std::uint32_t wrongCodes = 20; // from one address within the window ...
  std::uint64_t wrongCodesWindowMs = 60000;
  std::uint64_t wrongCodesRefusedMs = 60000; // ... then its joins are refused this long
  std::uint32_t wrongKeys = 5; // the same for keys and hosts
  std::uint64_t wrongKeysWindowMs = 60000;
  std::uint64_t wrongKeysRefusedMs = 600000;
  std::uint32_t guestFrame = net::limits::kClientFrame; // n of a frame from a guest
  std::uint32_t guestFramesPerSecond = 50;
  std::uint32_t guestFrameBurst = 200;
  std::uint32_t guestBytesPerSecond = 16u * 1024u;
  std::uint32_t guestByteBurst = 64u * 1024u;
  std::size_t guestOutbound = 1u * 1024u * 1024u;
  std::uint32_t hostFrame = net::limits::kRelayHostFrame;
  std::uint32_t hostFramesPerSecond = 400;
  std::uint32_t hostFrameBurst = 1000;
  std::uint32_t hostBytesPerSecond = 512u * 1024u;
  std::uint32_t hostByteBurst = 4u * 1024u * 1024u;
  std::size_t hostOutbound = 4u * 1024u * 1024u;
  std::uint64_t silentMs = 45000;
  std::uint64_t pingMs = 5000; // the relay's Ping to a host
  std::uint64_t gameLifeMs = 24u * 60u * 60u * 1000u;
};

// Something for the log. No event holds a key or a code.
struct RelayEvent {
  enum class Kind {
    kConnected, // a connection was accepted: connection, address
    kGameOpened, // connection (the host's), address, game
    kGuestJoined, // connection, address, game, guest
    // The relay turned a connection away and closed it: connection, address, text (what it was
    // told). kClosed does not follow.
    kRefused,
    // A connection ended: connection, address, game and guest (0: none), text (why).
    kClosed,
    kGameClosed, // connection (the host's), address, game, text (why)
  };
  Kind kind{};
  net::ConnId connection{};
  std::string address; // without the port
  std::uint32_t game{}; // from 1, never used twice by one RelayCore; 0: none
  std::uint16_t guest{}; // the number the host knows the guest by; 0: none
  std::size_t key{}; // kGameOpened: the index of the key in the list given to the core
  // kGameClosed: the bytes of the frames taken in for the game, from the host and its guests
  std::uint64_t bytes{};
  std::string text;
};

class RelayCore {
public:
  // keys: what a host must show one of. link: a listener, or anything that acts as one.
  RelayCore(net::Link &link, std::vector<std::string> keys, const RelayLimits &limits = {});

  void tick(std::uint64_t nowMs);

  // For games opened from now on: a running game goes on when its key is removed.
  void setKeys(std::vector<std::string> keys);

  // Sends every connection RelayRefused with the text (printable, at most 255) and closes all.
  void closeAll(const std::string &text);

  // The events since the last call.
  [[nodiscard]] std::vector<RelayEvent> takeEvents();

  [[nodiscard]] std::size_t games() const noexcept {
    return games_.size();
  }
  [[nodiscard]] std::size_t connections() const noexcept {
    return connections_.size();
  }

private:
  enum class Role { kNew, kHost, kGuest };

  struct Connection {
    Role role{Role::kNew};
    std::string address;
    std::string from; // what the limits count the address by
    std::uint64_t opened{};
    std::uint64_t heard{};
    std::uint32_t game{};
    std::uint16_t guest{};
    // Set with the role.
    net::TokenBucket frames{0, 0, 0};
    net::TokenBucket bytes{0, 0, 0};
  };

  struct Game {
    net::ConnId host{};
    std::string code; // in capitals
    std::uint64_t opened{};
    std::uint64_t pinged{};
    std::uint32_t nextGuest{1};
    std::uint64_t bytes{};
    std::map<std::uint16_t, net::ConnId> guests;
  };

  struct Wrong {
    std::vector<std::uint64_t> times;
    std::uint64_t refusedUntil{};
  };
  using WrongMap = std::map<std::string, Wrong>; // by Connection::from

  void opened(const net::LinkEvent &event);
  void received(net::ConnId id, const net::Bytes &frame);
  void first(net::ConnId id, std::uint8_t type, const net::Bytes &content);
  void host(net::ConnId id, const net::RelayHost &message);
  void join(net::ConnId id, const net::RelayJoin &message);
  void fromHost(net::ConnId id, std::uint8_t type, const net::Bytes &content);
  void timers();

  void send(net::ConnId id, const net::RelayMessage &message);
  void refuse(net::ConnId id, const std::string &text);
  // Closes a connection and, with a host's, its game. tellHost: a guest's host is told.
  void drop(net::ConnId id, const std::string &why, bool tellHost = true);
  void
  log(RelayEvent::Kind kind, net::ConnId id, const Connection &connection, const std::string &text);

  [[nodiscard]] bool refusedNow(const WrongMap &map, const std::string &from) const;
  void countWrong(
      WrongMap &map,
      const std::string &from,
      std::uint32_t most,
      std::uint64_t windowMs,
      std::uint64_t refusedMs);
  static void forget(WrongMap &map, std::uint64_t nowMs, std::uint64_t windowMs);

  net::Link &link_;
  std::vector<std::string> keys_;
  RelayLimits limits_;
  std::uint64_t now_{};
  std::uint32_t next_game_{1};
  std::map<net::ConnId, Connection> connections_;
  std::map<std::uint32_t, Game> games_;
  WrongMap wrong_codes_;
  WrongMap wrong_keys_;
  std::vector<RelayEvent> events_;
};

// What the limits count an address by: an IPv6 address by its first 64 bits, any other text as
// it is. A zone ("%...") is left out.
[[nodiscard]] std::string countedAddress(const std::string &address);

} // namespace eos::relay
