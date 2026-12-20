#include "GameplayMenus.hpp"

#include <algorithm>
#include <initializer_list>
#include <sstream>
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

std::vector<MenuItem> namedItems(std::initializer_list<const char *> names) {
  std::vector<MenuItem> result;
  result.reserve(names.size());
  for (const char *name : names) {
    result.push_back({name, true});
  }
  return result;
}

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

// A menu made of every kUiRoutes row that leaves `scene`.
GameplayMenu routeMenu(std::string_view scene, GameplayScreen self) {
  GameplayMenu menu;
  for (const data::UiRoute *route : routesFrom(scene)) {
    menu.items.push_back({routeLabel(*route), !routeBlocked(*route)});
    menu.destinations.push_back(screenForScene(route->to_scene).value_or(self));
    menu.actions.push_back(kNoAction);
    menu.effects.push_back(route->command == "save" ? MenuEffect::kSave : MenuEffect::kNavigate);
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

GameplayMenu library(const std::vector<std::string> &source, std::size_t page) {
  GameplayMenu menu;
  menu.items = pageItems(source, page);
  menu.items.push_back({"Exit Library", true});
  menu.destinations.resize(menu.items.size(), S::kView);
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
    return plain(
        namedItems({"Station Class", "Place Module", "Life and Power", "Tools Menu"}),
        {S::kStationClass, S::kStationPlacement, S::kStationLifePower, S::kTools});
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
    return plain(
        namedItems({"Trade Modules", "Trade Technology", "Trade Cash", "Bank", "Tools Menu"}),
        {S::kTradeModules, S::kTradeTechnology, S::kTradeCash, S::kBank, S::kTools});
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
      menu.items = namedItems({"World"});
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
    // No kUiRoutes row leaves the trade-cash scene, so these captions have no route.
    return plain(namedItems({"Trade Now", "Leave Trading"}), {S::kTradePartner, S::kCommerce});
  case S::kTradePartner:
    return plain(
        rowItems("trade-partner", 0, 4),
        {S::kTradeResult, S::kTradeResult, S::kTradeResult, S::kTradeResult});
  case S::kTradeResult:
    return plain(namedItems({"Commerce"}), {S::kCommerce});
  case S::kWhoWinning:
    return plain(rowItems("who-winning", 0, 1), {S::kTools});
  case S::kMessage:
    return plain(rowItems("message", 0, 1), {S::kTools});
  case S::kMissionProfile:
  case S::kStationSummary:
  case S::kModuleSummary:
  case S::kIncomeSummary:
    return plain(namedItems({"Tools Menu"}), {S::kTools});
  case S::kClassLibrary:
    return library(catalog.classes, page);
  case S::kModuleLibrary:
    return library(catalog.modules, page);
  case S::kOrbitLibrary:
    return library(catalog.worlds, page);
  case S::kActivityLibrary:
    return library(catalog.activities, page);
  case S::kNews: {
    auto menu = plain(pageItems(catalog.news, page), {});
    menu.items.push_back({"Players", true});
    menu.destinations.resize(menu.items.size(), S::kPlayers);
    return menu;
  }
  case S::kSettlement:
    return plain(namedItems({"News"}), {S::kNews});
  case S::kMissionEnd: {
    auto menu = plain(namedItems({"Restart", "Title"}), {S::kPlayers, S::kTitle});
    menu.effects = {MenuEffect::kRestart, MenuEffect::kTitle};
    return menu;
  }
  case S::kTitle:
    return plain(rowItems("start", 0, 1), {S::kPlayers});
  }
  return {};
}

std::string gameplayTitle(GameplayScreen screen) {
  switch (screen) {
  case S::kPlayers:
    return "Players";
  case S::kPlayerChoice:
    return "Player Type?";
  case S::kTools:
    return "Tools";
  case S::kStations:
    return "What Space Station?";
  case S::kStationGrid:
    return "Station Grid";
  case S::kStationClass:
    return "Space Station";
  case S::kStationLifePower:
    return "Life / Galley / Power";
  case S::kStationPlacement:
    return "Place Module";
  case S::kModuleList:
    return "Select A New Module";
  case S::kModuleAction:
    return "Module";
  case S::kModuleUse:
    return "Use for";
  case S::kCommerce:
    return "Commerce";
  case S::kResearch:
    return "Research";
  case S::kResearchGoal:
    return "Research Goal";
  case S::kCharge:
    return "Charging";
  case S::kProbes:
    return "Probes";
  case S::kWorldChoice:
    return "Select World";
  case S::kShuttle:
    return "Shuttles";
  case S::kShuttleLoad:
    return "Shuttle Cargo";
  case S::kGoodies:
    return "Goodies";
  case S::kBank:
    return "EOS Bank";
  case S::kLoan:
    return "Make Loan";
  case S::kTradeModules:
    return "Trade Modules";
  case S::kTradeTechnology:
    return "Trade Technology";
  case S::kTradeCash:
    return "Trade Cash";
  case S::kTradePartner:
    return "Trade With";
  case S::kTradeResult:
    return "Trade";
  case S::kView:
    return "View";
  case S::kMissionProfile:
    return "Mission Profile";
  case S::kClassLibrary:
    return "Class Library";
  case S::kOrbitLibrary:
    return "Orbit Library";
  case S::kModuleLibrary:
    return "Module Library";
  case S::kActivityLibrary:
    return "Activity Library";
  case S::kNews:
    return "EOS News";
  case S::kWhoWinning:
    return "Who Winning";
  case S::kStationSummary:
    return "Station Summary";
  case S::kModuleSummary:
    return "Module Summary";
  case S::kIncomeSummary:
    return "Income Summary";
  case S::kSettlement:
    return "Settlement";
  case S::kMissionEnd:
    return "Mission Complete";
  case S::kMessage:
    return "Message";
  case S::kTitle:
    return "Start";
  }
  return "Gameplay";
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
