#include "Application.hpp"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace eos::ui {
namespace {

constexpr Clock kPresentationHold = 80;
constexpr Clock kBootHold = 3000;
constexpr Clock kOpeningHold = 16000;

ScreenId screenForStage(StartupStage stage) {
  switch (stage) {
    case StartupStage::kBoot:
      return ScreenId::kBoot;
    case StartupStage::kOpening:
      return ScreenId::kOpening;
    case StartupStage::kDisplayMode:
      return ScreenId::kDisplayMode;
    case StartupStage::kTitleMenu:
      return ScreenId::kTitleMenu;
    case StartupStage::kMissionChoice:
      return ScreenId::kMissionChoice;
    case StartupStage::kMissionLoading:
      return ScreenId::kMissionLoading;
    case StartupStage::kMissionProfile:
      return ScreenId::kMissionProfile;
    case StartupStage::kPlayerSetup:
      return ScreenId::kPlayerSetup;
    case StartupStage::kPlayerTurn:
      return ScreenId::kPlayerTurn;
    case StartupStage::kComputerTurn:
      return ScreenId::kPlayerTurn;
    case StartupStage::kSettlement:
      return ScreenId::kSettlement;
    case StartupStage::kNews:
      return ScreenId::kNews;
    case StartupStage::kMissionEnd:
      return ScreenId::kMissionEnd;
    case StartupStage::kBlocked:
      return ScreenId::kBlocked;
  }
  return ScreenId::kBlocked;
}

const char* phaseName(game::Phase phase) {
  switch (phase) {
    case game::Phase::kTitle:
      return "title";
    case game::Phase::kMissionChoice:
      return "mission-choice";
    case game::Phase::kPlayerSetup:
      return "player-setup";
    case game::Phase::kPlayerTurn:
      return "player-turn";
    case game::Phase::kComputerTurn:
      return "computer-turn";
    case game::Phase::kSettlement:
      return "settlement";
    case game::Phase::kMissionEnd:
      return "mission-end";
  }
  return "unknown";
}

// Where a kUiRoutes row of the startup scenes starts and ends.  The screens
// are the port's; the scene names are the TSV's.
std::optional<ScreenId> startupFrom(const data::UiRoute &row) {
  if (row.from_scene == "boot") {
    return ScreenId::kBoot;
  }
  if (row.from_scene == "start") {
    return ScreenId::kTitleMenu;
  }
  if (row.from_scene == "missions") {
    return ScreenId::kMissionChoice;
  }
  if (row.from_scene == "player-type") {
    return ScreenId::kPlayerType;
  }
  if (row.from_scene == "players") {
    return row.to_scene == "news" ? ScreenId::kPlayerTurn : ScreenId::kPlayerSetup;
  }
  return std::nullopt;
}

ScreenId startupTo(const data::UiRoute &row, std::size_t launches) {
  if (routeBlocked(row)) {
    return ScreenId::kBlocked;
  }
  if (row.to_scene == "title") {
    return ScreenId::kTitleMenu;
  }
  if (row.to_scene == "launch") {
    // The first title row starts a new game; the second resumes a saved one.
    return launches == 0 ? ScreenId::kMissionChoice : ScreenId::kPlayerTurn;
  }
  if (row.to_scene == "loading") {
    return ScreenId::kMissionLoading;
  }
  if (row.to_scene == "player-choice") {
    return ScreenId::kPlayerType;
  }
  if (row.to_scene == "news") {
    return ScreenId::kNews;
  }
  return ScreenId::kPlayerSetup;
}

// The startup route behind item `item` of `screen`'s menu, or nullptr.
const StartupRoute *startupRouteAt(ScreenId screen, std::size_t item, bool old_game_available) {
  std::size_t seen = 0;
  for (const auto& route : startupRoutes()) {
    if (route.from != screen) {
      continue;
    }
    if (screen == ScreenId::kTitleMenu && seen > 0 && !old_game_available) {
      break;
    }
    if (seen++ == item) {
      return &route;
    }
  }
  return nullptr;
}

ScreenId startupRouteScreen(ScreenId screen, bool editing_type) {
  if (screen == ScreenId::kDisplayMode) {
    return ScreenId::kBoot;
  }
  if (screen == ScreenId::kPlayerSetup && editing_type) {
    return ScreenId::kPlayerType;
  }
  return screen;
}

std::vector<MenuItem> startupMenu(ScreenId screen, bool editing_type, bool old_game_available) {
  if (screen == ScreenId::kBoot) {
    return {};
  }
  const auto from = startupRouteScreen(screen, editing_type);
  std::vector<MenuItem> items;
  for (std::size_t i = 0; const auto *route = startupRouteAt(from, i, old_game_available); ++i) {
    items.push_back({route->label, !route->blocked});
  }
  return items;
}

}  // namespace

