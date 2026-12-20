#include "GameplayMenus.hpp"

#include <algorithm>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace eos::ui {
namespace {

using S = GameplayScreen;
using A = game::LegalActionKind;

// Scene names as kb/ui-routes.tsv spells them, mapped to the port's screens.
// The TSV names a few scenes two ways (station-class and class-list,
// life-power and station-life-power, shuttle and shuttles).
struct SceneName {
  std::string_view name;
  GameplayScreen screen;
};

constexpr SceneName kScenes[] = {
    {"players", S::kPlayers},
    {"player-choice", S::kPlayerChoice},
    {"tools", S::kTools},
    {"stations", S::kStations},
    {"station-grid", S::kStationGrid},
    {"station-class", S::kStationClass},
    {"class-list", S::kStationClass},
    {"life-power", S::kStationLifePower},
    {"station-life-power", S::kStationLifePower},
    {"station-placement", S::kStationPlacement},
    {"module-list", S::kModuleList},
    {"module-action", S::kModuleAction},
    {"module-use", S::kModuleUse},
    {"commerce", S::kCommerce},
    {"research", S::kResearch},
    {"charge", S::kCharge},
    {"probes", S::kProbes},
    {"world-choice", S::kWorldChoice},
    {"shuttle", S::kShuttle},
    {"shuttles", S::kShuttle},
    {"shuttle-load", S::kShuttleLoad},
    {"goodies", S::kGoodies},
    {"bank", S::kBank},
    {"loan", S::kLoan},
    {"trade-modules", S::kTradeModules},
    {"trade-technology", S::kTradeTechnology},
    {"trade-cash", S::kTradeCash},
    {"trade-partner", S::kTradePartner},
    {"trade-result", S::kTradeResult},
    {"view", S::kView},
    {"mission-profile", S::kMissionProfile},
    {"class-library", S::kClassLibrary},
    {"orbit-library", S::kOrbitLibrary},
    {"module-library", S::kModuleLibrary},
    {"activity-library", S::kActivityLibrary},
    {"news", S::kNews},
    {"who-winning", S::kWhoWinning},
    {"station-summary", S::kStationSummary},
    {"module-summary", S::kModuleSummary},
    {"income-summary", S::kIncomeSummary},
    {"message", S::kMessage},
    {"settlement", S::kSettlement},
    {"mission-end", S::kMissionEnd},
    {"title", S::kTitle},
};

std::optional<GameplayScreen> screenForScene(std::string_view name) {
  for (const auto &scene : kScenes) {
    if (scene.name == name) {
      return scene.screen;
    }
  }
  return std::nullopt;
}

constexpr std::string_view kBlockedPrefix = "blocked:";
constexpr std::string_view kSubmenu = "submenu";
constexpr std::string_view kNoLabel = "-";

// The captions of rows [`first`, `last`) of the rows that leave `scene`.  A row
// the menu shows is selectable here even where the route itself is blocked: the
// game decides when the item is chosen.
std::vector<MenuItem> rowItems(std::string_view scene, std::size_t first, std::size_t last) {
  std::vector<MenuItem> result;
  const auto rows = routesFrom(scene);
  for (std::size_t i = first; i < last && i < rows.size(); ++i) {
    result.push_back({routeLabel(*rows[i]), true});
  }
  return result;
}

GameplayMenu plain(
    std::vector<MenuItem> items,
    std::vector<GameplayScreen> destinations,
    std::vector<game::LegalActionKind> actions = {}) {
  GameplayMenu menu;
  menu.items = std::move(items);
  menu.destinations = std::move(destinations);
  menu.actions = std::move(actions);
  return menu;
}

MenuEffect routeEffect(const data::UiRoute &route) {
  if (route.command == "save") {
    return MenuEffect::kSave;
  }
  if (route.command == "restart") {
    return MenuEffect::kRestart;
  }
  if (route.command == "title") {
    return MenuEffect::kTitle;
  }
  return MenuEffect::kNavigate;
}

// A menu made of the kUiRoutes rows [`first`, `last`) that leave `scene`: each
// item shows the row's label, leads to its `to_scene` and has its effect.
GameplayMenu routeMenu(
    std::string_view scene,
    GameplayScreen self,
    std::size_t first = 0,
    std::size_t last = std::numeric_limits<std::size_t>::max()) {
  GameplayMenu menu;
  const auto rows = routesFrom(scene);
  for (std::size_t i = first; i < last && i < rows.size(); ++i) {
    const data::UiRoute *route = rows[i];
    menu.items.push_back({routeLabel(*route), !routeBlocked(*route)});
    menu.destinations.push_back(screenForScene(route->to_scene).value_or(self));
    menu.actions.push_back(kNoAction);
    menu.effects.push_back(routeEffect(*route));
    menu.routes.push_back(route->route);
  }
  return menu;
}

std::vector<MenuItem> pageItems(const std::vector<std::string> &source, std::size_t page) {
  std::vector<MenuItem> result;
  const std::size_t begin = std::min(page * kGameplayPageSize, source.size());
  const std::size_t end = std::min(begin + kGameplayPageSize, source.size());
  result.reserve(end - begin);
  for (std::size_t i = begin; i != end; ++i) {
    result.push_back({source[i], true});
  }
  return result;
}

// The paged names of `source`, then the exit row of `scene` (the row's own
// destination).  The page items lead to `pageDestination`.
GameplayMenu pagedWithExit(
    std::string_view scene,
    GameplayScreen self,
    const std::vector<std::string> &source,
    std::size_t page,
    GameplayScreen pageDestination) {
  GameplayMenu menu;
  menu.items = pageItems(source, page);
  menu.destinations.resize(menu.items.size(), pageDestination);
  const GameplayMenu exit = routeMenu(scene, self, 0, 1);
  menu.items.insert(menu.items.end(), exit.items.begin(), exit.items.end());
  menu.destinations.insert(
      menu.destinations.end(), exit.destinations.begin(), exit.destinations.end());
  return menu;
}

} // namespace

