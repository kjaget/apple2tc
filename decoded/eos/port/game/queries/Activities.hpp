#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "../Game.hpp"

// Read side of the Activities list and the demand screens (ops 38, 51, 53).
namespace eos::game::queries {

// How the demand index moved since the last settlement (activities.md R6, screen 51
// legend "Up over 10%", "Up or Even", "Down", "Down over 10%"): a change whose size is
// above a tenth of the demand now is "over 10%".
enum class DemandBucket : std::uint8_t {
  kUpOver10,
  kUpOrEven,
  kDown,
  kDownOver10,
};

// The bucket of a demand index now against the one at the last settlement (both in
// tenths). R6: D0D0 = now - previous, D0D4 = now / 10; the change is over 10% when
// D0D4 - |D0D0| is negative.
[[nodiscard]] DemandBucket demandBucket(std::uint32_t now, std::uint32_t previous);

struct ActivityInfo {
  std::size_t index{}; // the technology record, 0-15
  std::string name;
  // The demand index and its change since the last settlement, in tenths (2000 = 200.0).
  std::uint32_t demand{};
  std::int64_t change{};
  DemandBucket bucket{DemandBucket::kUpOrEven};
  // The player's level letter as the stored byte; not clamped (E and above are
  // possible: the settlement adds to it with no compare against D, $EC24-$EC2C).
  char levelLetter{};
  // The level number inside the letter (+$34+p).
  std::uint8_t levelProgress{};
  // The research that the next level step takes, in thousandths of a point (1000 unless
  // levels get harder), and whether this is the level where the scale ends.
  std::uint32_t nextCost{1000};
  bool lastLevel{};
  // The points the research of the last quarter end found (settlement::pointsFound); a level
  // step costs `nextCost` of them.
  std::uint32_t found{};
  // The Tech points a full letter brings ("Tech Points per Level" of the original's Activity
  // Library), and those the player's level is worth now (settlement::techPoints).
  std::uint32_t pointsPerLetter{};
  std::uint32_t points{};
  // The player has the sponsor of this technology (op 59, activities.md R13).
  bool sponsored{};
  // The module types of the activity (technology bytes +$3C..+$3F, $64 = none).
  std::vector<std::size_t> modules;
};

// The 16 activities with the player's level; empty for a player outside the players.
[[nodiscard]] std::vector<ActivityInfo> activities(const Game &game, std::size_t player);

// The activities (technology records, ascending) whose module list names the module type:
// the inverse of ActivityInfo::modules, so a module contributes to exactly these.
[[nodiscard]] std::vector<std::size_t> activitiesOfModule(const Game &game, std::size_t module);

} // namespace eos::game::queries