const std::vector<StartupRoute>& startupRoutes() {
  static const std::vector<StartupRoute> routes = [] {
    std::vector<StartupRoute> result;
    std::size_t launches = 0;
    for (const auto &row : data::kUiRoutes) {
      const auto from = startupFrom(row);
      if (!from) {
        continue;
      }
      StartupRoute route;
      route.id = std::string(row.route);
      route.label = routeLabel(row);
      route.from = *from;
      route.blocked = routeBlocked(row);
      route.to = startupTo(row, launches);
      if (row.to_scene == "launch") {
        ++launches;
      }
      if (!route.blocked &&
          (*from == ScreenId::kMissionChoice || *from == ScreenId::kPlayerType ||
           (*from == ScreenId::kPlayerSetup))) {
        route.value =
            static_cast<std::size_t>(std::strtoul(std::string(row.cell).c_str(), nullptr, 10));
      }
      result.push_back(std::move(route));
    }
    return result;
  }();
  return routes;
}

Application::Application(const game::Game& game, bool oldGameAvailable)
    : game_(game), old_game_available_(oldGameAvailable) {}

void Application::reset(bool oldGameAvailable) {
  stage_ = StartupStage::kBoot;
  screen_ = ScreenId::kBoot;
  display_mode_ = DisplayMode::kUnselected;
  active_item_.reset();
  editing_player_.reset();
  pending_type_ = game::PlayerKind::kHuman;
  pending_name_.clear();
  hold_started_ = 0;
  hold_started_valid_ = false;
  settlement_news_complete_ = false;
  old_game_available_ = oldGameAvailable;
  rejection_.reset();
  gameplay_ = GameplayScreen::kPlayers;
  page_ = 0;
  quarter_seen_ = 0;
  pending_trade_.reset();
}

void Application::syncFromGame() {
  switch (game_.phase()) {
    case game::Phase::kMissionChoice:
      stage_ = StartupStage::kMissionChoice;
      break;
    case game::Phase::kPlayerSetup:
      stage_ = StartupStage::kPlayerSetup;
      break;
    case game::Phase::kPlayerTurn:
      stage_ = StartupStage::kPlayerTurn;
      break;
    case game::Phase::kComputerTurn:
      stage_ = StartupStage::kComputerTurn;
      break;
    case game::Phase::kSettlement:
      stage_ = StartupStage::kSettlement;
      break;
    case game::Phase::kMissionEnd:
      stage_ = StartupStage::kMissionEnd;
      break;
    case game::Phase::kTitle:
      stage_ = StartupStage::kTitleMenu;
      break;
  }
  gameplay_ =
      stage_ == StartupStage::kMissionEnd ? GameplayScreen::kMissionEnd : GameplayScreen::kPlayers;
  page_ = 0;
  quarter_seen_ = game_.state().quarter;
  pending_trade_.reset();
  rejection_.reset();
  screen_ = inGameplay() ? gameplayScreenId(gameplay_, false) : screenForStage(stage_);
  editing_player_.reset();
  hold_started_valid_ = false;
  active_item_.reset();
  clampSelection();
}