bool routeBlocked(const data::UiRoute &route) noexcept {
  return route.command.substr(0, kBlockedPrefix.size()) == kBlockedPrefix;
}

// The label of a route: the caption the screen draws (the `label` column of
// kb/ui-routes.tsv), or for a row without one its command, or its destination
// scene for a plain submenu row.
std::string routeLabel(const data::UiRoute &route) {
  if (route.label != kNoLabel) {
    return std::string(route.label);
  }
  return std::string(route.command == kSubmenu ? route.to_scene : route.command);
}

std::vector<const data::UiRoute *> routesFrom(std::string_view scene) {
  std::vector<const data::UiRoute *> result;
  for (const auto &route : data::kUiRoutes) {
    if (route.from_scene == scene) {
      result.push_back(&route);
    }
  }
  return result;
}

const std::vector<std::string> *gameplayPagedList(
    GameplayScreen screen,
    const GameplayCatalog &catalog) {
  switch (screen) {
  case S::kStationClass:
  case S::kClassLibrary:
    return &catalog.classes;
  case S::kModuleList:
  case S::kModuleLibrary:
  case S::kShuttleLoad:
    return &catalog.modules;
  case S::kActivityLibrary:
    return &catalog.activities;
  case S::kWorldChoice:
  case S::kOrbitLibrary:
    return &catalog.worlds;
  case S::kNews:
    return &catalog.news;
  default:
    return nullptr;
  }
}

std::optional<GameplayScreen> gameplayBack(GameplayScreen screen) {
  for (const auto &route : data::kUiRoutes) {
    if (route.command == "back" && screenForScene(route.from_scene) == screen) {
      return screenForScene(route.to_scene);
    }
  }
  return std::nullopt;
}

