#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "Application.hpp"

namespace eos::ui {

// Semantic counterparts of the in-game routes in kb/ui-routes.tsv.  The
// adapter maps these values to pixels and host input; no Apple II coordinate or
// address is part of this interface.
enum class GameplayScreen {
  kPlayers,
  kPlayerChoice,
  kTools,
  kStations,
  kStationGrid,
  kStationClass,
  kStationLifePower,
  kStationPlacement,
  kModuleList,
  kModuleAction,
  kModuleUse,
  kCommerce,
  kResearch,
  kResearchGoal,
  kCharge,
  kProbes,
  kWorldChoice,
  kShuttle,
  kShuttleLoad,
  kGoodies,
  kBank,
  kLoan,
  kTradeModules,
  kTradeTechnology,
  kTradeCash,
  kTradePartner,
  kTradeResult,
  kView,
  kMissionProfile,
  kClassLibrary,
  kOrbitLibrary,
  kModuleLibrary,
  kActivityLibrary,
  kNews,
  kWhoWinning,
  kStationSummary,
  kModuleSummary,
  kIncomeSummary,
  kSettlement,
  kMissionEnd,
  kMessage,
  kTitle,
};

// Generated-list text is supplied separately from routing.  Hosts populate
// this from generated KB data, while tests may provide an empty catalogue.
struct GameplayCatalog {
  std::vector<std::string> missions;
  std::vector<std::string> classes;
  std::vector<std::string> modules;
  std::vector<std::string> activities;
  std::vector<std::string> worlds;
  std::vector<std::string> news;
};

struct GameplayRouteCount {
  std::size_t screens{};
  std::size_t routes{};
};

// Presents gameplay and owns only presentation navigation.  Every accepted
// selection either navigates or sends a semantic P9 command through Controller.
class GamePresenter {
 public:
  explicit GamePresenter(game::Controller& controller,
                         GameplayCatalog catalog = {});

  [[nodiscard]] ScreenView view() const;
  [[nodiscard]] GameplayScreen screen() const noexcept { return screen_; }
  [[nodiscard]] std::optional<std::size_t> activeItem() const noexcept {
    return active_item_;
  }
  [[nodiscard]] const std::optional<RejectedCommand>& rejection() const noexcept {
    return rejection_;
  }
  [[nodiscard]] const game::Controller& controller() const noexcept {
    return controller_;
  }

  // Show the canonical main screen.  This is called automatically by the
  // constructor after setup; it is not a state-mutating test convenience.
  void afterSetup();
  void open(GameplayScreen screen);
  void moveSelection(int delta);
  [[nodiscard]] bool select();
  [[nodiscard]] bool select(std::size_t item);

  [[nodiscard]] bool pageNext();
  [[nodiscard]] bool pagePrevious();

  void setActionContext(std::size_t player, std::size_t subject,
                        std::size_t target, std::size_t module,
                        std::size_t row = 0, std::size_t column = 0) noexcept;
  void setAmount(std::uint32_t amount_ticks) noexcept;
  void setOption(std::uint8_t option) noexcept;
  [[nodiscard]] std::size_t page() const noexcept { return page_; }
  [[nodiscard]] static GameplayRouteCount routeCount() noexcept;

 private:
  struct Menu {
    std::vector<MenuItem> items;
    std::vector<GameplayScreen> destinations;
    std::vector<game::LegalActionKind> actions;
  };

  [[nodiscard]] Menu menuFor(GameplayScreen screen) const;
  [[nodiscard]] ScreenId screenId() const;
  [[nodiscard]] std::string titleFor(GameplayScreen screen) const;
  [[nodiscard]] std::vector<std::string> detailsFor(
      GameplayScreen screen) const;
  [[nodiscard]] std::vector<MenuItem> pageItems(
      const std::vector<std::string>& source) const;
  [[nodiscard]] bool invokeAction(game::LegalActionKind kind);
  [[nodiscard]] bool reject(RejectionReason reason);
  void clampSelection();
  void enter(GameplayScreen next);
  [[nodiscard]] game::LegalAction makeAction(
      game::LegalActionKind kind) const noexcept;

  game::Controller& controller_;
  GameplayCatalog catalog_;
  GameplayScreen screen_{GameplayScreen::kPlayers};
  std::optional<std::size_t> active_item_{};
  std::optional<RejectedCommand> rejection_;
  std::size_t page_{};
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
