#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "../ports/View.hpp"

namespace eos::game {
class Game;
}

namespace eos::ui {

using ports::DisplayMode;
using ports::MenuItem;
using ports::PictureId;
using ports::ScreenId;
using ports::ScreenView;

[[nodiscard]] ScreenView makeScreenView(
    ScreenId screen, DisplayMode displayMode,
    const std::vector<MenuItem>& items, std::optional<std::size_t> activeItem,
    const game::Game& game);

}  // namespace eos::ui
