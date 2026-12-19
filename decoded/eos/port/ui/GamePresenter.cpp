#include "GamePresenter.hpp"

#include <algorithm>
#include <sstream>
#include <utility>

namespace eos::ui {
namespace {

constexpr std::size_t kPageSize = 8;
constexpr GameplayScreen kNoDestination = GameplayScreen::kMessage;
constexpr game::LegalActionKind kNoAction =
    static_cast<game::LegalActionKind>(255);

std::vector<MenuItem> namedItems(
    std::initializer_list<const char*> names) {
  std::vector<MenuItem> result;
  result.reserve(names.size());
  for (const char* name : names) {
    result.push_back({name, true});
  }
  return result;
}

std::vector<GameplayScreen> destinations(
    std::initializer_list<GameplayScreen> values) {
  return std::vector<GameplayScreen>(values);
}

std::vector<game::LegalActionKind> actions(
    std::initializer_list<game::LegalActionKind> values) {
  return std::vector<game::LegalActionKind>(values);
}

std::string playerSummary(const game::Game& game) {
  std::ostringstream out;
  out << "Phase " << static_cast<int>(game.phase());
  if (!game.playerSetups().empty()) {
    out << " | " << game.playerSetups().front().name;
  }
  out << " | Mission " << game.mission();
  return out.str();
}

}  // namespace

GamePresenter::GamePresenter(game::Controller& controller,
                             GameplayCatalog catalog)
    : controller_(controller), catalog_(std::move(catalog)) {
  if (controller_.game().phase() == game::Phase::kPlayerTurn ||
      controller_.game().phase() == game::Phase::kComputerTurn) {
    afterSetup();
  }
}

void GamePresenter::afterSetup() {
  enter(GameplayScreen::kPlayers);
}

void GamePresenter::open(GameplayScreen screen) {
  enter(screen);
}

void GamePresenter::enter(GameplayScreen next) {
  screen_ = next;
  page_ = 0;
  rejection_.reset();
  active_item_.reset();
  clampSelection();
}

void GamePresenter::moveSelection(int delta) {
  const std::size_t count = menuFor(screen_).items.size();
  if (count == 0) {
    active_item_.reset();
    return;
  }
  const std::size_t current = active_item_.value_or(0);
  const std::ptrdiff_t next =
      (static_cast<std::ptrdiff_t>(current) + delta +
       static_cast<std::ptrdiff_t>(count)) %
      static_cast<std::ptrdiff_t>(count);
  active_item_ = static_cast<std::size_t>(next);
}

bool GamePresenter::select() {
  if (!active_item_) {
    return reject(RejectionReason::kInvalidInput);
  }
  return select(*active_item_);
}

bool GamePresenter::select(std::size_t item) {
  rejection_.reset();
  Menu menu = menuFor(screen_);
  if (item >= menu.items.size() || !menu.items[item].selectable) {
    return reject(RejectionReason::kInvalidInput);
  }
  active_item_ = item;

  // Next Quarter is the one in-game navigation route that crosses a canonical
  // turn boundary.  The destination is selected from phase, never host time.
  if (screen_ == GameplayScreen::kPlayers &&
      item + 1 == menu.items.size()) {
    if (!controller_.process(game::NextQuarter{})) {
      return reject(RejectionReason::kInvalidInput);
    }
    if (controller_.game().phase() == game::Phase::kMissionEnd) {
      enter(GameplayScreen::kMissionEnd);
    } else {
      enter(GameplayScreen::kNews);
    }
    return true;
  }

  if (screen_ == GameplayScreen::kMissionEnd) {
    if (item == 0) {
      if (!controller_.restart()) {
        return reject(RejectionReason::kInvalidInput);
      }
      enter(GameplayScreen::kPlayers);
      return true;
    }
    enter(GameplayScreen::kTitle);
    return true;
  }

  if (screen_ == GameplayScreen::kTradePartner) {
    context_subject_ = item;
    if (pending_trade_) {
      return invokeAction(*pending_trade_);
    }
  }

  if (screen_ == GameplayScreen::kTradeModules &&
      item == 0) {
    pending_trade_ = game::LegalActionKind::kTradeModule;
  } else if (screen_ == GameplayScreen::kTradeTechnology &&
             item == 0) {
    pending_trade_ = game::LegalActionKind::kTradeTechnology;
  } else if (screen_ == GameplayScreen::kTradeCash && item == 0) {
    pending_trade_ = game::LegalActionKind::kTradeCash;
  }

  if (!menu.actions.empty()) {
    const game::LegalActionKind action =
        item < menu.actions.size() ? menu.actions[item] : kNoAction;
    if (action != kNoAction) {
      return invokeAction(action);
    }
  }

  if (!menu.destinations.empty()) {
    const GameplayScreen destination =
        item < menu.destinations.size()
            ? menu.destinations[item]
            : menu.destinations.back();
    enter(destination);
    return true;
  }
  return reject(RejectionReason::kBlockedRoute);
}

bool GamePresenter::pageNext() {
  const std::vector<std::string>* source = nullptr;
  if (screen_ == GameplayScreen::kStationClass ||
      screen_ == GameplayScreen::kClassLibrary) {
    source = &catalog_.classes;
  } else if (screen_ == GameplayScreen::kModuleList ||
             screen_ == GameplayScreen::kModuleLibrary ||
             screen_ == GameplayScreen::kShuttleLoad) {
    source = &catalog_.modules;
  } else if (screen_ == GameplayScreen::kActivityLibrary) {
    source = &catalog_.activities;
  } else if (screen_ == GameplayScreen::kWorldChoice ||
             screen_ == GameplayScreen::kOrbitLibrary) {
    source = &catalog_.worlds;
  } else if (screen_ == GameplayScreen::kNews) {
    source = &catalog_.news;
  }
  if (!source || (page_ + 1) * kPageSize >= source->size()) {
    return false;
  }
  ++page_;
  clampSelection();
  rejection_.reset();
  return true;
}

bool GamePresenter::pagePrevious() {
  if (page_ == 0) {
    return false;
  }
  --page_;
  clampSelection();
  rejection_.reset();
  return true;
}

void GamePresenter::setActionContext(
    std::size_t player, std::size_t subject, std::size_t target,
    std::size_t module, std::size_t row, std::size_t column) noexcept {
  context_player_ = player;
  context_subject_ = subject;
  context_target_ = target;
  context_module_ = module;
  context_row_ = row;
  context_column_ = column;
}

void GamePresenter::setAmount(std::uint32_t amount_ticks) noexcept {
  amount_ticks_ = amount_ticks;
}

void GamePresenter::setOption(std::uint8_t option) noexcept {
  option_ = option;
}

game::LegalAction GamePresenter::makeAction(
    game::LegalActionKind kind) const noexcept {
  game::LegalAction result;
  result.kind = kind;
  result.player = context_player_;
  result.subject = context_subject_;
  result.target = context_target_;
  result.module = context_module_;
  result.row = context_row_;
  result.column = context_column_;
  result.amount_ticks = amount_ticks_;
  result.option = option_;
  return result;
}

bool GamePresenter::invokeAction(game::LegalActionKind kind) {
  if (controller_.process(makeAction(kind))) {
    rejection_.reset();
    clampSelection();
    return true;
  }
  return reject(RejectionReason::kInvalidInput);
}

bool GamePresenter::reject(RejectionReason reason) {
  rejection_ = RejectedCommand{
      reason, "Gameplay route rejected: " + titleFor(screen_)};
  return false;
}

void GamePresenter::clampSelection() {
  const std::size_t count = menuFor(screen_).items.size();
  if (count == 0) {
    active_item_.reset();
  } else if (!active_item_ || *active_item_ >= count) {
    active_item_ = 0;
  }
}

std::vector<MenuItem> GamePresenter::pageItems(
    const std::vector<std::string>& source) const {
  std::vector<MenuItem> result;
  const std::size_t begin = std::min(page_ * kPageSize, source.size());
  const std::size_t end = std::min(begin + kPageSize, source.size());
  result.reserve(end - begin);
  for (std::size_t i = begin; i != end; ++i) {
    result.push_back({source[i], true});
  }
  return result;
}

GamePresenter::Menu GamePresenter::menuFor(GameplayScreen screen) const {
  using S = GameplayScreen;
  using A = game::LegalActionKind;
  switch (screen) {
    case S::kPlayers: {
      std::vector<MenuItem> players;
      for (const game::PlayerSetup& setup : controller_.game().playerSetups()) {
        if (!setup.name.empty()) {
          players.push_back({setup.name, true});
        }
      }
      players.push_back({"Next Quarter", true});
      std::vector<S> next(players.size(), S::kPlayerChoice);
      next.back() = S::kNews;
      return {std::move(players), std::move(next), {}};
    }
    case S::kPlayerChoice:
      return {namedItems({"New Player", "Computer"}), {S::kPlayers, S::kPlayers},
              {}};
    case S::kTools:
      return {namedItems({"Tools", "Players", "Stations", "Commerce",
                          "Research", "Probes", "Shuttles", "Station Class",
                          "Station Placement", "Life and Power"}),
              destinations({S::kTools, S::kPlayers, S::kStations, S::kCommerce,
                            S::kResearch, S::kProbes, S::kShuttle,
                            S::kStationClass, S::kStationPlacement,
                            S::kStationLifePower}),
              {}};
    case S::kGoodies:
      return {namedItems({"EOS Bank", "Trade Mods", "Trade Tech", "Trade Cash",
                          "Shuttles", "Sponsors", "Ads", "Sound", "Save Game",
                          "Station Up", "Station Down", "Station Left",
                          "Station Right"}),
              destinations({S::kBank, S::kTradeModules, S::kTradeTechnology,
                            S::kTradeCash, S::kShuttle, S::kGoodies,
                            S::kGoodies, S::kGoodies, S::kGoodies,
                            S::kGoodies, S::kGoodies, S::kGoodies,
                            S::kGoodies}),
              {}};
    case S::kView:
      return {namedItems({"Mission Goal", "Class Lib", "Orbit Lib", "Module Lib",
                          "Activity Lib", "EOS News", "Who Winning",
                          "Stn Summary", "Mod Summary", "Inc Summary"}),
              destinations({S::kMissionProfile, S::kClassLibrary,
                            S::kOrbitLibrary, S::kModuleLibrary,
                            S::kActivityLibrary, S::kNews, S::kWhoWinning,
                            S::kStationSummary, S::kModuleSummary,
                            S::kIncomeSummary}),
              {}};
    case S::kStations:
      return {namedItems({"Select Station"}), {S::kStationGrid}, {}};
    case S::kStationGrid:
      return {namedItems({"Station Class", "Place Module", "Life and Power",
                          "Tools Menu"}),
              destinations(
                  {S::kStationClass, S::kStationPlacement,
                   S::kStationLifePower, S::kTools}),
              {}};
    case S::kStationClass: {
      Menu menu{pageItems(catalog_.classes), {}, {}};
      if (menu.items.empty()) {
        menu.items = namedItems({"New Class"});
      }
      menu.destinations.resize(menu.items.size(), S::kStationPlacement);
      return menu;
    }
    case S::kStationLifePower:
      return {namedItems({"Place Mod"}), {S::kStationPlacement}, {}};
    case S::kStationPlacement:
      return {namedItems({"Place...", "Rotate It", "New Module", "Tools Menu"}),
              destinations({kNoDestination, kNoDestination, S::kModuleList,
                            S::kTools}),
              actions({A::kPlaceModule, A::kPlaceModule, A::kPlaceModule,
                       A::kPlaceModule})};
    case S::kModuleList: {
      Menu menu{pageItems(catalog_.modules), {}, {}};
      if (menu.items.empty()) {
        menu.items = namedItems({"Module"});
      }
      menu.destinations.resize(menu.items.size(), S::kModuleAction);
      menu.actions.resize(menu.items.size(), kNoAction);
      return menu;
    }
    case S::kModuleAction:
      return {namedItems({"Place...", "Rotate It", "New Module", "Tools Menu"}),
              destinations({S::kStationPlacement, S::kStationPlacement,
                            S::kModuleList, S::kTools}),
              {}};
    case S::kModuleUse:
      return {namedItems({"Research", "Commerce", "Inactive"}),
              destinations({S::kStationPlacement, S::kStationPlacement,
                            S::kStationPlacement}),
              actions({A::kChangeModuleUse, A::kChangeModuleUse,
                       A::kChangeModuleUse})};
    case S::kCommerce:
      return {namedItems({"Trade Modules", "Trade Technology", "Trade Cash",
                          "Bank", "Tools Menu"}),
              destinations({S::kTradeModules, S::kTradeTechnology,
                            S::kTradeCash, S::kBank, S::kTools}),
              {}};
    case S::kResearch:
    case S::kResearchGoal:
      return {namedItems({"Enhancements", "Breakthroughs"}),
              {S::kResearchGoal, S::kResearchGoal},
              actions({A::kSetResearchGoal, A::kSetResearchGoal})};
    case S::kCharge:
      return {namedItems({"Chrg Up", "Chrg Dn"}), {S::kCharge, S::kCharge},
              actions({A::kSetCharge, A::kSetCharge})};
    case S::kProbes:
      return {namedItems({"Launch Probe", "List Forward", "List Backward",
                          "Tools Menu"}),
              destinations({S::kWorldChoice, S::kProbes, S::kProbes,
                            S::kTools}),
              {}};
    case S::kWorldChoice: {
      Menu menu{pageItems(catalog_.worlds), {}, {}};
      if (menu.items.empty()) {
        menu.items = namedItems({"World"});
      }
      menu.destinations.resize(menu.items.size(), S::kProbes);
      menu.actions.resize(menu.items.size(), A::kLaunchProbe);
      return menu;
    }
    case S::kShuttle:
      return {namedItems({"Select Shuttle"}), {S::kShuttleLoad}, {}};
    case S::kShuttleLoad:
      return {namedItems({"Load Mission", "Next", "Previous", "New Module",
                          "Tools Menu"}),
              destinations({S::kShuttleLoad, S::kShuttleLoad, S::kShuttleLoad,
                            S::kModuleList, S::kTools}),
              actions({A::kLoadMission, kNoAction, kNoAction, kNoAction,
                       kNoAction})};
    case S::kBank:
      return {namedItems({"Deposit", "Withdrawal", "Pay Loan", "Make Loan",
                          "Leave Bank"}),
              destinations({S::kBank, S::kBank, S::kBank, S::kLoan,
                            S::kTools}),
              actions({A::kBank, A::kBank, A::kBank, kNoAction, kNoAction})};
    case S::kLoan:
      return {namedItems({"Up", "Down", "Ok.."}), {S::kLoan, S::kLoan, S::kBank},
              actions({A::kBank, A::kBank, A::kBank})};
    case S::kTradeModules:
      return {namedItems({"Trade Now", "Leave Trading"}),
              {S::kTradePartner, S::kCommerce},
              actions({kNoAction, kNoAction})};
    case S::kTradeTechnology:
      return {namedItems({"Trade Now", "Leave Trading"}),
              {S::kTradePartner, S::kCommerce},
              {}};
    case S::kTradeCash:
      return {namedItems({"Trade Now", "Leave Trading"}),
              {S::kTradePartner, S::kCommerce},
              {}};
    case S::kTradePartner:
      return {namedItems({"Player 1", "Player 2", "Player 3", "Player 4"}),
              destinations({S::kTradeResult, S::kTradeResult, S::kTradeResult,
                            S::kTradeResult}),
              {}};
    case S::kTradeResult:
      return {namedItems({"Commerce"}), {S::kCommerce}, {}};
    case S::kMissionProfile:
    case S::kWhoWinning:
    case S::kStationSummary:
    case S::kModuleSummary:
    case S::kIncomeSummary:
    case S::kMessage:
      return {namedItems({"Tools Menu"}), {S::kTools}, {}};
    case S::kClassLibrary:
    case S::kModuleLibrary: {
      Menu menu{pageItems(screen == S::kClassLibrary ? catalog_.classes
                                                     : catalog_.modules),
                {}, {}};
      menu.items.push_back({"Exit Library", true});
      menu.destinations.resize(menu.items.size(), S::kView);
      return menu;
    }
    case S::kOrbitLibrary:
    case S::kActivityLibrary: {
      Menu menu{pageItems(screen == S::kOrbitLibrary ? catalog_.worlds
                                                     : catalog_.activities),
                {}, {}};
      menu.items.push_back({"Exit Library", true});
      menu.destinations.resize(menu.items.size(), S::kView);
      return menu;
    }
    case S::kNews: {
      Menu menu{pageItems(catalog_.news), {}, {}};
      menu.items.push_back({"Players", true});
      menu.destinations.resize(menu.items.size(), S::kPlayers);
      return menu;
    }
    case S::kSettlement:
      return {namedItems({"News"}), {S::kNews}, {}};
    case S::kMissionEnd:
      return {namedItems({"Restart", "Title"}), {S::kPlayers, S::kTitle}, {}};
    case S::kTitle:
      return {namedItems({"New Game"}), {S::kPlayers}, {}};
  }
  return {};
}

std::string GamePresenter::titleFor(GameplayScreen screen) const {
  switch (screen) {
    case GameplayScreen::kPlayers: return "Players";
    case GameplayScreen::kPlayerChoice: return "Player Type?";
    case GameplayScreen::kTools: return "Tools";
    case GameplayScreen::kStations: return "What Space Station?";
    case GameplayScreen::kStationGrid: return "Station Grid";
    case GameplayScreen::kStationClass: return "Space Station";
    case GameplayScreen::kStationLifePower: return "Life / Galley / Power";
    case GameplayScreen::kStationPlacement: return "Place Module";
    case GameplayScreen::kModuleList: return "Select A New Module";
    case GameplayScreen::kModuleAction: return "Module";
    case GameplayScreen::kModuleUse: return "Use for";
    case GameplayScreen::kCommerce: return "Commerce";
    case GameplayScreen::kResearch: return "Research";
    case GameplayScreen::kResearchGoal: return "Research Goal";
    case GameplayScreen::kCharge: return "Charging";
    case GameplayScreen::kProbes: return "Probes";
    case GameplayScreen::kWorldChoice: return "Select World";
    case GameplayScreen::kShuttle: return "Shuttles";
    case GameplayScreen::kShuttleLoad: return "Shuttle Cargo";
    case GameplayScreen::kGoodies: return "Goodies";
    case GameplayScreen::kBank: return "EOS Bank";
    case GameplayScreen::kLoan: return "Make Loan";
    case GameplayScreen::kTradeModules: return "Trade Modules";
    case GameplayScreen::kTradeTechnology: return "Trade Technology";
    case GameplayScreen::kTradeCash: return "Trade Cash";
    case GameplayScreen::kTradePartner: return "Trade With";
    case GameplayScreen::kTradeResult: return "Trade";
    case GameplayScreen::kView: return "View";
    case GameplayScreen::kMissionProfile: return "Mission Profile";
    case GameplayScreen::kClassLibrary: return "Class Library";
    case GameplayScreen::kOrbitLibrary: return "Orbit Library";
    case GameplayScreen::kModuleLibrary: return "Module Library";
    case GameplayScreen::kActivityLibrary: return "Activity Library";
    case GameplayScreen::kNews: return "EOS News";
    case GameplayScreen::kWhoWinning: return "Who Winning";
    case GameplayScreen::kStationSummary: return "Station Summary";
    case GameplayScreen::kModuleSummary: return "Module Summary";
    case GameplayScreen::kIncomeSummary: return "Income Summary";
    case GameplayScreen::kSettlement: return "Settlement";
    case GameplayScreen::kMissionEnd: return "Mission Complete";
    case GameplayScreen::kMessage: return "Message";
    case GameplayScreen::kTitle: return "Start";
  }
  return "Gameplay";
}

std::vector<std::string> GamePresenter::detailsFor(
    GameplayScreen screen) const {
  if (screen == GameplayScreen::kNews && !catalog_.news.empty()) {
    const std::size_t index =
        std::min(page_ * kPageSize, catalog_.news.size() - 1);
    return {catalog_.news[index]};
  }
  if (screen == GameplayScreen::kMissionEnd) {
    std::vector<std::string> result{"Scoring complete"};
    if (controller_.game().winnerBits() != 0) {
      result.push_back("Winner bits: " +
                       std::to_string(controller_.game().winnerBits()));
    }
    return result;
  }
  if (rejection_) {
    return {rejection_->route};
  }
  return {};
}

ScreenId GamePresenter::screenId() const {
  switch (screen_) {
    case GameplayScreen::kNews: return ScreenId::kNews;
    case GameplayScreen::kSettlement: return ScreenId::kSettlement;
    case GameplayScreen::kMissionEnd: return ScreenId::kMissionEnd;
    case GameplayScreen::kTitle: return ScreenId::kTitleMenu;
    case GameplayScreen::kPlayers: return ScreenId::kPlayerTurn;
    case GameplayScreen::kMessage:
      if (rejection_) {
        return ScreenId::kBlocked;
      }
      [[fallthrough]];
    default: return ScreenId::kPlayerTurn;
  }
}

ScreenView GamePresenter::view() const {
  const Menu menu = menuFor(screen_);
  ScreenView result;
  result.screen = screenId();
  result.displayMode = DisplayMode::kColor;
  result.title = titleFor(screen_);
  result.textRows = detailsFor(screen_);
  result.selectableItems = menu.items;
  result.activeItem = active_item_;
  result.gameStateSummary = playerSummary(controller_.game());
  return result;
}

GameplayRouteCount GamePresenter::routeCount() noexcept {
  // The twelve P8 top-level in-game routes plus the gameplay screen views
  // currently represented by GameplayScreen.
  return {static_cast<std::size_t>(GameplayScreen::kTitle) + 1, 12};
}

}  // namespace eos::ui
