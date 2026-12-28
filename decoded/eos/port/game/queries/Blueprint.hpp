#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"

// The modules of a station as a plan to build them again on another one: what a station template
// holds (port addition, user, 2026-12-28). It is carried out by the ordinary commands.
namespace eos::game::queries {

struct BlueprintModule {
  std::uint8_t module{};
  std::uint8_t cell{}; // its anchor: 12 * row + column
  construction::Rotation rotation{construction::Rotation::kZero};
  construction::UseState use{construction::UseState::kInactive};
};
using Blueprint = std::vector<BlueprintModule>;

// The commands for all modules are sent at once, and a network game takes no more than 200
// messages of a player in one go (net/wire/Limits.hpp).
inline constexpr std::size_t kBlueprintModules = 100;

// The modules of the station in the order of their cells; empty when it has none.
[[nodiscard]] Blueprint blueprintOf(const Game &game, std::size_t station);

// Whether it can be built on an empty station, whatever it costs and needs. All reasons are port
// text.
[[nodiscard]] CommandCheck checkBlueprint(const Game &game, const Blueprint &blueprint);

// The rows and columns that it covers, from the first to the last. In a damaged one they can lie
// outside the grid.
struct BlueprintExtent {
  int top{}, foot{-1}, left{}, right{-1};

  int rows() const {
    return foot - top + 1;
  }
  int columns() const {
    return right - left + 1;
  }
};
[[nodiscard]] BlueprintExtent extentOf(const Game &game, const Blueprint &blueprint);

struct BlueprintTotals {
  eos::model::Megacredits price{};
  std::size_t tons{};
  std::size_t ready{}; // the modules that wait for the player on shuttles
  std::optional<std::size_t> locked; // a module type whose technology the player has not reached
  // Of the modules that are switched on: what they give, less what they use.
  eos::model::Megacredits opCost{};
  std::size_t crew{};
  std::int32_t life{};
  std::int32_t galleyGym{};
  std::int32_t power{};
};
[[nodiscard]] BlueprintTotals
blueprintTotals(const Game &game, std::size_t player, const Blueprint &blueprint);

// How a blueprint goes on a station of the player now. Its middle goes on `cell`, or as near to it
// as the grid allows. Without a cell it goes where it was saved, or over the modules of it that the
// station already has. It is all or nothing: refused when a module does not fit, or when all of
// them together cost more than the cash. Only with Shuttles on, where a module is paid for when it
// is loaded and what arrived is lost unless it is placed, the modules that are ready are placed
// without the others, which can follow.
struct BlueprintPlan {
  enum class Part : std::uint8_t {
    kThere, // stands there already
    kPlaced, // is placed now
    kWaiting, // has not come by shuttle yet, or what it is docked to has not
  };
  struct Module {
    BlueprintModule at; // where it goes
    Part part{Part::kPlaced};
  };

  CommandCheck check;
  std::optional<std::size_t> locked; // it is refused for the technology of this module type
  bool elsewhere{}; // it is refused for the place alone: another one may do
  std::vector<Module> modules; // as in the blueprint
  eos::model::Megacredits toPay{}; // for those that are bought now
  std::size_t there{}, placed{}, waiting{};
  std::size_t off{}; // that cannot be switched on, for want of what they live on
  // The commands, those of `places` first. Empty when it is refused.
  std::vector<PlaceModule> places;
  std::vector<ChangeUse> switches;
};
[[nodiscard]] BlueprintPlan planBlueprint(
    const Game &game,
    std::size_t player,
    std::size_t station,
    const Blueprint &blueprint,
    std::optional<std::size_t> cell = std::nullopt);

} // namespace eos::game::queries
