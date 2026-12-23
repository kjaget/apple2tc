#include "Rebalanced.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace eos::state {
namespace {

// What changes of one module type; an empty field stays as the record has it. Prices and
// charges are in whole mcr.
struct Change {
  std::size_t module{};
  std::optional<std::uint32_t> price;
  std::optional<std::uint32_t> charge;
  std::optional<std::int8_t> life;
  std::optional<std::int8_t> galleyGym;
  std::optional<std::int8_t> power;
  std::optional<std::uint8_t> need; // the level of letter A to reach; the technology stays
};

constexpr auto _ = std::nullopt;
constexpr Change kChanges[] = {
    // module, price, charge, life, gym, power, need
    {5, _, _, _, _, _, 30}, // Life LH2
    {9, _, _, _, _, 60, _}, // Solar Collector
    {10, 26, 26, _, _, _, 30}, // Energy Platform
    {11, 22, _, -2, -2, _, _}, // Chemical Lab
    {12, 30, _, -3, -3, _, _}, // Space Telescope
    {13, 19, _, _, _, _, _}, // Weather Center
    {14, 35, _, -3, -3, _, _}, // Computer Lab
    {15, 38, 18, _, _, _, _}, // Communications
    {16, 36, 33, _, _, _, 30}, // Deep Space Relay
    {17, 22, _, _, _, _, _}, // Resource Platform
    {18, _, 11, _, _, _, 30}, // Forestry Lab
    {19, 48, 44, -3, -3, -25, 30}, // Agriculture Lab
    {20, _, _, _, _, _, 30}, // Biology Lab
    {21, 34, _, _, _, _, _}, // Pharmaceutic Lab
    {22, 74, _, _, _, _, _}, // ShuttlePort
    {23, 20, 21, _, _, _, 50}, // SpaceTug
    {24, _, _, _, _, _, 60}, // Space Alloys Lab
    {25, 35, 33, -3, -3, _, 50}, // Fabrication Lab
    {26, 30, _, _, _, _, _}, // Building Platform
};

constexpr std::size_t kMarsRescue = 3;
constexpr std::uint8_t kMarsRescueQuarters = 16; // the record has 14
constexpr std::uint32_t kTicksPerMcr = 10;

eos::model::Megacredits mcr(std::uint32_t value) {
  return eos::model::Megacredits::from_ticks_unchecked(value * kTicksPerMcr);
}

} // namespace

void applyRebalanced(GameState &state) {
  for (const auto &change : kChanges) {
    auto &module = state.module_definitions[change.module];
    if (change.price)
      module.purchase_price = mcr(*change.price);
    if (change.charge)
      module.base_charge = mcr(*change.charge);
    if (change.life)
      module.life = *change.life;
    if (change.galleyGym)
      module.galley_gym = *change.galleyGym;
    if (change.power)
      module.power = *change.power;
    if (change.need) {
      module.prerequisite_letter = 'A';
      module.prerequisite_number = *change.need;
    }
  }
  state.play.rules.wideAdSum = true;
  state.play.rules.sameTime = true;
  if (state.play.mission == kMarsRescue)
    state.mission.quarter_limit = kMarsRescueQuarters;
  state.play.rules.equalGoals = true;
  state.play.rules.levelGrowth = 10;
  state.play.rules.lastLevel = 2599; // Z 99
  state.play.rules.fallChance = 5;
  state.play.rules.leastCost = 50;
  // Last: the values above are the ones at New Game.
  for (auto &module : state.module_definitions) {
    module.first_operating_cost = module.operating_cost;
    module.first_purchase_price = module.purchase_price;
  }
}

} // namespace eos::state
