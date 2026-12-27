#pragma once

// The messages between the relay server and a host or a guest. They are framed like the game's
// own (Frame.hpp). Every field is checked against its bound; a message with bytes left over is
// malformed, and what is accepted encodes to the same bytes.
//
// A guest and the relay: RelayJoin, then RelayReady or RelayRefused; after RelayReady the two
// exchange the game's own frames, unwrapped. A host and the relay: RelayHost, then RelayReady
// or RelayRefused; after RelayReady only GuestOpened, GuestClosed, GuestFrame, Ping and Pong.

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>

#include "Bytes.hpp"
#include "Limits.hpp"

namespace eos::net {

inline constexpr std::uint16_t kRelayProtocol = 1;

namespace limits {
// n of the largest frame a host sends to the relay: a whole frame of the game, wrapped.
inline constexpr std::uint32_t kRelayHostFrame = kHostFrame + 16;
} // namespace limits

inline constexpr std::size_t kRelayKeyMin = 16;
inline constexpr std::size_t kRelayKeyMax = 64;
inline constexpr std::size_t kRelayCodeLength = 6;
inline constexpr std::size_t kRelayAddressMax = 64;

enum class RelayType : std::uint8_t {
  kPing = 5, // as in the game's messages
  kPong = 6,
  kHost = 64,
  kJoin = 65,
  kReady = 66,
  kRefused = 67,
  kGuestOpened = 68,
  kGuestClosed = 69,
  kGuestFrame = 70,
};

struct RelayHost {
  std::uint16_t protocol{kRelayProtocol};
  std::string key; // 16 to 64 printable characters
  std::string code; // 6 printable characters
};

struct RelayJoin {
  std::uint16_t protocol{kRelayProtocol};
  std::string code;
};

struct RelayReady {};

struct RelayPing {
  std::uint32_t value{};
};

struct RelayPong {
  std::uint32_t value{};
};

struct RelayRefused {
  std::string text; // at most 255 printable characters
};

struct GuestOpened {
  std::uint16_t guest{};
  std::string address; // without the port, at most 64 characters
};

struct GuestClosed {
  std::uint16_t guest{};
};

struct GuestFrame {
  std::uint16_t guest{};
  Bytes frame; // one whole frame of the game: length, type, content
};

using RelayMessage = std::variant<
    RelayHost,
    RelayJoin,
    RelayReady,
    RelayPing,
    RelayPong,
    RelayRefused,
    GuestOpened,
    GuestClosed,
    GuestFrame>;

[[nodiscard]] RelayType typeOf(const RelayMessage &message);

// The content of the frame (its bytes after the type).
[[nodiscard]] Bytes encodeRelay(const RelayMessage &message);

// The whole frame, as Link::send takes it.
[[nodiscard]] Bytes relayFrame(const RelayMessage &message);

// The message of a frame type and content, or empty when either is refused.
[[nodiscard]] std::optional<RelayMessage> decodeRelay(std::uint8_t type, const Bytes &content);

// The protocol number of a RelayHost or RelayJoin content, read without judging the rest, so
// that another version can be told apart from a malformed message.
[[nodiscard]] std::optional<std::uint16_t> relayProtocolOf(const Bytes &content);

} // namespace eos::net
