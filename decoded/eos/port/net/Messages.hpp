#pragma once

// The messages of a network game (P17 3.5): one struct per message, encode and decode. Every field
// that a decoder reads is checked against its bound before use; a message with bytes left over
// is malformed.

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "../game/Game.hpp"
#include "../state/State.hpp"
#include "Fingerprint.hpp"
#include "Move.hpp"
#include "wire/Bytes.hpp"

namespace eos::net {

// Programs with the same number play together, whatever else differs between them: the host settles
// and its copy counts, so a guest needs only the same messages, the same form of a saved state and
// the same effect of a move. Raise it when one of these changes, and only then; n_compatible fails
// when that was forgotten. 1 asked for the same build, up to version 0.2.
inline constexpr std::uint16_t kProtocol = 2;
inline constexpr std::array<std::uint8_t, 4> kMagic = {'E', 'O', 'S', 'N'};

enum class MessageType : std::uint8_t {
  kHello = 1,
  kCommand = 2,
  kEndQuarter = 3,
  kTakeBack = 4,
  kPing = 5,
  kPong = 6,
  kLeave = 7,
  kRefused = 16,
  kWelcome = 17,
  kRoster = 18,
  kTurnStart = 19,
  kMoveRefused = 20,
  kBye = 21,
};

using Token = std::array<std::uint8_t, 16>;
using GameId = std::array<std::uint8_t, 8>;

// The first four fields of Hello. They never change in any version: a host reads them, and
// answers a different protocol without reading on. The fingerprint only tells builds apart.
struct HelloHeader {
  std::array<std::uint8_t, 4> magic{};
  std::uint16_t protocol{};
  std::string version;
  Fingerprint fingerprint{};
};

struct Hello {
  HelloHeader header;
  std::string code;
  std::string name; // 1 to 18 characters
  Token token{}; // all 0: none
};

struct Command {
  std::uint32_t epoch{};
  std::uint32_t number{}; // from 1 in each epoch
  Move move;
};

struct EndQuarter {
  std::uint32_t epoch{};
  std::uint32_t count{}; // of moves
  std::uint32_t crc{}; // CRC-32 of the client's copy as saved
};

struct TakeBack {
  std::uint32_t epoch{};
};

struct Ping {
  std::uint32_t value{};
};

struct Pong {
  std::uint32_t value{};
};

struct Leave {};

struct Refused {
  std::string text;
};

struct Welcome {
  std::uint8_t seat{}; // 0 to 3
  Token token{};
  GameId gameId{};
};

enum class RosterPhase : std::uint8_t { kLobby, kPlaying, kMissionOver };
enum class Presence : std::uint8_t { kOpen, kHere, kAway };
enum class SeatProgress : std::uint8_t { kPlaying, kEnded, kEndedByHost, kComputerStands };

struct SeatInfo {
  game::PlayerKind kind{};
  game::ComputerLevel level{};
  game::PlayerColor colour{};
  std::string name;
  Presence presence{};
  SeatProgress progress{};
};

struct Roster {
  RosterPhase phase{};
  std::uint8_t quarter{};
  std::array<SeatInfo, 4> seats{};
  std::uint16_t secondsLeft{}; // 65535: no timer
  std::uint8_t mission{}; // below 7
  state::MissionDifficulty difficulty{};
  std::uint8_t rules{}; // rule bits
};

enum class TurnWhy : std::uint8_t { kNewGame, kNextQuarter, kRestart, kCatchingUp };

struct TurnStart {
  std::uint32_t epoch{};
  TurnWhy why{};
  std::vector<std::uint8_t> state; // the state blob (P17 3.6)
  bool ended{};
  std::vector<Move> moves; // the seat's own moves of this quarter
};

struct MoveRefused {
  std::uint32_t epoch{};
  std::uint32_t number{};
  std::string text;
};

struct Bye {
  std::string text;
};

using Message = std::variant<
    Hello,
    Command,
    EndQuarter,
    TakeBack,
    Ping,
    Pong,
    Leave,
    Refused,
    Welcome,
    Roster,
    TurnStart,
    MoveRefused,
    Bye>;

[[nodiscard]] MessageType typeOf(const Message &message);

// The content of the frame (its bytes after the type): frame it with encodeFrame(typeOf, encode).
[[nodiscard]] Bytes encode(const Message &message);

// The message of a frame type and content, or empty when either is refused.
[[nodiscard]] std::optional<Message> decode(std::uint8_t type, const Bytes &content);

// The first four fields of a Hello, read without judging the rest.
[[nodiscard]] std::optional<HelloHeader> decodeHelloHeader(const Bytes &content);

} // namespace eos::net
