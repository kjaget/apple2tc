#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <variant>
#include <vector>

#include "../game/Game.hpp"

// What the screens of a network game show and ask (P17 3.8). Plain data with its own types:
// frontend/ outside frontend/host/ includes nothing of net/. The host layer (NetPlay) fills
// NetView, keeps the form's fields, and takes the requests each frame. No ImGui.
namespace eos::frontend {

enum class NetPhase { Off, Connecting, Lobby, Playing };
enum class NetPresence { Open, Here, Away };
enum class NetProgress { Playing, Ended, EndedByHost, ComputerStands };
// Why a turn starts (afterTurnStart).
enum class TurnStartWhy { NewGame, NextQuarter, Restart, CatchingUp };

struct NetSeat {
  game::PlayerKind kind{game::PlayerKind::kEmpty};
  std::string name;
  NetPresence presence{NetPresence::Open};
  NetProgress progress{NetProgress::Playing};
};

struct NetLanGame {
  std::string name; // the host's name
  std::string address;
  std::uint8_t mission{};
  std::uint8_t openSeats{};
  bool running{};
  // Who needs an update before the two play together: nobody, this program, or the host's.
  enum class Update { None, Ours, Theirs } update{Update::None};
};

struct NetView {
  NetPhase phase{NetPhase::Off};
  bool host{};
  bool saved{}; // the lobby is of a saved game: Start does not wait for the seats
  bool canRejoin{}; // the Network screen offers "Rejoin"
  std::uint8_t seat{}; // one's own, 0 to 3
  std::string code; // of the lobby
  std::vector<std::string> reach; // lines such as "On this network: 192.168.1.20, port 24642"
  std::array<NetSeat, 4> seats{};
  bool ended{}; // one's own quarter has ended
  bool standIn{}; // a computer plays one's own seat
  int secondsLeft{-1}; // of the turn timer; negative: none
  std::vector<NetLanGame> lanGames;
  std::string message;

  // The form.
  std::string name;
  std::string address;
  std::string joinCode;
  int timerMinutes{0}; // 0: off
  // The relay, "name" or "name:port", for hosting and joining, and the key that hosting needs.
  std::string relay;
  std::string relayKey;
  bool viaRelay{false}; // a lobby is opened on the relay too
  bool joinRelay{false}; // "Join" goes through the relay, not to an address
};

inline constexpr std::size_t kNetCodeLength = 6;
inline constexpr std::size_t kNetAddressMax = 64;
inline constexpr std::size_t kNetKeyMax = 64;

struct OpenLobby {
  game::SetupGame setup;
  int timerMinutes{};
};
struct HostSaved {};
struct Search {
  bool on{};
};
struct Join {
  std::string address; // of the host, or of the relay
  std::string code;
  bool relay{false};
};
struct StartGame {};
struct TakeBack {};
struct EndFor {
  std::uint8_t seat{};
};
struct StandIn {
  std::uint8_t seat{};
};
struct WaitFor {
  std::uint8_t seat{};
};
struct Release {
  std::uint8_t seat{};
};
struct Rejoin {};
struct Leave {};

using NetRequest = std::variant<
    OpenLobby,
    HostSaved,
    Search,
    Join,
    StartGame,
    TakeBack,
    EndFor,
    StandIn,
    WaitFor,
    Release,
    Rejoin,
    Leave>;

} // namespace eos::frontend
