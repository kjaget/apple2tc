#pragma once

#include <string>
#include <variant>
#include <vector>

#include "../game/Controller.hpp"
#include "../state/State.hpp"

namespace eos::app {

// Intents that are not game commands. Save and load are handled by the host
// (it owns the file dialog); the game core never sees a path.
struct SaveRequested {};
struct LoadRequested {};
struct RestartMission {};
struct BackToTitle {};
struct Quit {};

// What a front end asks of the session (P11 3.5). `game::Command` already
// holds SetupGame; the separate alternative lets a screen push it directly.
using Intent = std::variant<
    game::Command,
    game::SetupGame,
    SaveRequested,
    LoadRequested,
    RestartMission,
    BackToTitle,
    Quit>;

struct Intents {
  std::vector<Intent> list;
};

enum class IntentKind {
  kCommand,
  kSetup,
  kNextQuarter,
  kSave,
  kLoad, // a finished load (GameSession::load)
  kLoadRequested, // the host has yet to choose the file
  kRestart,
  kTitle,
  kQuit,
};

struct Outcome {
  bool accepted{};
  // Empty when accepted, except a note for a module placed with a use it could not take
  // ("Placed; Did not activate.. ..."). When refused: the text the status line shows.
  std::string reason;
  IntentKind kind{IntentKind::kCommand};
};

// Owns the game controller and applies intents. No file I/O, no ImGui, no
// SDL, no sound.
class GameSession {
public:
  GameSession() = default;

  // Applies one intent. Save and load intents are the host's: they return accepted, kind
  // kSave or kLoadRequested, and change nothing.
  [[nodiscard]] Outcome apply(const Intent &intent);
  // Applies every intent in order and keeps going after a refusal; one
  // Outcome per intent.
  [[nodiscard]] std::vector<Outcome> apply(const Intents &intents);

  // The bytes the host writes to the chosen file.
  [[nodiscard]] state::SaveResult save() const {
    return controller_.save();
  }
  // Loads bytes the host read. A failed load leaves the state unchanged; the
  // outcome (kind kLoad) names the failure.
  [[nodiscard]] Outcome load(const state::Blob &blob);

  [[nodiscard]] const game::Game &game() const noexcept {
    return controller_.game();
  }
  [[nodiscard]] const game::Controller &controller() const noexcept {
    return controller_;
  }

private:
  game::Controller controller_;
};

// "E 102" style label of a station record, for status lines. The original
// prints "E 100" for the first station (kb/notes/vars.md, station_name $F460,
// hypothesis); the number is taken as 100 + the station's slot (id % 32)
// (hypothesis).
[[nodiscard]] std::string stationLabel(const game::Game &game, std::size_t stationIndex);

} // namespace eos::app