GameplayMenu gameplayMenu(
    GameplayScreen screen,
    const game::Game &game,
    const GameplayCatalog &catalog,
    std::size_t page) {
  switch (screen) {
  case S::kPlayers: {
    GameplayMenu menu;
    const auto rows = routesFrom("players");
    std::size_t row = 0;
    for (const game::PlayerSetup &setup : game.playerSetups()) {
      if (!setup.name.empty()) {
        menu.items.push_back({setup.name, true});
        menu.destinations.push_back(S::kPlayerChoice);
        menu.routes.push_back(row < rows.size() ? rows[row]->route : std::string_view{});
        ++row;
      }
    }
    std::string next;
    std::string_view nextRoute;
    for (const auto *route : rows) {
      if (route->command == "next-quarter") {
        next = routeLabel(*route);
        nextRoute = route->route;
      }
    }
    menu.items.push_back({next, true});
    menu.destinations.push_back(S::kNews);
    menu.routes.push_back(nextRoute);
    menu.actions.assign(menu.items.size(), kNoAction);
    menu.effects.assign(menu.items.size(), MenuEffect::kNavigate);
    menu.effects.back() = MenuEffect::kNextQuarter;
    return menu;
  }
  case S::kPlayerChoice: {
    GameplayMenu menu;
    for (const auto *route : routesFrom("player-type")) {
      menu.items.push_back({routeLabel(*route), true});
      menu.destinations.push_back(S::kPlayers);
      menu.routes.push_back(route->route);
    }
    return menu;
  }
  case S::kTools:
    return routeMenu("tools", screen);
  case S::kGoodies:
    return routeMenu("goodies", screen);
  case S::kView:
    return routeMenu("view", screen);
  case S::kStations:
    return plain(rowItems("stations", 0, 1), {S::kStationGrid});
  case S::kStationGrid:
    return routeMenu("station-grid", screen, 0, 4);
  case S::kStationClass: {
    auto menu = plain(pageItems(catalog.classes, page), {});
    if (menu.items.empty()) {
      menu.items = rowItems("station-class", 0, 1);
    }
    menu.destinations.resize(menu.items.size(), S::kStationPlacement);
    return menu;
  }
  case S::kStationLifePower:
    return plain(rowItems("life-power", 0, 1), {S::kStationPlacement});
  case S::kStationPlacement:
    // Screen 45 is `module-action` when left and `station-placement` when entered.
    return plain(
        rowItems("module-action", 0, 4),
        {S::kMessage, S::kMessage, S::kModuleList, S::kTools},
        {A::kPlaceModule, A::kPlaceModule, A::kPlaceModule, A::kPlaceModule});
  case S::kModuleList: {
    auto menu = plain(pageItems(catalog.modules, page), {});
    if (menu.items.empty()) {
      menu.items = rowItems("module-list", 1, 2);
    }
    menu.destinations.resize(menu.items.size(), S::kModuleAction);
    menu.actions.resize(menu.items.size(), kNoAction);
    return menu;
  }
  case S::kModuleAction:
    return plain(
        rowItems("module-action", 0, 4),
        {S::kStationPlacement, S::kStationPlacement, S::kModuleList, S::kTools});
  case S::kModuleUse:
    return plain(
        rowItems("module-use", 0, 3),
        {S::kStationPlacement, S::kStationPlacement, S::kStationPlacement},
        {A::kChangeModuleUse, A::kChangeModuleUse, A::kChangeModuleUse});
  case S::kCommerce:
    return routeMenu("commerce", screen);
  case S::kResearch:
  case S::kResearchGoal:
    return plain(
        rowItems("research", 0, 2),
        {S::kResearchGoal, S::kResearchGoal},
        {A::kSetResearchGoal, A::kSetResearchGoal});
  case S::kCharge:
    return plain(
        rowItems("charge", 0, 2), {S::kCharge, S::kCharge}, {A::kSetCharge, A::kSetCharge});
  case S::kProbes:
    return plain(rowItems("probes", 0, 4), {S::kWorldChoice, S::kProbes, S::kProbes, S::kTools});
  case S::kWorldChoice: {
    auto menu = plain(pageItems(catalog.worlds, page), {});
    if (menu.items.empty()) {
      menu.items = rowItems("world-choice", 0, 1);
    }
    menu.destinations.resize(menu.items.size(), S::kProbes);
    menu.actions.resize(menu.items.size(), A::kLaunchProbe);
    return menu;
  }
  case S::kShuttle:
    return plain(rowItems("shuttles", 0, 1), {S::kShuttleLoad});
  case S::kShuttleLoad:
    return plain(
        rowItems("shuttle-load", 0, 5),
        {S::kShuttleLoad, S::kShuttleLoad, S::kShuttleLoad, S::kModuleList, S::kTools},
        {A::kLoadMission, kNoAction, kNoAction, kNoAction, kNoAction});
  case S::kBank:
    return plain(
        rowItems("bank", 0, 5),
        {S::kBank, S::kBank, S::kBank, S::kLoan, S::kTools},
        {A::kBank, A::kBank, A::kBank, kNoAction, kNoAction});
  case S::kLoan:
    return plain(
        rowItems("loan", 0, 3), {S::kLoan, S::kLoan, S::kBank}, {A::kBank, A::kBank, A::kBank});
  case S::kTradeModules:
    return plain(rowItems("trade-modules", 0, 2), {S::kTradePartner, S::kCommerce});
  case S::kTradeTechnology:
    return plain(rowItems("trade-technology", 2, 4), {S::kTradePartner, S::kCommerce});
  case S::kTradeCash:
    return routeMenu("trade-cash", screen);
  case S::kTradePartner:
    return plain(
        rowItems("trade-partner", 0, 4),
        {S::kTradeResult, S::kTradeResult, S::kTradeResult, S::kTradeResult});
  case S::kTradeResult:
    return routeMenu("trade-result", screen);
  case S::kWhoWinning:
    return plain(rowItems("who-winning", 0, 1), {S::kTools});
  case S::kMessage:
    return plain(rowItems("message", 0, 1), {S::kTools});
  case S::kMissionProfile:
    return routeMenu("mission-profile", screen);
  case S::kStationSummary:
    return routeMenu("station-summary", screen);
  case S::kModuleSummary:
    return routeMenu("module-summary", screen);
  case S::kIncomeSummary:
    return routeMenu("income-summary", screen);
  case S::kClassLibrary:
    return pagedWithExit("class-library", screen, catalog.classes, page, S::kView);
  case S::kModuleLibrary:
    return pagedWithExit("module-library", screen, catalog.modules, page, S::kView);
  case S::kOrbitLibrary:
    return pagedWithExit("orbit-library", screen, catalog.worlds, page, S::kView);
  case S::kActivityLibrary:
    return pagedWithExit("activity-library", screen, catalog.activities, page, S::kView);
  case S::kNews:
    return pagedWithExit("news", screen, catalog.news, page, S::kPlayers);
  case S::kSettlement:
    return routeMenu("settlement", screen);
  case S::kMissionEnd:
    return routeMenu("mission-end", screen);
  case S::kTitle:
    return plain(rowItems("start", 0, 1), {S::kPlayers});
  }
  return {};
}

