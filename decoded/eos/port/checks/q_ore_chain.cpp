// The ore chain query against the settlement step it describes (P15 T2): 200 random fleets
// of the five classes on two planets, complete and not. The colony it names is the one the step
// fills.
#include <array>
#include <cstddef>
#include <cstdint>
#include <random>

#include "../game/Controller.hpp"
#include "../game/queries/Advanced.hpp"
#include "../game/settlement/Settlement.hpp"
#include "Require.hpp"

namespace {

namespace q = eos::game::queries;
namespace settlement = eos::game::settlement;

constexpr std::array<std::uint8_t, 5> kClasses{0x14, 0x0B, 0x0C, 0x0D, 0x0E};
constexpr std::array<std::size_t, 2> kPlanets{2, 3};

// colonySupply draws nothing.
struct NoDraw final : eos::model::RandomSource {
  std::uint32_t next(std::uint32_t, const char *) override {
    EOS_REQUIRE(false);
    return 0;
  }
};

eos::state::GameState stateOf(const eos::game::Controller &controller) {
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  return state;
}

// The player's first incomplete colony at the planet; the fleets are built in slot order.
const eos::model::Station *colonyAt(const eos::state::GameState &state, std::size_t planet) {
  for (const auto &station : state.stations) {
    if (station.owner == 0 && eos::model::raw(station.planet) == planet &&
        station.station_class == 0x0E && !station.complete)
      return &station;
  }
  return nullptr;
}

void runSupply(eos::state::GameState &state) {
  settlement::SettlementService service;
  settlement::SettlementScratch scratch;
  NoDraw rng;
  const auto error =
      service.runStep(settlement::SettlementStep::kColonySupply, state, scratch, rng);
  EOS_REQUIRE(error == eos::model::MoneyError::kNone);
}

} // namespace

int main() {
  eos::game::Controller controller;
  eos::game::SetupGame setup;
  setup.mission = 0;
  setup.players[0] = {"Ann", eos::game::PlayerKind::kHuman, {}};
  setup.players[1] = {"Bob", eos::game::PlayerKind::kComputer, {}};
  setup.players[2] = {"", eos::game::PlayerKind::kEmpty, {}};
  setup.players[3] = {"", eos::game::PlayerKind::kEmpty, {}};
  EOS_REQUIRE(controller.process(setup).allowed);

  std::mt19937 random(15);
  unsigned fed = 0, lost = 0, stalled = 0, held = 0;
  for (unsigned fleet = 0; fleet < 200; ++fleet) {
    auto state = stateOf(controller);
    const auto model = state.stations.front();
    state.stations.clear();
    const std::size_t count = 1 + random() % 32;
    for (std::size_t slot = 0; slot < count; ++slot) {
      auto station = model;
      station.id = eos::model::StationId(static_cast<std::uint16_t>(slot));
      station.owner = 0;
      station.planet = static_cast<eos::model::PlanetId>(kPlanets[random() % kPlanets.size()]);
      station.station_class = kClasses[random() % kClasses.size()];
      station.complete = random() % 4 != 0;
      if (station.station_class == 0x0E) {
        station.complete = random() % 3 == 0;
        station.ore_units = static_cast<std::uint8_t>(random() % 40);
        station.delivery_counters = {}; // short of modules: it does not complete
      }
      state.stations.push_back(station);
    }
    const auto saved = eos::state::save(state);
    EOS_REQUIRE(static_cast<bool>(saved));
    EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));

    for (const auto planet : kPlanets) {
      const auto chain = q::oreChain(controller.game(), 0, planet);
      const auto *before = colonyAt(state, planet);
      EOS_REQUIRE(chain.colony.has_value() == (before != nullptr));
      held += chain.bottleneck.empty() ? 0 : 1;
      if (before == nullptr) {
        ++lost;
        continue;
      }
      EOS_REQUIRE(chain.colony->station == before->id);
      EOS_REQUIRE(chain.colony->ore == before->ore_units);
      auto after = state;
      runSupply(after);
      // Of the planet's unfinished colonies only the named one is filled.
      for (std::size_t i = 0; i < state.stations.size(); ++i) {
        const auto &station = state.stations[i];
        if (station.station_class != 0x0E || station.complete ||
            eos::model::raw(station.planet) != planet)
          continue;
        const auto added = station.id == chain.colony->station ? chain.perQuarter : 0;
        EOS_REQUIRE(after.stations[i].ore_units == station.ore_units + added);
      }
      EOS_REQUIRE(chain.colony->quartersLeft.has_value() == (chain.perQuarter != 0));
      if (!chain.colony->quartersLeft) {
        ++stalled;
        continue;
      }
      ++fed;
      auto later = state;
      unsigned quarters = 0;
      while (colonyAt(later, planet)->ore_units < chain.colony->needed) {
        runSupply(later);
        ++quarters;
      }
      EOS_REQUIRE(quarters == *chain.colony->quartersLeft);
    }
  }
  // Every kind of case came up.
  EOS_REQUIRE(fed > 0 && lost > 0 && stalled > 0 && held > 0);
  return 0;
}
