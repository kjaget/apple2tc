#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "../data/generated/ui_routes.hpp"
#include "../data/generated/ui_titles.hpp"
#include "../game/Game.hpp"
#include "ViewModel.hpp"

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

// What accepting a menu item does besides (or instead of) navigating.
enum class MenuEffect {
  kNavigate,
  kNextQuarter,
  kSave,
  kRestart,
  kTitle,
};

inline constexpr std::size_t kGameplayPageSize = 8;
inline constexpr game::LegalActionKind kNoAction = static_cast<game::LegalActionKind>(255);

// One menu of a gameplay screen.  The vectors other than `items` may be
// shorter than `items`; a missing entry means "no destination", "no action"
// or "navigate".
struct GameplayMenu {
  std::vector<MenuItem> items;
  std::vector<GameplayScreen> destinations;
  std::vector<game::LegalActionKind> actions;
  std::vector<MenuEffect> effects;
  // Route id of each item that comes from kUiRoutes; empty for other items.
  std::vector<std::string_view> routes;
};

// The kUiRoutes rows whose from_scene is `scene`, in file order.
[[nodiscard]] std::vector<const data::UiRoute *> routesFrom(std::string_view scene);

// Text and state of a kUiRoutes row: its `label` (the caption the screen draws),
// or without one its command, or its destination scene for a plain submenu row;
// blocked rows are marked "blocked:" in the command.
[[nodiscard]] std::string routeLabel(const data::UiRoute &route);
[[nodiscard]] bool routeBlocked(const data::UiRoute &route) noexcept;

// The menu of `screen`.  Reads `game` and `catalog` only; never changes the
// game.  `page` selects the slice of a catalogue list.
[[nodiscard]] GameplayMenu gameplayMenu(
    GameplayScreen screen,
    const game::Game &game,
    const GameplayCatalog &catalog,
    std::size_t page);
[[nodiscard]] std::string gameplayTitle(GameplayScreen screen);

// The rows of kb/ui-titles.tsv for one screen key, indexed by `line` (0 is the
// title).  A key with no row throws std::logic_error.
[[nodiscard]] std::vector<std::string> uiTitleLines(std::string_view screen);
[[nodiscard]] ScreenId gameplayScreenId(GameplayScreen screen, bool rejected);
[[nodiscard]] std::string gameplaySummary(const game::Game &game);
// The list a screen pages through, or nullptr.
[[nodiscard]] const std::vector<std::string> *gameplayPagedList(
    GameplayScreen screen,
    const GameplayCatalog &catalog);
// The screen Escape returns to: the `back` row of kUiRoutes whose from_scene
// is this screen's scene, if any.
[[nodiscard]] std::optional<GameplayScreen> gameplayBack(GameplayScreen screen);
[[nodiscard]] GameplayRouteCount gameplayRouteCount();

} // namespace eos::ui
