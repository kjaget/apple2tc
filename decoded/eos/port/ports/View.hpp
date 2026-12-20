#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace eos::ports {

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

// A full-screen picture a host draws behind or instead of text.
enum class PictureId {
  kBootSplash,
  kTitle,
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
  std::optional<PictureId> picture;
  // Route of the last rejected input or command, until the next input.
  std::optional<std::string> rejection;
};

}  // namespace eos::ports
