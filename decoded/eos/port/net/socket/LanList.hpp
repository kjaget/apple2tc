#pragma once

// The list of games on the local network (P17 T6). A host answers on UDP 24642; a searcher asks
// by broadcast. The caller passes the time and calls poll often. No code travels here.
//
//   question: "EOSL", u8 1, nonce (u32), 0 to 128 bytes of filling
//   answer:   "EOSL", u8 2, nonce, protocol (u16), fingerprint (8), TCP port (u16), mission,
//             open seats, phase (u8 each), host's name (text)
//
// An answer is never longer than its question. Its form up to the protocol never changes, so that
// a program can tell that a host is older or newer.

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../wire/Bytes.hpp"
#include "../wire/Limits.hpp"
#include "Socket.hpp"

namespace eos::net {

inline constexpr std::uint16_t kLanPort = 24642;
inline constexpr std::uint64_t kLanAskMs = 2000;
inline constexpr std::uint64_t kLanDropMs = 6000;
inline constexpr std::uint32_t kLanAnswersPerSecond = 20;
inline constexpr std::size_t kLanQuestionHeader = 9;
inline constexpr std::size_t kLanFilling = 128; // at most
inline constexpr std::size_t kLanNameMax = 18; // as a player's name
inline constexpr std::size_t kLanGamesMax = 64; // listed

struct LanInfo {
  std::uint16_t protocol{};
  std::array<std::uint8_t, 8> fingerprint{};
  std::uint16_t tcpPort{};
  std::uint8_t mission{}; // below 7
  std::uint8_t openSeats{}; // at most 4
  std::uint8_t phase{}; // a RosterPhase: at most 2
  std::string name; // the host's, printable ASCII
};

struct LanGame {
  std::string address; // from the packet; 127.0.0.1 for this machine
  LanInfo info;
  std::uint64_t seenMs{};
};

[[nodiscard]] Bytes encodeLanQuestion(std::uint32_t nonce, std::size_t filling = kLanFilling);
// The nonce, when the bytes are a question.
[[nodiscard]] std::optional<std::uint32_t> readLanQuestion(const Bytes &data);
[[nodiscard]] Bytes encodeLanAnswer(std::uint32_t nonce, const LanInfo &info);
// The game, when the bytes are exactly a well formed answer to this nonce.
[[nodiscard]] std::optional<LanInfo> readLanAnswer(const Bytes &data, std::uint32_t nonce);

class LanHost {
public:
  explicit LanHost(std::uint16_t port = kLanPort);

  [[nodiscard]] bool ok() const noexcept {
    return socket_.valid();
  }
  [[nodiscard]] const std::string &error() const noexcept {
    return error_;
  }
  [[nodiscard]] std::uint16_t port() const noexcept {
    return port_;
  }
  // What answers say from now on. Nothing is answered before the first call. The name is cut to
  // kLanNameMax and what is not printable ASCII becomes '?'.
  void setInfo(const LanInfo &info);
  void poll(std::uint64_t nowMs);

private:
  std::string error_;
  sock::Socket socket_;
  std::uint16_t port_{};
  std::optional<LanInfo> info_;
  std::optional<TokenBucket> answers_;
};

class LanSearch {
public:
  // With loopbackOnly the question goes to 127.0.0.1 alone (checks).
  explicit LanSearch(std::uint16_t port = kLanPort, bool loopbackOnly = false);

  [[nodiscard]] bool ok() const noexcept {
    return socket_.valid();
  }
  [[nodiscard]] const std::string &error() const noexcept {
    return error_;
  }
  // Asks when it is time, reads the answers and drops the games that are silent.
  void poll(std::uint64_t nowMs);
  [[nodiscard]] const std::vector<LanGame> &games() const noexcept {
    return games_;
  }

private:
  void ask();

  std::string error_;
  sock::Socket socket_;
  std::uint16_t port_;
  bool loopback_only_;
  std::uint32_t nonce_{};
  std::optional<std::uint64_t> next_ask_ms_;
  std::vector<std::uint32_t> own_; // this machine's addresses
  std::vector<LanGame> games_;
};

} // namespace eos::net
