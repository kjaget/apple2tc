#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"

// The Advertise screen's read side (op 68; kb/notes/activities.md R10, inferred).
namespace eos::game::queries {

struct AdOffer {
  std::size_t kind{}; // 0-6; the screen's names are design text
  eos::model::Megacredits price{}; // (kind + 1) x 10.0
  bool affordable{};
};

struct AdOffers {
  // Ads flag on (HA10) and a turn of this human player.
  bool enabled{};
  eos::model::Megacredits cash{};
  std::array<AdOffer, 7> offers{};
  // Ads take effect when the quarter ends, and the points the player ordered in this quarter for
  // each activity.
  bool atQuarterEnd{};
  std::array<std::uint16_t, 16> ordered{};
};

[[nodiscard]] AdOffers adOffers(const Game &game, std::size_t player);

} // namespace eos::game::queries