ScreenView makeScreenView(ScreenId screen, DisplayMode displayMode,
                          const std::vector<MenuItem>& items,
                          std::optional<std::size_t> activeItem,
                          const game::Game& game) {
  std::string_view key;
  std::optional<PictureId> view_picture;
  switch (screen) {
    case ScreenId::kBoot:
      key = "app:kBoot";
      view_picture = PictureId::kBootSplash;
      break;
    case ScreenId::kOpening:
      key = "app:kOpening";
      view_picture = PictureId::kTitle;
      break;
    case ScreenId::kDisplayMode:
      key = "app:kDisplayMode";
      break;
    case ScreenId::kTitleMenu:
      key = "app:kTitleMenu";
      break;
    case ScreenId::kMissionChoice:
      key = "app:kMissionChoice";
      break;
    case ScreenId::kMissionLoading:
      key = "app:kMissionLoading";
      break;
    case ScreenId::kMissionProfile:
      key = "app:kMissionProfile";
      break;
    case ScreenId::kPlayerSetup:
      key = "app:kPlayerSetup";
      break;
    case ScreenId::kPlayerType:
      key = "app:kPlayerType";
      break;
    case ScreenId::kPlayerTurn:
      key = "app:kPlayerTurn";
      break;
    case ScreenId::kSettlement:
      key = "app:kSettlement";
      break;
    case ScreenId::kNews:
      key = "app:kNews";
      break;
    case ScreenId::kMissionEnd:
      key = "app:kMissionEnd";
      break;
    case ScreenId::kBlocked:
      key = "app:kBlocked";
      break;
  }
  std::vector<std::string> rows = uiTitleLines(key);
  std::string title = std::move(rows.front());
  rows.erase(rows.begin());
  ScreenView view;
  view.screen = screen;
  view.displayMode = displayMode;
  view.title = std::move(title);
  view.textRows = std::move(rows);
  view.picture = view_picture;
  view.selectableItems = items;
  if (activeItem && *activeItem < items.size()) {
    view.activeItem = activeItem;
  }
  if (screen == ScreenId::kPlayerTurn || screen == ScreenId::kSettlement ||
      screen == ScreenId::kNews || screen == ScreenId::kMissionEnd) {
    view.gameStateSummary = phaseName(game.phase());
  }
  return view;
}

void Application::setCatalog(GameplayCatalog catalog) {
  catalog_ = std::move(catalog);
}

std::vector<UiCommand> Application::openGameplay(GameplayScreen screen) {
  std::vector<UiCommand> commands;
  if (inGameplay()) {
    enterGameplay(screen, commands);
  }
  return commands;
}

std::vector<UiCommand> Application::pageNext() {
  const auto *source = inGameplay() ? gameplayPagedList(gameplay_, catalog_) : nullptr;
  if (!source || (page_ + 1) * kGameplayPageSize >= source->size()) {
    return {};
  }
  ++page_;
  clampSelection();
  rejection_.reset();
  return {UiEvent{ScreenChanged{screen_}}};
}

std::vector<UiCommand> Application::pagePrevious() {
  if (!inGameplay() || page_ == 0) {
    return {};
  }
  --page_;
  clampSelection();
  rejection_.reset();
  return {UiEvent{ScreenChanged{screen_}}};
}

void Application::setActionContext(
    std::size_t player,
    std::size_t subject,
    std::size_t target,
    std::size_t module,
    std::size_t row,
    std::size_t column) noexcept {
  context_player_ = player;
  context_subject_ = subject;
  context_target_ = target;
  context_module_ = module;
  context_row_ = row;
  context_column_ = column;
}

void Application::setAmount(std::uint32_t amount_ticks) noexcept {
  amount_ticks_ = amount_ticks;
}

void Application::setOption(std::uint8_t option) noexcept {
  option_ = option;
}

