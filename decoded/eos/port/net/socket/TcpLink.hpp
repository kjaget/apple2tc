#pragma once

// TCP as a Link (P17 3.3): TcpListener for a host, TcpConnection for a client. poll, send and
// close never block; the owner calls poll often, also after close, so that what waits goes out.

#include <chrono>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "../wire/Limits.hpp"
#include "../wire/Link.hpp"

namespace eos::net {

inline constexpr std::uint16_t kTcpPort = 24642;
inline constexpr std::uint64_t kConnectMs = 10000;

struct Target {
  std::string host;
  std::uint16_t port{};
};

// "name", "name:port", "[ipv6]", "[ipv6]:port" or a bare IPv6 address. No port: defaultPort.
[[nodiscard]] std::optional<Target> parseTarget(
    const std::string &text,
    std::uint16_t defaultPort = kTcpPort);

class TcpStream; // one connected socket (TcpLink.cpp)

// How a listener listens, when the defaults of a game's host do not do.
struct ListenOptions {
  std::string address; // an address of this machine to listen on; empty: every address
  std::uint16_t port{kTcpPort}; // 0 takes a free port
  std::uint32_t receiveLimit{limits::kClientFrame}; // of each new connection
  std::size_t connections{limits::kConnectionsPerHost}; // at a time
  std::size_t outbound{limits::kOutboundBytes}; // waiting for each new connection
};

// Accepts at most ListenOptions::connections at a time; one more is closed at once. A connection
// closed by close() no longer counts, but is kept until what waits is sent and the other side has
// ended it, 10 s at most. At most twice ListenOptions::connections are kept in all: at that bound a
// new connection takes the place of the one that has been closing the longest.
class TcpListener final : public Link {
public:
  // The streams kept in all, for each of ListenOptions::connections.
  static constexpr std::size_t kStreamsPerConnection = 2;

  // Port 0 takes a free port. receiveLimit is the frame limit of what arrives.
  explicit TcpListener(
      std::uint16_t port = kTcpPort,
      std::uint32_t receiveLimit = limits::kClientFrame);
  // An address is looked up here, which may block: give a numeric one.
  explicit TcpListener(const ListenOptions &options);
  ~TcpListener() override;

  [[nodiscard]] bool ok() const noexcept;
  [[nodiscard]] const std::string &error() const noexcept {
    return error_;
  }
  [[nodiscard]] std::uint16_t port() const noexcept {
    return port_;
  }
  // Connections that are open or still send what waits after close().
  [[nodiscard]] std::size_t streams() const noexcept {
    return streams_.size();
  }

  void poll(std::vector<LinkEvent> &events) override;
  void send(ConnId id, const Bytes &frame) override;
  void close(ConnId id) override;
  void setLimits(ConnId id, std::uint32_t receiveFrame, std::size_t outbound) override;

private:
  struct Listening;
  // Removes the stream that has been closing the longest; false when none is closing.
  bool dropLongestClosing();

  std::unique_ptr<Listening> listening_;
  std::map<ConnId, std::unique_ptr<TcpStream>> streams_;
  std::uint32_t receive_limit_;
  std::size_t connections_;
  std::size_t outbound_;
  std::uint16_t port_{};
  ConnId next_{1};
  std::string error_;
};

// One connection to a host. It reports kOpened when connected, or kClosed when it cannot be;
// error() then says why, for the player to read. What is sent before kOpened is dropped.
class TcpConnection final : public Link {
public:
  static constexpr ConnId kConnection = 1;

  // from: the address of this machine to connect from, numeric; empty: the system chooses.
  explicit TcpConnection(
      const std::string &target,
      std::uint32_t receiveLimit = limits::kHostFrame,
      std::uint64_t timeoutMs = kConnectMs,
      const std::string &from = {});
  ~TcpConnection() override;

  [[nodiscard]] const std::string &error() const noexcept {
    return error_;
  }

  void poll(std::vector<LinkEvent> &events) override;
  void send(ConnId id, const Bytes &frame) override;
  void close(ConnId id) override;

private:
  enum class State { kLookup, kConnecting, kOpen, kFailed, kDone };
  struct Attempt;

  void connectNext();
  void fail(const std::string &text);

  std::unique_ptr<Attempt> attempt_;
  std::unique_ptr<TcpStream> stream_;
  State state_{State::kLookup};
  std::uint32_t receive_limit_;
  std::chrono::steady_clock::time_point deadline_;
  std::string name_; // the target as the player wrote it
  std::string error_;
};

} // namespace eos::net
