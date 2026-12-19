#include "StartupPresenter.hpp"

#include <algorithm>
#include <array>
#include <type_traits>
#include <utility>

namespace eos::ui {
namespace {

constexpr std::size_t kOpeningSteps = 228;
constexpr Clock kProfileHold = 80;

const data::StartupAssetRecord& startupAsset(std::string_view name) {
  const auto found =
      std::find_if(std::begin(data::kStartupAssets),
                   std::end(data::kStartupAssets),
                   [name](const data::StartupAssetRecord& asset) {
                     return asset.name == name;
                   });
  return found == std::end(data::kStartupAssets) ? data::kStartupAssets[0]
                                                : *found;
}

ScreenId screenFor(StartupStage stage) {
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
    case StartupStage::kPlayerTurn:
      return ScreenId::kPlayerSetup;
    case StartupStage::kBlocked:
      return ScreenId::kBlocked;
    default:
      return ScreenId::kPlayerSetup;
  }
}

// Names and player text are from kb/notes/scenes-start.md section 1.
constexpr std::array<const char*, 7> kMissionNames{{
    "Research", "Dry Dock", "Shuttle!", "Mars Rescue", "Lunar Base",
    "Space Colony", "Search Life",
}};

std::string routeLabel(ScreenId from, std::size_t item) {
  std::size_t seen = 0;
  for (const auto& route : startupRoutes()) {
    if (route.from == from && seen++ == item) {
      return route.label;
    }
  }
  return {};
}

}  // namespace

StartupPresenter::StartupPresenter(game::Controller& controller)
    : controller_(controller) {}

StartupFrame StartupPresenter::frame() const {
  if (stage_ == StartupStage::kBoot) {
    const auto& asset = startupAsset("eos-logo-lores");
    return {StartupFrameKind::kLoResSplash,
            data::decoded_pixels(asset.payload.data, asset.width, asset.height),
            0, std::nullopt};
  }
  if (stage_ == StartupStage::kOpening) {
    const auto& asset = startupAsset("title-hires");
    return {StartupFrameKind::kOpening,
            data::decoded_pixels(asset.payload.data, asset.width, asset.height),
            opening_step_,
            std::nullopt};
  }
  // The semantic clear immediately follows the 228th animation frame.
  if (stage_ == StartupStage::kDisplayMode && !current_presented_) {
    return {StartupFrameKind::kTextClear, std::nullopt, kOpeningSteps,
            std::nullopt};
  }
  return {StartupFrameKind::kScreen, std::nullopt, opening_step_, view()};
}

void StartupPresenter::present() {
  current_presented_ = true;
}

void StartupPresenter::tick(Clock now) {
  if (!current_presented_) {
    return;
  }
  current_presented_ = false;
  if (stage_ == StartupStage::kBoot) {
    setStage(StartupStage::kOpening);
    return;
  }
  if (stage_ == StartupStage::kOpening) {
    if (++opening_step_ < kOpeningSteps) {
      return;
    }
    setStage(StartupStage::kDisplayMode);
    return;
  }
  if (stage_ == StartupStage::kDisplayMode) {
    return;
  }
  if (stage_ == StartupStage::kMissionLoading) {
    setStage(StartupStage::kPlayerSetup);
    return;
  }
  if (stage_ == StartupStage::kMissionProfile) {
    if (!profile_started_valid_) {
      profile_started_ = now;
      profile_started_valid_ = true;
      return;
    }
    if (now >= profile_started_ &&
        now - profile_started_ >= kProfileHold) {
      profile_started_valid_ = false;
      setStage(StartupStage::kPlayerTurn);
    }
  }
}

void StartupPresenter::runOpening(ports::Clock& clock) {
  while (stage_ == StartupStage::kBoot ||
         stage_ == StartupStage::kOpening) {
    present();
    clock.pause(ports::UiDuration{1});
    tick(static_cast<Clock>(clock.now().count()));
  }
}