game::LegalAction Application::makeAction(game::LegalActionKind kind) const noexcept {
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

std::vector<UiCommand> Application::tick(Clock now) {
  std::vector<UiCommand> commands;
  if (stage_ == StartupStage::kBoot) {
    if (!hold_started_valid_) {
      beginPresentationHold(now);
    } else if (now >= hold_started_ && now - hold_started_ >= kBootHold) {
      setStage(StartupStage::kOpening, commands);
      beginPresentationHold(now);
    }
    return commands;
  }
  if (stage_ == StartupStage::kOpening) {
    if (hold_started_valid_ && now >= hold_started_ &&
        now - hold_started_ >= kOpeningHold) {
      hold_started_valid_ = false;
      setStage(StartupStage::kDisplayMode, commands);
    }
    return commands;
  }
  if (stage_ == StartupStage::kMissionLoading) {
    setStage(StartupStage::kMissionProfile, commands);
    beginPresentationHold(now);
    return commands;
  }
  if ((stage_ == StartupStage::kMissionProfile ||
       stage_ == StartupStage::kNews) &&
      hold_started_valid_ && now >= hold_started_ &&
      now - hold_started_ >= kPresentationHold) {
    hold_started_valid_ = false;
    if (stage_ == StartupStage::kMissionProfile) {
      setStage(StartupStage::kPlayerSetup, commands);
    } else {
      settlement_news_complete_ = true;
      setStage(StartupStage::kPlayerTurn, commands);
    }
    return commands;
  }

  if (game_.phase() != game::Phase::kSettlement) {
    settlement_news_complete_ = false;
  }
  const bool turnStage = stage_ == StartupStage::kPlayerSetup ||
      stage_ == StartupStage::kPlayerTurn || stage_ == StartupStage::kComputerTurn;
  if (stage_ == StartupStage::kSettlement) {
    setStage(StartupStage::kNews, commands);
    beginPresentationHold(now);
  } else if (turnStage && game_.phase() == game::Phase::kPlayerTurn) {
    if (stage_ != StartupStage::kPlayerTurn) {
      setStage(StartupStage::kPlayerTurn, commands);
    } else if (game_.state().quarter != quarter_seen_) {
      // Next Quarter ran: the news follows, whatever the screen was.
      quarter_seen_ = game_.state().quarter;
      enterGameplay(GameplayScreen::kNews, commands);
    }
  } else if (turnStage && game_.phase() == game::Phase::kComputerTurn) {
    if (stage_ != StartupStage::kComputerTurn) {
      setStage(StartupStage::kComputerTurn, commands);
    }
  } else if (turnStage && game_.phase() == game::Phase::kSettlement && !settlement_news_complete_) {
    setStage(StartupStage::kSettlement, commands);
  } else if (turnStage && game_.phase() == game::Phase::kMissionEnd) {
    setStage(StartupStage::kMissionEnd, commands);
  }
  return commands;
}

std::vector<UiCommand> Application::input(const ports::InputEvent& event) {
  rejection_.reset();
  return std::visit(
      [this](const auto& value) -> std::vector<UiCommand> {
        using T = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T, ports::KeyEvent>) {
          if (value.key == ports::Key::kCharacter) {
            if (stage_ == StartupStage::kOpening) {
              std::vector<UiCommand> commands;
              setStage(StartupStage::kDisplayMode, commands);
              return commands;
            }
            if (stage_ == StartupStage::kDisplayMode) {
              const auto character = value.character;
              if (character == 'B' || character == 'b') {
                display_mode_ = DisplayMode::kMonochrome;
                std::vector<UiCommand> commands{
                    UiEvent{DisplayModeChanged{display_mode_}}};
                setStage(StartupStage::kTitleMenu, commands);
                return commands;
              }
              if (character == 'C' || character == 'c') {
                display_mode_ = DisplayMode::kColor;
                std::vector<UiCommand> commands{
                    UiEvent{DisplayModeChanged{display_mode_}}};
                setStage(StartupStage::kTitleMenu, commands);
                return commands;
              }
              return reject(RejectionReason::kInvalidRoute, "display-mode");
            }
            if (typingName()) {
              if (pending_name_.size() >= kMaxNameLength) {
                return reject(RejectionReason::kInvalidInput, "name-length");
              }
              pending_name_.push_back(static_cast<char>(value.character));
              return {UiEvent{NameEdited{pending_name_}}};
            }
            switch (value.character) {
              case 'i':
              case 'I':
              case 'j':
              case 'J':
                return moveSelection(false);
              case 'k':
              case 'K':
              case 'm':
              case 'M':
                return moveSelection(true);
              default:
                break;
            }
            if (value.character == ' ' || value.character == 'g' ||
                value.character == 'G') {
              return acceptMenuItem(active_item_.value_or(0));
            }
            return reject(RejectionReason::kInvalidInput, "character");
          }
          if (value.key == ports::Key::kReturn) {
            if (stage_ == StartupStage::kOpening) {
              std::vector<UiCommand> commands;
              setStage(StartupStage::kDisplayMode, commands);
              return commands;
            }
            return acceptMenuItem(active_item_.value_or(0));
          }
          if (value.key == ports::Key::kEscape) {
            return back();
          }
          if (value.key == ports::Key::kLeft && typingName()) {
            // The original Backspace (0x08) arrives as the left arrow.
            if (pending_name_.empty()) {
              return {};
            }
            pending_name_.pop_back();
            return {UiEvent{NameEdited{pending_name_}}};
          }
          if (value.key == ports::Key::kUp ||
              value.key == ports::Key::kLeft) {
            return moveSelection(false);
          }
          if (value.key == ports::Key::kDown ||
              value.key == ports::Key::kRight) {
            return moveSelection(true);
          }
          return reject(RejectionReason::kInvalidInput, "key");
        } else if constexpr (std::is_same_v<T, ports::PointerEvent>) {
          active_item_ = value.selection.cell;
          clampSelection();
          return active_item_ ? std::vector<UiCommand>{
                                    UiEvent{SelectionChanged{*active_item_}}}
                              : std::vector<UiCommand>{};
        } else {
          return reject(RejectionReason::kBlockedRoute, "shortcut");
        }
      },
      event);
}

