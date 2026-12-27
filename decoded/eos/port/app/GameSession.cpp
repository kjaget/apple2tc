#include "GameSession.hpp"

#include <algorithm>
#include <type_traits>
#include <utility>

namespace eos::app {
namespace {

const char *loadErrorText(state::StateError error) {
  switch (error) {
  case state::StateError::kInvalidMagic:
    return "That is not a saved game of this program.";
  case state::StateError::kIncompatibleMajorVersion:
    return "This saved game has a different version.";
  case state::StateError::kTruncated:
    return "The saved game is incomplete.";
  default:
    return "The saved game could not be read.";
  }
}

} // namespace

std::string stationLabel(const game::Game &game, std::size_t stationIndex) {
  return game::stationLabel(game.state(), stationIndex);
}

Outcome GameSession::apply(const Intent &intent) {
  return std::visit(
      [this](const auto &value) -> Outcome {
        using T = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T, game::Command>) {
          const auto result = controller_.process(value);
          return {
              result.allowed,
              result.reason,
              std::holds_alternative<game::NextQuarter>(value) ? IntentKind::kNextQuarter
                                                               : IntentKind::kCommand};
        } else if constexpr (std::is_same_v<T, game::SetupGame>) {
          const auto result = controller_.process(game::Command{value});
          return {result.allowed, result.reason, IntentKind::kSetup};
        } else if constexpr (std::is_same_v<T, SaveRequested>) {
          return {true, {}, IntentKind::kSave};
        } else if constexpr (std::is_same_v<T, LoadRequested>) {
          return {true, {}, IntentKind::kLoadRequested};
        } else if constexpr (std::is_same_v<T, RestartMission>) {
          if (controller_.restart())
            return {true, {}, IntentKind::kRestart};
          return {false, "There is no mission start to return to.", IntentKind::kRestart};
        } else if constexpr (std::is_same_v<T, PlayOn>) {
          if (controller_.playOn())
            return {true, {}, IntentKind::kPlayOn};
          return {false, "The mission has not ended.", IntentKind::kPlayOn};
        } else if constexpr (std::is_same_v<T, BackToTitle>) {
          controller_ = game::Controller{};
          return {true, {}, IntentKind::kTitle};
        } else {
          return {true, {}, IntentKind::kQuit};
        }
      },
      intent);
}

std::vector<Outcome> GameSession::apply(const Intents &intents) {
  std::vector<Outcome> outcomes;
  outcomes.reserve(intents.list.size());
  for (const auto &intent : intents.list)
    outcomes.push_back(apply(intent));
  return outcomes;
}

Outcome GameSession::load(const state::Blob &blob) {
  const auto result = controller_.load(blob);
  if (result)
    return {true, {}, IntentKind::kLoad};
  return {false, loadErrorText(result.error), IntentKind::kLoad};
}

} // namespace eos::app
