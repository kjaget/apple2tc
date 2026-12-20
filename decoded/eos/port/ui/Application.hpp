#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "../game/Controller.hpp"
#include "../ports/Input.hpp"
#include "GameplayMenus.hpp"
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

// The player chose Save Game / Restart; the host carries them out.
struct SaveRequested {};
struct RestartRequested {};

using UiEvent = std::variant<
    DisplayModeChanged,
    ScreenChanged,
    SelectionChanged,
    NameEdited,
    RejectedCommand,
    SaveRequested,
    RestartRequested>;

struct GameUiCommand {
  game::Command command;
};

using UiCommand = std::variant<GameUiCommand, UiEvent>;

// A startup route, built from the kUiRoutes rows of the boot, title, mission,
// player-setup and player-type scenes.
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
  [[nodiscard]] GameplayScreen gameplayScreen() const noexcept {
    return gameplay_;
  }
  [[nodiscard]] std::size_t page() const noexcept {
    return page_;
  }
  [[nodiscard]] static GameplayRouteCount routeCount() {
    return gameplayRouteCount();
  }

  // Generated-list text for the gameplay screens; empty until a host sets it.
  void setCatalog(GameplayCatalog catalog);
  // Shows a gameplay screen directly (a test, or a future host shortcut).
  // Ignored outside the gameplay stages.
  [[nodiscard]] std::vector<UiCommand> openGameplay(GameplayScreen screen);
  // Pages through the screen's catalogue list; empty when there is no page.
  [[nodiscard]] std::vector<UiCommand> pageNext();
  [[nodiscard]] std::vector<UiCommand> pagePrevious();
  // Operands of the LegalAction a gameplay menu item sends when accepted.
  void setActionContext(
      std::size_t player,
      std::size_t subject,
      std::size_t target,
      std::size_t module,
      std::size_t row = 0,
      std::size_t column = 0) noexcept;
  void setAmount(std::uint32_t amount_ticks) noexcept;
  void setOption(std::uint8_t option) noexcept;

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
  [[nodiscard]] std::vector<UiCommand> acceptGameplayItem(std::size_t item);
  [[nodiscard]] std::vector<UiCommand> back();
  void enterGameplay(GameplayScreen next, std::vector<UiCommand> &commands);
  [[nodiscard]] bool inGameplay() const noexcept {
    return stage_ == StartupStage::kPlayerTurn || stage_ == StartupStage::kComputerTurn ||
        stage_ == StartupStage::kMissionEnd;
  }
  [[nodiscard]] GameplayMenu gameplayMenu() const;
  [[nodiscard]] std::vector<MenuItem> currentItems() const;
  [[nodiscard]] game::LegalAction makeAction(game::LegalActionKind kind) const noexcept;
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
  GameplayCatalog catalog_;
  GameplayScreen gameplay_{GameplayScreen::kPlayers};
  std::size_t page_{};
  std::uint8_t quarter_seen_{};
  std::size_t context_player_{};
  std::size_t context_subject_{};
  std::size_t context_target_{};
  std::size_t context_module_{};
  std::size_t context_row_{};
  std::size_t context_column_{};
  std::uint32_t amount_ticks_{};
  std::uint8_t option_{};
  std::optional<game::LegalActionKind> pending_trade_;
};

}  // namespace eos::ui