std::vector<UiCommand> Application::moveSelection(bool forward) {
  if (active_item_) {
    if (forward) {
      ++*active_item_;
      clampSelection();
    } else if (*active_item_ > 0) {
      --*active_item_;
    }
  }
  return active_item_ ? std::vector<UiCommand>{UiEvent{
                            SelectionChanged{*active_item_}}}
                      : std::vector<UiCommand>{};
}

void Application::commandRejected(RejectionReason, std::string route) {
  rejection_ = std::move(route);
}

GameplayMenu Application::gameplayMenu() const {
  return ui::gameplayMenu(gameplay_, game_, catalog_, page_);
}

std::vector<MenuItem> Application::currentItems() const {
  if (inGameplay()) {
    return gameplayMenu().items;
  }
  return startupMenu(screen_, editing_player_.has_value(), old_game_available_);
}

namespace {

std::vector<std::string> gameplayDetails(
    GameplayScreen screen,
    const game::Game &game,
    const GameplayCatalog &catalog,
    std::size_t page) {
  if (screen == GameplayScreen::kNews && !catalog.news.empty()) {
    const std::size_t index = std::min(page * kGameplayPageSize, catalog.news.size() - 1);
    return {catalog.news[index]};
  }
  if (screen == GameplayScreen::kMissionEnd) {
    std::vector<std::string> result{"Scoring complete"};
    if (game.winnerBits() != 0) {
      result.push_back("Winner bits: " + std::to_string(game.winnerBits()));
    }
    return result;
  }
  return {};
}

} // namespace

ScreenView Application::view() const {
  auto result = makeScreenView(screen_, display_mode_, currentItems(), active_item_, game_);
  if (inGameplay()) {
    result.title = gameplayTitle(gameplay_);
    result.textRows = gameplayDetails(gameplay_, game_, catalog_, page_);
    result.gameStateSummary = gameplaySummary(game_);
  }
  result.rejection = rejection_;
  return result;
}

void Application::setScreen(ScreenId screen,
                             std::vector<UiCommand>& commands) {
  screen_ = screen;
  active_item_ = currentItems().empty() ? std::nullopt : std::optional<std::size_t>{0};
  commands.emplace_back(UiEvent{ScreenChanged{screen_}});
}

void Application::setStage(StartupStage stage,
                           std::vector<UiCommand>& commands) {
  stage_ = stage;
  if (stage_ == StartupStage::kPlayerTurn || stage_ == StartupStage::kComputerTurn) {
    gameplay_ = GameplayScreen::kPlayers;
    quarter_seen_ = game_.state().quarter;
  } else if (stage_ == StartupStage::kMissionEnd) {
    gameplay_ = GameplayScreen::kMissionEnd;
  }
  page_ = 0;
  setScreen(inGameplay() ? gameplayScreenId(gameplay_, false) : screenForStage(stage_), commands);
}

void Application::enterGameplay(GameplayScreen next, std::vector<UiCommand> &commands) {
  gameplay_ = next;
  page_ = 0;
  setScreen(gameplayScreenId(gameplay_, false), commands);
}

void Application::beginPresentationHold(Clock now) noexcept {
  hold_started_ = now;
  hold_started_valid_ = true;
}

std::vector<UiCommand> Application::reject(RejectionReason reason,
                                           const std::string& route) {
  rejection_ = route;
  return {UiEvent{RejectedCommand{reason, route}}};
}

std::vector<UiCommand> Application::back() {
  if (inGameplay()) {
    if (const auto destination = gameplayBack(gameplay_)) {
      std::vector<UiCommand> commands;
      enterGameplay(*destination, commands);
      return commands;
    }
  }
  return reject(RejectionReason::kBlockedRoute, "back");
}