namespace {

struct GameplayKey {
  GameplayScreen screen;
  std::string_view key;
};

// Screen keys of kb/ui-titles.tsv.
constexpr GameplayKey kGameplayKeys[] = {
    {S::kPlayers, "gameplay:kPlayers"},
    {S::kPlayerChoice, "gameplay:kPlayerChoice"},
    {S::kTools, "gameplay:kTools"},
    {S::kStations, "gameplay:kStations"},
    {S::kStationGrid, "gameplay:kStationGrid"},
    {S::kStationClass, "gameplay:kStationClass"},
    {S::kStationLifePower, "gameplay:kStationLifePower"},
    {S::kStationPlacement, "gameplay:kStationPlacement"},
    {S::kModuleList, "gameplay:kModuleList"},
    {S::kModuleAction, "gameplay:kModuleAction"},
    {S::kModuleUse, "gameplay:kModuleUse"},
    {S::kCommerce, "gameplay:kCommerce"},
    {S::kResearch, "gameplay:kResearch"},
    {S::kResearchGoal, "gameplay:kResearchGoal"},
    {S::kCharge, "gameplay:kCharge"},
    {S::kProbes, "gameplay:kProbes"},
    {S::kWorldChoice, "gameplay:kWorldChoice"},
    {S::kShuttle, "gameplay:kShuttle"},
    {S::kShuttleLoad, "gameplay:kShuttleLoad"},
    {S::kGoodies, "gameplay:kGoodies"},
    {S::kBank, "gameplay:kBank"},
    {S::kLoan, "gameplay:kLoan"},
    {S::kTradeModules, "gameplay:kTradeModules"},
    {S::kTradeTechnology, "gameplay:kTradeTechnology"},
    {S::kTradeCash, "gameplay:kTradeCash"},
    {S::kTradePartner, "gameplay:kTradePartner"},
    {S::kTradeResult, "gameplay:kTradeResult"},
    {S::kView, "gameplay:kView"},
    {S::kMissionProfile, "gameplay:kMissionProfile"},
    {S::kClassLibrary, "gameplay:kClassLibrary"},
    {S::kOrbitLibrary, "gameplay:kOrbitLibrary"},
    {S::kModuleLibrary, "gameplay:kModuleLibrary"},
    {S::kActivityLibrary, "gameplay:kActivityLibrary"},
    {S::kNews, "gameplay:kNews"},
    {S::kWhoWinning, "gameplay:kWhoWinning"},
    {S::kStationSummary, "gameplay:kStationSummary"},
    {S::kModuleSummary, "gameplay:kModuleSummary"},
    {S::kIncomeSummary, "gameplay:kIncomeSummary"},
    {S::kSettlement, "gameplay:kSettlement"},
    {S::kMissionEnd, "gameplay:kMissionEnd"},
    {S::kMessage, "gameplay:kMessage"},
    {S::kTitle, "gameplay:kTitle"},
};

} // namespace

