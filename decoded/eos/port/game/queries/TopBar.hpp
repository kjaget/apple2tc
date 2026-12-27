#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"
#include "Calendar.hpp"

namespace eos::game::queries {

struct TopBar {
  eos::model::Megacredits cash{};
  // cash - last_quarter_cash ($F012 - $F016, finance.md section 3).
  eos::model::MegacreditDelta cashDelta{};
  Date date;
  std::uint8_t quarter{};
  // mission.quarter_limit; 0 means the mission has no limit, or is played on after it.
  std::uint8_t quarterLimit{};
  Phase phase{Phase::kTitle};
  // Players of kind Human, in slot order.
  std::vector<std::size_t> humanPlayers;
  // The flags SetupGame stored (Game::ruleFlags).
  RuleFlags rules;
};

[[nodiscard]] TopBar topBar(const Game &game, std::size_t player);

} // namespace eos::game::queries