std::vector<UiCommand> StartupPresenter::input(
    const ports::InputEvent& event) {
  return std::visit(
      [this](const auto& value) -> std::vector<UiCommand> {
        using T = std::decay_t<decltype(value)>;
        if constexpr (std::is_same_v<T, ports::KeyEvent>) {
          if (stage_ == StartupStage::kOpening) {
            if (!current_presented_) {
              return reject(RejectionReason::kInvalidInput,
                            "opening-not-presented");
            }
            setStage(StartupStage::kDisplayMode);
            return {UiEvent{ScreenChanged{screen_}}};
          }
          if (value.key == ports::Key::kCharacter) {
            if (stage_ == StartupStage::kDisplayMode) {
              if (value.character == 'B' || value.character == 'b') {
                display_mode_ = DisplayMode::kMonochrome;
              } else if (value.character == 'C' || value.character == 'c') {
                display_mode_ = DisplayMode::kColor;
              } else {
                return reject(RejectionReason::kInvalidRoute,
                              "display-question");
              }
              setStage(StartupStage::kTitleMenu);
              return {UiEvent{DisplayModeChanged{display_mode_}},
                      UiEvent{ScreenChanged{screen_}}};
            }
            if (screen_ == ScreenId::kPlayerType) {
              pending_name_.push_back(
                  static_cast<char>(value.character));
              return {UiEvent{NameEdited{pending_name_}}};
            }
            return reject(RejectionReason::kInvalidInput, "character");
          }
          if (value.key == ports::Key::kEscape) {
            if (screen_ == ScreenId::kPlayerType) {
              editing_player_.reset();
              setScreen(ScreenId::kPlayerSetup);
              return {UiEvent{ScreenChanged{screen_}}};
            }
            return reject(RejectionReason::kBlockedRoute, "cancel");
          }
          if (value.key == ports::Key::kReturn) {
            return acceptItem(active_item_.value_or(0));
          }
          if (value.key == ports::Key::kLeft ||
              value.key == ports::Key::kUp) {
            if (active_item_ && *active_item_) {
              --*active_item_;
            }
            return active_item_
                       ? std::vector<UiCommand>{
                             UiEvent{SelectionChanged{*active_item_}}}
                       : std::vector<UiCommand>{};
          }
          if (value.key == ports::Key::kRight ||
              value.key == ports::Key::kDown) {
            if (active_item_) {
              ++*active_item_;
              clampSelection();
            }
            return active_item_
                       ? std::vector<UiCommand>{
                             UiEvent{SelectionChanged{*active_item_}}}
                       : std::vector<UiCommand>{};
          }
          return reject(RejectionReason::kInvalidInput, "key");
        } else if constexpr (std::is_same_v<T, ports::PointerEvent>) {
          active_item_ = value.selection.cell;
          clampSelection();
          return active_item_
                     ? std::vector<UiCommand>{
                           UiEvent{SelectionChanged{*active_item_}}}
                     : std::vector<UiCommand>{};
        }
        return reject(RejectionReason::kBlockedRoute, "shortcut");
      },
      event);
}

ScreenView StartupPresenter::view() const {
  return makeScreenView(screen_, display_mode_, menuItems(), active_item_,
                        controller_.game());
}

void StartupPresenter::setScreen(ScreenId screen) {
  screen_ = screen;
  const auto items = menuItems();
  active_item_ =
      items.empty() ? std::nullopt : std::optional<std::size_t>{0};
  current_presented_ = false;
}

void StartupPresenter::setStage(StartupStage stage) {
  stage_ = stage;
  setScreen(screenFor(stage));
}

std::vector<UiCommand> StartupPresenter::reject(
    RejectionReason reason, const std::string& route) {
  return {UiEvent{RejectedCommand{reason, route}}};
}