std::vector<std::string> uiTitleLines(std::string_view screen) {
  std::vector<std::string> lines;
  for (const auto &row : data::kUiTitles) {
    if (row.screen != screen) {
      continue;
    }
    if (lines.size() <= static_cast<std::size_t>(row.line)) {
      lines.resize(static_cast<std::size_t>(row.line) + 1);
    }
    lines[static_cast<std::size_t>(row.line)] = std::string(row.text);
  }
  if (lines.empty()) {
    throw std::logic_error("no ui-titles.tsv row for screen " + std::string(screen));
  }
  return lines;
}

std::string gameplayTitle(GameplayScreen screen) {
  std::string_view key = "gameplay:-";
  for (const auto &entry : kGameplayKeys) {
    if (entry.screen == screen) {
      key = entry.key;
      break;
    }
  }
  return uiTitleLines(key).front();
}

ScreenId gameplayScreenId(GameplayScreen screen, bool rejected) {
  switch (screen) {
  case S::kNews:
    return ScreenId::kNews;
  case S::kSettlement:
    return ScreenId::kSettlement;
  case S::kMissionEnd:
    return ScreenId::kMissionEnd;
  case S::kTitle:
    return ScreenId::kTitleMenu;
  case S::kMessage:
    return rejected ? ScreenId::kBlocked : ScreenId::kPlayerTurn;
  default:
    return ScreenId::kPlayerTurn;
  }
}

std::string gameplaySummary(const game::Game &game) {
  std::ostringstream out;
  out << "Phase " << static_cast<int>(game.phase());
  if (!game.playerSetups().empty()) {
    out << " | " << game.playerSetups().front().name;
  }
  out << " | Mission " << game.mission();
  return out.str();
}

GameplayRouteCount gameplayRouteCount() {
  // Every menu entry of every screen is one route: it opens a screen, sends a
  // command or is blocked.
  const game::Game game;
  const GameplayCatalog catalog;
  GameplayRouteCount count{static_cast<std::size_t>(S::kTitle) + 1, 0};
  for (std::size_t i = 0; i < count.screens; ++i) {
    count.routes += gameplayMenu(static_cast<S>(i), game, catalog, 0).items.size();
  }
  return count;
}

} // namespace eos::ui
