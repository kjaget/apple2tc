// Shuttle flights, as the original makes them on a player's first look in a quarter.
// Evidence: kb/notes/activities.md R7 and R9 (ops 65 $E4C7 and 67 $E895);
// captured in checks/vectors/shuttle-schedule.tsv.
#include "ShuttleSchedule.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "../GameConstants.hpp"
#include "Activities.hpp"

namespace eos::game::activities {
namespace {

using eos::model::VehicleState;

constexpr std::uint8_t kEosMission = 4; // owner of a flight with free slots
constexpr std::uint8_t kFirstOutsideUser = 5; // 5-8: NASA, ESA, DoD, Sat
constexpr std::uint32_t kOutsideUsers = 4;
constexpr std::uint32_t kOutsidePercent = 20; // from quarter 2 on
constexpr std::uint8_t kOutsideCargoBase = 0x24; // cargo byte of an outside user: owner + $24
constexpr std::size_t kOwnedSlots = 4; // the slots op 67 fills
constexpr std::uint8_t kCounterWrap = 0xFB; // the counter wraps to 0 here
constexpr std::uint32_t kTypes = 32;
constexpr std::uint32_t kFirstQuarterTypes = 24; // no SD/HLV by chance in quarter 1
constexpr std::size_t kFirstQuarterFlights = 6;
constexpr std::uint8_t kFirstQuarterHeavy = 24; // SD/HLV A, the sixth flight of quarter 1

// The type of the `index`-th new flight of a pass: drawn until one has a nonzero counter.
// None when no type can be drawn; the original would loop for ever there.
std::optional<std::uint8_t> flightType(eos::state::GameState &state, std::size_t index) {
  const auto &types = state.vehicle_definitions;
  const bool first = state.quarter == 1;
  if (first && index == kFirstQuarterFlights - 1 && types[kFirstQuarterHeavy].flight_counter != 0)
    return kFirstQuarterHeavy;
  const std::uint32_t bound = first ? kFirstQuarterTypes : kTypes;
  if (std::none_of(types.begin(), types.begin() + bound, [](const auto &type) {
        return type.flight_counter != 0;
      }))
    return std::nullopt;
  for (;;) {
    const auto type = state.random.draw(bound);
    if (types[type].flight_counter != 0)
      return static_cast<std::uint8_t>(type);
  }
}

// One op 67: up to `count` flights launching in quarter `launch`, behind the flights that
// launch no later, as long as the list has room.
void addFlights(eos::state::GameState &state, std::uint8_t launch, std::size_t count) {
  auto &flights = state.vehicles;
  std::size_t at = 0;
  while (at < flights.size() && flights[at].launch_quarter <= launch)
    ++at;
  if (flights.size() >= kMissionCapacity)
    return;
  count = std::min(count, kMissionCapacity - flights.size());
  for (std::size_t i = 0; i < count; ++i) {
    const auto type = flightType(state, i);
    if (!type)
      return;
    auto &counter = state.vehicle_definitions[*type].flight_counter;
    VehicleState flight;
    flight.definition = eos::model::VehicleDefinitionId(*type);
    flight.type = *type;
    flight.flight_number = counter;
    flight.launch_quarter = launch;
    flight.cargo.fill(constants::kFreeRecord);
    flight.cargo_owner.fill(constants::kFreeRecord);
    std::uint8_t owner = kEosMission;
    if (state.quarter != 1 && state.random.draw(100) < kOutsidePercent) {
      owner = static_cast<std::uint8_t>(kFirstOutsideUser + state.random.draw(kOutsideUsers));
      std::fill_n(
          flight.cargo.begin(), kOwnedSlots, static_cast<std::uint8_t>(owner + kOutsideCargoBase));
    }
    flight.cargo_owner[0] = owner;
    flight.owner = eos::model::PlayerId(owner);
    counter = static_cast<std::uint8_t>(counter + 1);
    if (counter >= kCounterWrap)
      counter = 0;
    flights.insert(flights.begin() + static_cast<std::ptrdiff_t>(at + i), std::move(flight));
  }
}

} // namespace

void scheduleShuttleFlights(eos::state::GameState &state) {
  const unsigned quarter = state.quarter;
  const auto in = [quarter](unsigned ahead) { return static_cast<std::uint8_t>(quarter + ahead); };
  addFlights(state, in(1), quarter == 1 ? kFirstQuarterFlights : (quarter >> 2U) + 3);
  addFlights(state, in(2), (quarter >> 2U) + 1);
  addFlights(state, in(3), (quarter >> 3U) + 1);
}

void lookAtShuttleSchedule(eos::state::GameState &state) {
  if (!state.play.rules.sameTime)
    scheduleShuttleFlights(state);
}

void startShuttleQuarter(eos::state::GameState &state) {
  if (state.play.shuttles && state.play.rules.sameTime)
    scheduleShuttleFlights(state);
}

} // namespace eos::game::activities