std::vector<UiCommand> StartupPresenter::acceptItem(std::size_t item) {
  std::vector<UiCommand> commands;
  if (stage_ == StartupStage::kTitleMenu) {
    if (item == 0) {
      const game::ChooseTitle choice{game::TitleChoice::kNewGame};
      if (!controller_.process(choice)) {
        return reject(RejectionReason::kInvalidRoute, "new-game");
      }
      commands.emplace_back(GameUiCommand{choice});
      setStage(StartupStage::kMissionChoice);
      return commands;
    }
    return reject(RejectionReason::kUnsupportedOldGame, "old-game");
  }
  if (stage_ == StartupStage::kMissionChoice) {
    if (item >= kMissionNames.size()) {
      return reject(RejectionReason::kBlockedRoute, "mission-disk");
    }
    const game::ChooseMission mission{item};
    if (!controller_.process(mission)) {
      return reject(RejectionReason::kInvalidRoute, "mission");
    }
    commands.emplace_back(GameUiCommand{mission});
    setStage(StartupStage::kMissionLoading);
    return commands;
  }
  if (stage_ == StartupStage::kPlayerSetup) {
    if (screen_ == ScreenId::kPlayerSetup) {
      if (item >= controller_.game().playerSetups().size()) {
        return reject(RejectionReason::kInvalidRoute, "player");
      }
      editing_player_ = item;
      pending_name_ =
          controller_.game().playerSetups()[item].name.empty()
              ? "Player " + std::to_string(item + 1)
              : controller_.game().playerSetups()[item].name;
      pending_type_ = controller_.game().playerSetups()[item].kind;
      setScreen(ScreenId::kPlayerType);
      return {UiEvent{ScreenChanged{screen_}}};
    }
    if (screen_ == ScreenId::kPlayerType && editing_player_) {
      if (item > 1) {
        return reject(RejectionReason::kInvalidRoute, "player-type");
      }
      pending_type_ = item == 0 ? game::PlayerKind::kHuman
                               : game::PlayerKind::kComputer;
      auto setup = controller_.game().playerSetups()[*editing_player_];
      setup.name = pending_name_;
      setup.kind = pending_type_;
      const game::ConfigurePlayer configure{*editing_player_,
                                            std::move(setup)};
      if (!controller_.process(configure)) {
        return reject(RejectionReason::kInvalidInput, "player-name");
      }
      commands.emplace_back(GameUiCommand{configure});
      editing_player_.reset();
      if (controller_.game().phase() == game::Phase::kPlayerTurn) {
        setStage(StartupStage::kMissionProfile);
        profile_started_valid_ = false;
      } else {
        setScreen(ScreenId::kPlayerSetup);
      }
      commands.emplace_back(UiEvent{ScreenChanged{screen_}});
      return commands;
    }
  }
  return reject(RejectionReason::kInvalidRoute, "startup-selection");
}

void StartupPresenter::clampSelection() noexcept {
  const auto items = menuItems();
  if (items.empty()) {
    active_item_.reset();
  } else if (!active_item_ || *active_item_ >= items.size()) {
    active_item_ = items.size() - 1;
  }
}

std::vector<MenuItem> StartupPresenter::menuItems() const {
  if (screen_ == ScreenId::kBoot || screen_ == ScreenId::kOpening ||
      screen_ == ScreenId::kDisplayMode ||
      screen_ == ScreenId::kMissionLoading ||
      screen_ == ScreenId::kMissionProfile) {
    return {};
  }
  if (screen_ == ScreenId::kMissionChoice) {
    std::vector<MenuItem> result;
    result.reserve(kMissionNames.size() + 1);
    for (const auto* name : kMissionNames) {
      result.push_back({name, true});
    }
    result.push_back({routeLabel(ScreenId::kMissionChoice, 7), false});
    return result;
  }
  if (screen_ == ScreenId::kPlayerType) {
    return {{routeLabel(ScreenId::kPlayerType, 0), true},
            {routeLabel(ScreenId::kPlayerType, 1), true}};
  }
  const auto route_screen =
      stage_ == StartupStage::kPlayerTurn ? ScreenId::kPlayerTurn : screen_;
  std::vector<MenuItem> result;
  for (const auto& route : startupRoutes()) {
    if (route.from == route_screen) {
      result.push_back({route.label, !route.blocked});
    }
  }
  return result;
}

}  // namespace eos::ui