std::vector<UiCommand> Application::acceptGameplayItem(std::size_t item) {
  const GameplayMenu menu = gameplayMenu();
  const auto routeOf = [&](std::size_t index) {
    return index < menu.routes.size() && !menu.routes[index].empty()
        ? std::string(menu.routes[index])
        : "Gameplay route rejected: " + gameplayTitle(gameplay_);
  };
  if (item >= menu.items.size()) {
    return reject(RejectionReason::kInvalidInput, routeOf(item));
  }
  if (!menu.items[item].selectable) {
    return reject(RejectionReason::kBlockedRoute, routeOf(item));
  }
  active_item_ = item;

  const MenuEffect effect = item < menu.effects.size() ? menu.effects[item] : MenuEffect::kNavigate;
  std::vector<UiCommand> commands;
  switch (effect) {
  case MenuEffect::kNextQuarter:
    // The screen that follows (news or mission end) comes from the game's
    // phase and quarter on the next tick, never from host time.
    return {GameUiCommand{game::NextQuarter{}}};
  case MenuEffect::kSave:
    return {UiEvent{SaveRequested{}}};
  case MenuEffect::kRestart:
    return {UiEvent{RestartRequested{}}};
  case MenuEffect::kTitle:
    setStage(StartupStage::kTitleMenu, commands);
    return commands;
  case MenuEffect::kNavigate:
    break;
  }

  if (gameplay_ == GameplayScreen::kTradePartner) {
    context_subject_ = item;
    if (pending_trade_) {
      return {GameUiCommand{makeAction(*pending_trade_)}};
    }
  }
  if (item == 0) {
    if (gameplay_ == GameplayScreen::kTradeModules) {
      pending_trade_ = game::LegalActionKind::kTradeModule;
    } else if (gameplay_ == GameplayScreen::kTradeTechnology) {
      pending_trade_ = game::LegalActionKind::kTradeTechnology;
    } else if (gameplay_ == GameplayScreen::kTradeCash) {
      pending_trade_ = game::LegalActionKind::kTradeCash;
    }
  }

  if (!menu.actions.empty()) {
    const game::LegalActionKind action =
        item < menu.actions.size() ? menu.actions[item] : kNoAction;
    if (action != kNoAction) {
      return {GameUiCommand{makeAction(action)}};
    }
  }
  if (!menu.destinations.empty()) {
    enterGameplay(
        item < menu.destinations.size() ? menu.destinations[item] : menu.destinations.back(),
        commands);
    return commands;
  }
  return reject(RejectionReason::kBlockedRoute, routeOf(item));
}

std::vector<UiCommand> Application::acceptMenuItem(std::size_t item) {
  if (inGameplay()) {
    return acceptGameplayItem(item);
  }
  const auto *route = startupRouteAt(
      startupRouteScreen(screen_, editing_player_.has_value()), item, old_game_available_);
  if (route && route->blocked) {
    return reject(RejectionReason::kBlockedRoute, route->id);
  }
  if (stage_ == StartupStage::kTitleMenu) {
    if (item == 0) {
      std::vector<UiCommand> commands{
          GameUiCommand{game::ChooseTitle{game::TitleChoice::kNewGame}}};
      setStage(StartupStage::kMissionChoice, commands);
      return commands;
    }
    if (item == 1 && old_game_available_) {
      return {GameUiCommand{game::ChooseTitle{game::TitleChoice::kOldGame}}};
    }
  } else if (stage_ == StartupStage::kMissionChoice) {
    if (item < 7) {
      std::vector<UiCommand> commands{
          GameUiCommand{game::ChooseMission{item}}};
      setStage(StartupStage::kMissionLoading, commands);
      return commands;
    }
  } else if (stage_ == StartupStage::kPlayerSetup) {
    if (editing_player_) {
      if (item > 1) {
        return reject(RejectionReason::kInvalidRoute, "player-type");
      }
      pending_type_ = item == 0 ? game::PlayerKind::kHuman
                                : game::PlayerKind::kComputer;
      auto setup = game_.playerSetups()[*editing_player_];
      setup.name = pending_name_;
      setup.kind = pending_type_;
      const auto player = *editing_player_;
      editing_player_.reset();
      std::vector<UiCommand> commands{
          GameUiCommand{game::ConfigurePlayer{player, std::move(setup)}}};
      setScreen(ScreenId::kPlayerSetup, commands);
      return commands;
    }
    if (item < 4) {
      editing_player_ = item;
      pending_name_ = game_.playerSetups()[item].name.empty() ? "Player " + std::to_string(item + 1)
                                                              : game_.playerSetups()[item].name;
      pending_type_ = game_.playerSetups()[item].kind;
      std::vector<UiCommand> commands;
      setScreen(ScreenId::kPlayerType, commands);
      return commands;
    }
  }
  return reject(RejectionReason::kInvalidRoute, "startup-selection");
}

void Application::clampSelection() noexcept {
  const auto size = currentItems().size();
  if (size == 0) {
    active_item_.reset();
  } else if (!active_item_) {
    active_item_ = 0;
  } else if (*active_item_ >= size) {
    active_item_ = size - 1;
  }
}

}  // namespace eos::ui
