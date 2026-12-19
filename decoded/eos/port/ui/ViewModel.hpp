#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace eos::game {
class Game;
}

namespace eos::ui {

enum class ScreenId {
  kBoot,
  kOpening,
  kDisplayMode,
  kTitleMenu,
  kMissionChoice,
  kMissionLoading,
  kMissionProfile,
  kPlayerSetup,
  kPlayerType,
  kPlayerTurn,
  kSettlement,
  kNews,
  kMissionEnd,
  kBlocked,
};

enum class DisplayMode {
  kUnselected,
  kMonochrome,
  kColor,
};

struct MenuItem {
  std::string label;
  bool selectable{true};
};

struct ScreenView {
  ScreenId screen{ScreenId::kBoot};
  DisplayMode displayMode{DisplayMode::kUnselected};
  std::string title;
  std::vector<std::string> textRows;
  std::vector<MenuItem> selectableItems;
  std::optional<std::size_t> activeItem;
  std::optional<std::string> gameStateSummary;
};

[[nodiscard]] ScreenView makeScreenView(
    ScreenId screen, DisplayMode displayMode,
    const std::vector<MenuItem>& items, std::optional<std::size_t> activeItem,
    const game::Game& game);

}  // namespace eos::ui
