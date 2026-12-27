#pragma once

// The module-type / activity cross-highlight shared by Commerce and Research. Every
// membership comes from game::queries (ActivityInfo::modules and activitiesOfModule).
#include <algorithm>
#include <cstddef>
#include <vector>

#include "../../game/queries/Activities.hpp"
#include "../UiState.hpp"
#include "imgui.h"

namespace eos::frontend {

struct ActivityFocus {
  std::vector<std::size_t> modules; // module types marked
  std::vector<std::size_t> activities; // activity indexes marked

  bool hasModule(std::size_t id) const {
    return std::find(modules.begin(), modules.end(), id) != modules.end();
  }
  bool hasActivity(std::size_t index) const {
    return std::find(activities.begin(), activities.end(), index) != activities.end();
  }
};

inline ActivityFocus makeActivityFocus(
    const game::Game &game,
    const UiState &ui,
    const std::vector<game::queries::ActivityInfo> &activities) {
  ActivityFocus focus;
  if (ui.focus == UiState::Focus::Activity) {
    focus.activities.push_back(ui.focusIndex);
    for (const auto &a : activities) {
      if (a.index == ui.focusIndex)
        focus.modules = a.modules;
    }
  } else if (ui.focus == UiState::Focus::Module) {
    focus.modules.push_back(ui.focusIndex);
    focus.activities = game::queries::activitiesOfModule(game, ui.focusIndex);
  }
  return focus;
}

// A click on an activity tile: select it, and mark its module types (again clears).
inline void clickActivity(UiState &ui, std::size_t index) {
  ui.activity = index;
  if (ui.focus == UiState::Focus::Activity && ui.focusIndex == index) {
    ui.focus = UiState::Focus::None;
  } else {
    ui.focus = UiState::Focus::Activity;
    ui.focusIndex = index;
  }
}

// A click on a module type of the top table (again clears).
inline void clickModule(UiState &ui, std::size_t id) {
  if (ui.focus == UiState::Focus::Module && ui.focusIndex == id) {
    ui.focus = UiState::Focus::None;
  } else {
    ui.focus = UiState::Focus::Module;
    ui.focusIndex = id;
  }
}

// Whether the tile of this activity is drawn as chosen. What was pressed last is highlighted, so a
// marked module type takes that from the activity, which the pages still name.
inline bool activityChosen(const UiState &ui, std::size_t index) {
  return ui.activity == index && ui.focus != UiState::Focus::Module;
}

// Call last in the window: a press on empty window space clears the highlight.
inline void clearFocusOnEmptyClick(UiState &ui) {
  if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows) && ImGui::IsMouseClicked(0) && !ImGui::IsAnyItemHovered())
    ui.focus = UiState::Focus::None;
}

} // namespace eos::frontend
