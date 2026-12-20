#include "Application.hpp"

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

std::vector<MenuItem> menuFor(ScreenId screen, bool editing_type,
                              bool old_game_available) {
  if (screen == ScreenId::kBoot) {
    return {};
  }
  auto routeScreen = screen;
  if (screen == ScreenId::kDisplayMode) {
    routeScreen = ScreenId::kBoot;
  } else if (screen == ScreenId::kPlayerSetup && editing_type) {
    routeScreen = ScreenId::kPlayerType;
  }
  std::vector<MenuItem> items;
  for (const auto& route : startupRoutes()) {
    if (route.from == routeScreen) {
      const bool oldGame = route.id == "route-5B-7-1";
      items.push_back({route.label,
                       oldGame ? old_game_available : !route.blocked});
    }
  }
  return items;
}

}  // namespace

const std::vector<StartupRoute>& startupRoutes() {
  static const std::vector<StartupRoute> routes{
      {"route-boot-tv-B", "display-monochrome", ScreenId::kBoot,
       ScreenId::kTitleMenu, std::nullopt, false},
      {"route-boot-tv-C", "display-color", ScreenId::kBoot,
       ScreenId::kTitleMenu, std::nullopt, false},
      {"route-5B-7-0", "new-game", ScreenId::kTitleMenu,
       ScreenId::kMissionChoice, std::nullopt, false},
      {"route-5B-7-1", "old-game", ScreenId::kTitleMenu,
       ScreenId::kBlocked, std::nullopt, true},
      {"route-5C-7-0", "choose-mission:0", ScreenId::kMissionChoice,
       ScreenId::kMissionLoading, 0, false},
      {"route-5C-7-1", "choose-mission:1", ScreenId::kMissionChoice,
       ScreenId::kMissionLoading, 1, false},
      {"route-5C-7-2", "choose-mission:2", ScreenId::kMissionChoice,
       ScreenId::kMissionLoading, 2, false},
      {"route-5C-7-3", "choose-mission:3", ScreenId::kMissionChoice,
       ScreenId::kMissionLoading, 3, false},
      {"route-5C-7-4", "choose-mission:4", ScreenId::kMissionChoice,
       ScreenId::kMissionLoading, 4, false},
      {"route-5C-7-5", "choose-mission:5", ScreenId::kMissionChoice,
       ScreenId::kMissionLoading, 5, false},
      {"route-5C-7-6", "choose-mission:6", ScreenId::kMissionChoice,
       ScreenId::kMissionLoading, 6, false},
      {"route-5C-8-0", "blocked:mission-disk-creation",
       ScreenId::kMissionChoice, ScreenId::kBlocked, std::nullopt, true},
      {"route-3A-7-0", "player:0", ScreenId::kPlayerSetup,
       ScreenId::kPlayerType, 0, false},
      {"route-3A-7-1", "player:1", ScreenId::kPlayerSetup,
       ScreenId::kPlayerType, 1, false},
      {"route-3A-7-2", "player:2", ScreenId::kPlayerSetup,
       ScreenId::kPlayerType, 2, false},
      {"route-3A-7-3", "player:3", ScreenId::kPlayerSetup,
       ScreenId::kPlayerType, 3, false},
      {"route-3B-7-0", "configure-human", ScreenId::kPlayerType,
       ScreenId::kPlayerSetup, 0, false},
      {"route-3B-7-1", "configure-computer", ScreenId::kPlayerType,
       ScreenId::kPlayerSetup, 1, false},
      {"route-3A-8-0", "next-quarter", ScreenId::kPlayerTurn,
       ScreenId::kNews, std::nullopt, false},
  };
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
}

void Application::syncFromGame() {
  switch (game_.phase()) {
    case game::Phase::kMissionChoice:
      stage_ = StartupStage::kMissionChoice;
      screen_ = ScreenId::kMissionChoice;
      break;
    case game::Phase::kPlayerSetup:
      stage_ = StartupStage::kPlayerSetup;
      screen_ = ScreenId::kPlayerSetup;
      break;
    case game::Phase::kPlayerTurn:
      stage_ = StartupStage::kPlayerTurn;
      screen_ = ScreenId::kPlayerTurn;
      break;
    case game::Phase::kComputerTurn:
      stage_ = StartupStage::kComputerTurn;
      screen_ = ScreenId::kPlayerTurn;
      break;
    case game::Phase::kSettlement:
      stage_ = StartupStage::kSettlement;
      screen_ = ScreenId::kSettlement;
      break;
    case game::Phase::kMissionEnd:
      stage_ = StartupStage::kMissionEnd;
      screen_ = ScreenId::kMissionEnd;
      break;
    case game::Phase::kTitle:
      stage_ = StartupStage::kTitleMenu;
      screen_ = ScreenId::kTitleMenu;
      break;
  }
  editing_player_.reset();
  hold_started_valid_ = false;
  clampSelection();
}

