#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <algorithm>
#include <string>
#include <variant>
#include <vector>

namespace eos::ports {

enum class Scene {
  kBoot,
  kTitle,
  kMissionChoice,
  kPlayerSetup,
  kPlayerTurn,
  kConstruction,
  kActivities,
  kResearch,
  kBank,
  kTrade,
  kNews,
  kMissionProfile,
  kLibrary,
  kIncomeSummary,
  kWhoWinning,
  kStationSummary,
  kModuleSummary,
  kMissionEnd,
};

using SlotId = std::uint8_t;
using CellId = std::size_t;

struct Slot {
  SlotId id{};
  std::size_t rows{};
  std::size_t columns{};
  Scene next{Scene::kPlayerTurn};
};

struct Selection {
  SlotId slot{};
  CellId cell{};
};

struct ShowScene {
  Scene scene;
  std::optional<std::string> title{};
};

struct SetSlots {
  std::vector<Slot> slots;
};

struct Select {
  Selection selection;
};

struct MoveSelection {
  int row_delta{};
  int column_delta{};
};

struct ClearSelection {};
struct Back {};
struct Refresh {};

using SceneCommand =
    std::variant<ShowScene, SetSlots, Select, MoveSelection, ClearSelection,
                 Back, Refresh>;

struct SceneState {
  Scene scene{Scene::kBoot};
  std::optional<std::string> title;
  std::vector<Slot> slots;
  std::optional<Selection> selection;

  void apply(const SceneCommand &command);
  void apply(const ShowScene &command) {
    scene = command.scene;
    title = command.title;
    slots.clear();
    selection.reset();
  }
  void apply(const SetSlots &command) { slots = command.slots; }
  void apply(const Select &command) {
    const auto found = std::find_if(
        slots.begin(), slots.end(),
        [&](const Slot &slot) { return slot.id == command.selection.slot; });
    if (found == slots.end() || !found->rows || !found->columns ||
        command.selection.cell >= found->rows * found->columns) {
      return;
    }
    selection = command.selection;
  }
  void apply(const MoveSelection &command) {
    if (!selection) {
      return;
    }
    const auto found = std::find_if(
        slots.begin(), slots.end(),
        [&](const Slot &slot) { return slot.id == selection->slot; });
    if (found == slots.end() || !found->rows || !found->columns) {
      return;
    }
    const auto row = static_cast<std::ptrdiff_t>(
                         selection->cell / found->columns) +
                     command.row_delta;
    const auto column = static_cast<std::ptrdiff_t>(
                            selection->cell % found->columns) +
                        command.column_delta;
    if (row >= 0 && column >= 0 &&
        static_cast<std::size_t>(row) < found->rows &&
        static_cast<std::size_t>(column) < found->columns) {
      selection->cell =
          static_cast<std::size_t>(row) * found->columns +
          static_cast<std::size_t>(column);
    }
  }
  void apply(const ClearSelection &) { selection.reset(); }
  void apply(const Back &) {}
  void apply(const Refresh &) {}
};

inline void SceneState::apply(const SceneCommand &command) {
  std::visit([this](const auto &value) { apply(value); }, command);
}

}  // namespace eos::ports
