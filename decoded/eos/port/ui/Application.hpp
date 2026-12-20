#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "../game/Controller.hpp"
#include "../ports/Input.hpp"
#include "ViewModel.hpp"

namespace eos::ui {

// Clock values are monotonic presentation ticks supplied by the host. They
// never participate in game-state or save-state advancement.
using Clock = std::uint64_t;

enum class StartupStage {
  kBoot,
  kOpening,
  kDisplayMode,
  kTitleMenu,
  kMissionChoice,
  kMissionLoading,
  kMissionProfile,
  kPlayerSetup,
  kPlayerTurn,
  kComputerTurn,
  kSettlement,
  kNews,
  kMissionEnd,
  kBlocked,
};

enum class RejectionReason {
  kBlockedRoute,
  kUnsupportedOldGame,
  kInvalidRoute,
  kInvalidInput,
};

struct RejectedCommand {
  RejectionReason reason{RejectionReason::kInvalidInput};
  std::string route;
};

struct DisplayModeChanged {
  DisplayMode mode{DisplayMode::kUnselected};
};

struct ScreenChanged {
  ScreenId screen{ScreenId::kBoot};
};

struct SelectionChanged {
  std::size_t item{};
};

struct NameEdited {
  std::string value;
};

using UiEvent =
    std::variant<DisplayModeChanged, ScreenChanged, SelectionChanged,
                 NameEdited, RejectedCommand>;

struct GameUiCommand {
  game::Command command;
};

using UiCommand = std::variant<GameUiCommand, UiEvent>;

struct StartupRoute {
  std::string id;
  std::string label;
  ScreenId from{ScreenId::kBoot};
  ScreenId to{ScreenId::kBlocked};
  std::optional<std::size_t> value;
  bool blocked{false};
};

[[nodiscard]] const std::vector<StartupRoute>& startupRoutes();

class Application {
 public:
  explicit Application(const game::Game& game, bool oldGameAvailable = false);

  void reset(bool oldGameAvailable = false);
  void syncFromGame();

  [[nodiscard]] StartupStage stage() const noexcept { return stage_; }
  [[nodiscard]] ScreenId screen() const noexcept { return screen_; }
  [[nodiscard]] DisplayMode displayMode() const noexcept { return display_mode_; }
  [[nodiscard]] std::optional<std::size_t> activeItem() const noexcept {
    return active_item_;
  }
  [[nodiscard]] const std::string& pendingName() const noexcept {
    return pending_name_;
  }
  [[nodiscard]] game::PlayerKind pendingType() const noexcept {
    return pending_type_;
  }

  // Names longer than this are rejected while a name is typed.
  static constexpr std::size_t kMaxNameLength = 18;

  [[nodiscard]] std::vector<UiCommand> tick(Clock now);
  [[nodiscard]] std::vector<UiCommand> input(const ports::InputEvent& event);
  // Records a command the host could not carry out; view().rejection shows
  // `route` until the next input.
  void commandRejected(RejectionReason reason, std::string route);
  [[nodiscard]] ScreenView view() const;

 private:
  void setScreen(ScreenId screen, std::vector<UiCommand>& commands);
  void setStage(StartupStage stage, std::vector<UiCommand>& commands);
  void beginPresentationHold(Clock now) noexcept;
  [[nodiscard]] std::vector<UiCommand> reject(
      RejectionReason reason, const std::string& route);
  [[nodiscard]] std::vector<UiCommand> acceptMenuItem(std::size_t item);
  [[nodiscard]] std::vector<UiCommand> moveSelection(bool forward);
  [[nodiscard]] bool typingName() const noexcept {
    return stage_ == StartupStage::kPlayerSetup && editing_player_.has_value();
  }
  void clampSelection() noexcept;

  const game::Game& game_;
  StartupStage stage_{StartupStage::kBoot};
  ScreenId screen_{ScreenId::kBoot};
  DisplayMode display_mode_{DisplayMode::kUnselected};
  std::optional<std::size_t> active_item_{};
  std::optional<std::size_t> editing_player_{};
  game::PlayerKind pending_type_{game::PlayerKind::kHuman};
  std::string pending_name_;
  Clock hold_started_{};
  bool hold_started_valid_{false};
  bool settlement_news_complete_{false};
  bool old_game_available_{false};
  std::optional<std::string> rejection_;
};

}  // namespace eos::ui