ScreenView makeScreenView(ScreenId screen, DisplayMode displayMode,
                          const std::vector<MenuItem>& items,
                          std::optional<std::size_t> activeItem,
                          const game::Game& game) {
  const char* title = "";
  std::vector<std::string> rows;
  std::optional<PictureId> view_picture;
  switch (screen) {
    case ScreenId::kBoot:
      title = "EARTH ORBIT STATIONS";
      view_picture = PictureId::kBootSplash;
      break;
    case ScreenId::kOpening:
      title = "opening";
      view_picture = PictureId::kTitle;
      break;
    case ScreenId::kDisplayMode:
      title = "television-question";
      rows = {"COLOR OR BLACK AND WHITE?", "PRESS C OR B"};
      break;
    case ScreenId::kTitleMenu:
      title = "start";
      break;
    case ScreenId::kMissionChoice:
      title = "missions";
      break;
    case ScreenId::kMissionLoading:
      title = "loading";
      break;
    case ScreenId::kMissionProfile:
      title = "mission-profile";
      break;
    case ScreenId::kPlayerSetup:
    case ScreenId::kPlayerType:
    case ScreenId::kPlayerTurn:
      title = "players";
      break;
    case ScreenId::kSettlement:
    case ScreenId::kNews:
      title = "news";
      break;
    case ScreenId::kMissionEnd:
      title = "mission-end";
      break;
    case ScreenId::kBlocked:
      title = "blocked";
      break;
  }
  ScreenView view;
  view.screen = screen;
  view.displayMode = displayMode;
  view.title = title;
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
  if (stage_ == StartupStage::kSettlement) {
    setStage(StartupStage::kNews, commands);
    beginPresentationHold(now);
  } else if ((stage_ == StartupStage::kPlayerSetup ||
              stage_ == StartupStage::kPlayerTurn ||
              stage_ == StartupStage::kComputerTurn) &&
             game_.phase() == game::Phase::kPlayerTurn) {
    setStage(StartupStage::kPlayerTurn, commands);
  } else if ((stage_ == StartupStage::kPlayerSetup ||
              stage_ == StartupStage::kPlayerTurn ||
              stage_ == StartupStage::kComputerTurn) &&
             game_.phase() == game::Phase::kComputerTurn) {
    setStage(StartupStage::kComputerTurn, commands);
  } else if ((stage_ == StartupStage::kPlayerSetup ||
              stage_ == StartupStage::kPlayerTurn ||
              stage_ == StartupStage::kComputerTurn) &&
             game_.phase() == game::Phase::kSettlement &&
             !settlement_news_complete_) {
    setStage(StartupStage::kSettlement, commands);
  } else if (game_.phase() == game::Phase::kMissionEnd &&
             stage_ != StartupStage::kMissionEnd) {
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
              return reject(RejectionReason::kInvalidRoute,
                            "route-boot-tv-invalid");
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
            return reject(RejectionReason::kBlockedRoute, "back");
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

ScreenView Application::view() const {
  auto items =
      menuFor(screen_, editing_player_.has_value(), old_game_available_);
  auto active = active_item_;
  if (screen_ == ScreenId::kTitleMenu && !old_game_available_ &&
      items.size() > 1) {
    items.erase(items.begin() + 1);
    if (active && *active == 1) {
      active.reset();
    }
  }
  auto result = makeScreenView(screen_, display_mode_, items, active, game_);
  result.rejection = rejection_;
  return result;
}

void Application::setScreen(ScreenId screen,
                             std::vector<UiCommand>& commands) {
  screen_ = screen;
  active_item_ = menuFor(screen_, editing_player_.has_value(),
                         old_game_available_)
                         .empty()
                     ? std::nullopt
                     : std::optional<std::size_t>{0};
  commands.emplace_back(UiEvent{ScreenChanged{screen_}});
}

void Application::setStage(StartupStage stage,
                           std::vector<UiCommand>& commands) {
  stage_ = stage;
  setScreen(screenForStage(stage_), commands);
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

std::vector<UiCommand> Application::acceptMenuItem(std::size_t item) {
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
    if (item == 1) {
      return reject(RejectionReason::kUnsupportedOldGame, "route-5B-7-1");
    }
  } else if (stage_ == StartupStage::kMissionChoice) {
    if (item < 7) {
      std::vector<UiCommand> commands{
          GameUiCommand{game::ChooseMission{item}}};
      setStage(StartupStage::kMissionLoading, commands);
      return commands;
    }
    if (item == 7) {
      return reject(RejectionReason::kBlockedRoute, "route-5C-8-0");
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
      pending_name_ = game_.playerSetups()[item].name;
      pending_type_ = game_.playerSetups()[item].kind;
      std::vector<UiCommand> commands;
      setScreen(ScreenId::kPlayerType, commands);
      return commands;
    }
  } else if (stage_ == StartupStage::kPlayerTurn && item == 0) {
    return {GameUiCommand{game::NextQuarter{}}};
  }
  return reject(RejectionReason::kInvalidRoute, "startup-selection");
}

void Application::clampSelection() noexcept {
  const auto items =
      menuFor(screen_, editing_player_.has_value(), old_game_available_);
  if (items.empty()) {
    active_item_.reset();
  } else if (!active_item_ || *active_item_ >= items.size()) {
    active_item_ = items.size() - 1;
  }
}

}  // namespace eos::ui
