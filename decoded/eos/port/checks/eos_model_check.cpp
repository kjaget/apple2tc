#include "../game/Game.hpp"
#include "../game/settlement/Settlement.hpp"
#include "../state/State.hpp"

#include <array>
#include <cstdint>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <string>
#include <type_traits>

using eos::model::MegacreditDelta;
using eos::model::Megacredits;
using eos::model::MoneyError;
using eos::model::RngState;
using eos::state::GameState;
using eos::state::StateError;

static_assert(sizeof(std::uint8_t) == 1);
static_assert(sizeof(std::uint16_t) == 2);
static_assert(sizeof(std::uint32_t) == 4);
static_assert(sizeof(std::int32_t) == 4);
static_assert(sizeof(std::int64_t) == 8);
static_assert(sizeof(eos::model::PlanetId) == sizeof(std::uint8_t));
static_assert(std::is_same_v<decltype(std::declval<Megacredits>().ticks()),
                             std::uint32_t>);
static_assert(std::is_same_v<decltype(std::declval<MegacreditDelta>().ticks()),
                             std::int64_t>);
static_assert(Megacredits{}.ticks() == 0);

namespace {

int failures = 0;

void expect(bool condition, const char *name) {
  if (!condition) {
    std::cerr << "FAIL: " << name << '\n';
    ++failures;
  }
}

std::string rng_hex(const RngState &state) {
  static constexpr char digits[] = "0123456789ABCDEF";
  std::string value;
  for (const auto byte : state) {
    value.push_back(digits[byte >> 4U]);
    value.push_back(digits[byte & 0x0FU]);
  }
  return value;
}

void money_checks() {
  const auto amount = Megacredits::from_ticks_unchecked(2000);
  expect(amount.ticks() == 2000 && amount.format() == "200.0",
         "tenth-mcr formatting round trip");
  const auto product = amount.multiply_rate(3, 4);
  expect(product && product.value.ticks() == 1500,
         "checked rate multiplication");
  const auto quotient = amount.divide_rate(4, 3);
  expect(quotient && quotient.value.ticks() == 1500,
         "checked rate division");
  const auto max = Megacredits::from_ticks_unchecked(
      std::numeric_limits<std::uint32_t>::max());
  expect(max.checked_add(Megacredits::from_ticks_unchecked(1)).error ==
             MoneyError::kOverflow,
         "money overflow rejected");
  expect(amount.checked_subtract(
             Megacredits::from_ticks_unchecked(2001)).error ==
             MoneyError::kUnderflow,
         "money underflow rejected");
  expect(amount.multiply_rate(1, 0).error == MoneyError::kDivisionByZero,
         "rate zero division rejected");

  const auto positive = MegacreditDelta::from_ticks(4'294'967'295LL)
                            .positive_amount();
  const auto negative = MegacreditDelta::from_ticks(-4'294'967'295LL);
  expect(positive && positive.value.ticks() == 4'294'967'295U,
         "largest positive delta represented");
  expect(negative.ticks() == -4'294'967'295LL &&
             negative.positive_amount().error ==
                 MoneyError::kNotRepresentable,
         "negative delta represented and rejected as amount");
  expect((Megacredits::from_ticks_unchecked(1) -
          Megacredits::from_ticks_unchecked(2)).ticks() == -1,
         "money subtraction produces signed delta");
  expect(MegacreditDelta::from_ticks(std::numeric_limits<std::int64_t>::max())
             .checked_add(MegacreditDelta::from_ticks(1)).error ==
             MoneyError::kOverflow,
         "delta overflow rejected");
}

void rng_checks() {
  struct Vector {
    std::uint32_t ceiling;
    std::uint32_t result;
    const char *state;
  };
  static constexpr Vector vectors[] = {
      {16, 8, "B53209D21A"},
      {100, 29, "9D6D40BF1B"},
      {10000, 4338, "A89AC1621C"},
      {0, 0, "ECF420D91D"},
      {0xffffffffU, 429496, "CEC867AC1E"},
  };
  RngState state = eos::model::kInitialRngState;
  eos::model::Random random;
  expect(random.state() == state, "random does not advance at construction");
  for (const auto &vector : vectors) {
    const auto result = eos::model::Rng::step(state, vector.ceiling);
    const auto random_result = random.draw(vector.ceiling);
    expect(result == random_result && result == vector.result &&
               rng_hex(state) == vector.state &&
               random.state() == state,
           "2F RNG vector");
  }
}

struct ModelRandomSource final : eos::model::RandomSource {
  std::uint32_t next(std::uint32_t ceiling, const char *) override {
    return random.draw(ceiling);
  }
  eos::model::Random random;
};

void seed_zero_check() {
  // Seed 0 means no idle key polls, so the initial settlement starts from
  // state 19 82 37 64 19 (rng.md 2). Only New Game's growth factor draws (setup.md R1
  // step 6: rand(90), then op 55 for technologies 15..0) and the settlement's own draws
  // follow: replay them from the initial state and compare.
  eos::game::Game game;
  eos::game::NewGame request;
  request.players[0] = {"one", eos::game::PlayerKind::kHuman};
  request.players[1] = {"two", eos::game::PlayerKind::kComputer};
  request.players[2] = {"three", eos::game::PlayerKind::kHuman};
  request.players[3] = {"four", eos::game::PlayerKind::kComputer};
  request.rng_seed = 0;
  expect(game.startNewGame(request), "new game with seed 0 starts");
  ModelRandomSource replay;
  expect(replay.random.state() == eos::model::kInitialRngState,
         "initial RNG state is 19 82 37 64 19");
  namespace settlement_ns = eos::game::settlement;
  settlement_ns::SettlementState settlement;
  settlement.growth_random = static_cast<std::uint8_t>(replay.next(90, "setup"));
  const auto &technologies = game.state().technologies;
  for (std::size_t t = technologies.size(); t-- > 0;) {
    (void)settlement_ns::drawGrowthFactor(technologies[t].byte_2e_opaque,
                                          settlement.growth_base, settlement.growth_random,
                                          replay);
  }
  for (std::size_t t = 0; t < technologies.size(); ++t)
    settlement.technologies[t].spread = technologies[t].byte_2e_opaque;
  // Step 15's topic news reads the shuttle types' flags (+$0F) as on the disk.
  const auto disk = eos::state::game_state_from_record(game.state().play.mission);
  for (std::size_t r = 0; r < settlement.shuttle_flags.size(); ++r)
    settlement.shuttle_flags[r] =
        static_cast<std::uint8_t>(disk.vehicle_definitions[r].value_opaque & 0xFFU);
  settlement_ns::SettlementService{}.settleQuarter(settlement, replay);
  // Op 30 after the settlement (turn.md 4.1 step 2): rand(32); quarter 1 is odd, so no
  // rand(5).
  (void)replay.next(32, "end-quarter");
  expect(game.state().random.state() == replay.random.state(),
         "seed 0 starts the initial settlement from state 19 82 37 64 19");
}

void persistence_checks() {
  GameState original = eos::state::game_state_from_record(0);
  eos::model::Station filled;
  filled.id = eos::model::StationId(3);
  filled.planet = eos::model::PlanetId::kEarth;
  filled.name = "E 103";
  filled.pad_header_06 = {0xAA, 0x55};
  filled.modules = {{eos::model::ModuleDefinitionId(4), {0x01, 0xFE}}};
  original.stations.push_back(filled);
  original.accounts.push_back({eos::model::AccountId(7),
                               eos::model::PlayerId(1),
                               Megacredits::from_ticks_unchecked(123),
                               Megacredits::from_ticks_unchecked(456),
                               Megacredits::from_ticks_unchecked(789),
                               {0x80}});
  (void)original.random.draw(100);
  const auto save = eos::state::save(original);
  expect(static_cast<bool>(save), "canonical checkpoint saves");
  const auto second_save = eos::state::save(original);
  expect(save.blob == second_save.blob, "save is canonical and deterministic");
  GameState restored;
  const auto load = eos::state::load(restored, save.blob);
  expect(static_cast<bool>(load), "canonical checkpoint loads");
  const auto round_trip = eos::state::save(restored);
  expect(round_trip.blob == save.blob, "save/load preserves canonical blob");

  const auto unchanged = eos::state::save(restored);
  auto incompatible = save.blob;
  incompatible[4] = 0xFF;
  const auto rejected = eos::state::load(restored, incompatible);
  expect(rejected.error == StateError::kIncompatibleMajorVersion &&
             eos::state::save(restored).blob == unchanged.blob,
         "bad major version leaves state unchanged");

  GameState poison = original;
  poison.module_definitions[0].prerequisite_technology = 16;
  expect(!eos::state::save(poison), "poisoned prerequisite rejected");
  poison = original;
  poison.stations.clear();
  eos::model::Station too_many;
  too_many.modules.resize(41);
  poison.stations.push_back(too_many);
  expect(eos::state::validate(poison) == StateError::kInvalidModuleCount &&
             !eos::state::save(poison),
         "poisoned module count rejected");
  poison = original;
  poison.accounts[0].owner = eos::model::PlayerId(4);
  expect(eos::state::validate(poison) ==
                 StateError::kInvalidPlayerReference &&
             !eos::state::save(poison),
         "poisoned account field rejected");
}

// checks/vectors/save-before-t18.bin is a version-1 save (it carried the definition
// tables). Version 2 saves only canonical state, so version 1 must be rejected and
// the target state left unchanged (review T19).
void legacy_blob_check() {
  std::string path = __FILE__;
  path = path.substr(0, path.find_last_of('/') + 1) + "vectors/save-before-t18.bin";
  std::ifstream in(path, std::ios::binary);
  eos::state::Blob blob((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  expect(!blob.empty() && blob[4] == 1 && blob[5] == 0, "legacy save blob is version 1");
  GameState state = eos::state::game_state_from_record(3);
  state.quarter = 9;
  const auto before = eos::state::save(state);
  const auto load = eos::state::load(state, blob);
  expect(load.error == StateError::kIncompatibleMajorVersion, "version-1 blob rejected");
  expect(
      eos::state::save(state).blob == before.blob && state.quarter == 9,
      "version-1 blob leaves state unchanged");
}

// A version-2 blob holds mutable state only; definitions come from play.mission.
void version2_blob_check() {
  GameState state = eos::state::game_state_from_record(2);
  state.play.mission = 2;
  state.play.seed = 0x1122334455667788ULL;
  state.quarter = 5;
  state.players[1].cash = Megacredits::from_ticks_unchecked(0x01020304U);
  state.players[1].set_savings(Megacredits::from_ticks_unchecked(0x030A1118U));
  state.players[1].set_tech_points(0x3B42);
  state.players[1].flags_opaque[3] = 2;
  state.players[1].charges_1[4] = Megacredits::from_ticks_unchecked(77);
  state.technologies[0].level_letter_opaque[1] = 'C';
  state.technologies[0].pad_34[1] = 7;
  state.mission.set_goal_a(0xA0A1); // a definition: not saved
  const auto saved = eos::state::save(state);
  // Save major 4 (T19a): the ad bytes and station permits are now written. Major 5: the
  // station grids use the original footprint turn and connection sides.
  expect(
      static_cast<bool>(saved) && saved.blob[4] == 5 && saved.blob[5] == 0,
      "saved blob is version 5");
  GameState loaded;
  expect(static_cast<bool>(eos::state::load(loaded, saved.blob)), "version-5 blob loads");
  {
    auto older = saved.blob;
    older[4] = 4;
    GameState rejected;
    expect(eos::state::load(rejected, older).error == StateError::kIncompatibleMajorVersion,
           "version-4 blob rejected");
  }
  expect(
      loaded.players[1].cash.ticks() == 0x01020304U &&
          loaded.players[1].savings().ticks() == 0x030A1118U &&
          loaded.players[1].tech_points() == 0x3B42 && loaded.players[1].flags_opaque[3] == 2 &&
          loaded.players[1].charges_1[4].ticks() == 77 && loaded.quarter == 5 &&
          loaded.play.seed == 0x1122334455667788ULL,
      "version-2 blob keeps mutable state");
  expect(
      loaded.technologies[0].level_letter_opaque[1] == 'C' && loaded.technologies[0].pad_34[1] == 7,
      "version-2 blob keeps technology levels");
  const auto fresh = eos::state::game_state_from_record(2);
  expect(
      loaded.mission.goal_a() == fresh.mission.goal_a() &&
          loaded.module_definitions[5].purchase_price == fresh.module_definitions[5].purchase_price,
      "version-2 blob resolves definitions from the mission");
  expect(eos::state::save(loaded).blob == saved.blob, "definitions are not part of the stream");
  auto bad_mission = saved.blob;
  bad_mission[8 + 5 + 4] = 8; // play.mission: second field, after version (4-byte length + byte)
  GameState untouched = loaded;
  expect(
      eos::state::load(untouched, bad_mission).error == StateError::kInvalidEncoding &&
          eos::state::save(untouched).blob == eos::state::save(loaded).blob,
      "unknown mission rejected without change");
}

// The accessor assertions of the former version-1 vector check (review T18), as a
// version-2 round trip: the same patterned values go into the saved fields, are
// saved, loaded into a fresh state and read back through the accessors.
void accessor_round_trip_check() {
  GameState original = eos::state::game_state_from_record(0);
  auto &p1 = original.players[1];
  p1.cash = Megacredits::from_ticks_unchecked(0x01020304U);
  p1.last_quarter_cash = Megacredits::from_ticks_unchecked(0x05060708U);
  p1.set_savings(Megacredits::from_ticks_unchecked(0x030A1118U));
  p1.set_loans(Megacredits::from_ticks_unchecked(0x1F262D34U));
  p1.set_tech_points(0x3B42);
  p1.set_mission_points(0x4950);
  p1.set_type(eos::model::PlayerType::kComputer);
  p1.set_module_count(1, 0x737A);
  p1.set_ready_stock(0, 0xC5CC);
  p1.set_research_count(0, 0x777E);
  eos::model::Station station;
  station.id = eos::model::StationId(0);
  station.planet = eos::model::PlanetId::kEarth;
  station.owner = 1;
  station.module_cells[0] = static_cast<std::uint8_t>(0x20 * 13 + 1);
  station.state_cells[0] = static_cast<std::uint8_t>(0xB0 * 13 + 1);
  original.stations.push_back(station);
  eos::model::VehicleState vehicle;
  vehicle.definition = eos::model::VehicleDefinitionId(1);
  vehicle.owner = eos::model::PlayerId(4);
  vehicle.opaque.resize(eos::model::VehicleState::kOpaqueSize);
  vehicle.opaque[eos::model::VehicleState::kTypeOffset] = 1;
  vehicle.opaque[eos::model::VehicleState::kFlightOffset] = 0x31;
  vehicle.opaque[eos::model::VehicleState::kLaunchQuarterOffset] = 0x32;
  vehicle.opaque[eos::model::VehicleState::kCargoOffset] = 0x34;
  vehicle.opaque[eos::model::VehicleState::kCargoOwnerOffset] = 0x3C;
  original.vehicles.push_back(vehicle);
  eos::model::Probe probe;
  probe.id = eos::model::ProbeId(0);
  probe.owner = eos::model::PlayerId(1);
  probe.opaque = {5, 6, 7};
  original.probes.push_back(probe);
  const auto saved = eos::state::save(original);
  expect(static_cast<bool>(saved), "accessor state saves");
  GameState state;
  const auto load = eos::state::load(state, saved.blob);
  expect(static_cast<bool>(load), "accessor blob loads");
  const auto &player = state.players[1];
  expect(
      player.cash.ticks() == 0x01020304U && player.last_quarter_cash.ticks() == 0x05060708U,
      "v2 blob cash and last-quarter cash");
  expect(
      player.savings().ticks() == 0x030A1118U && player.loans().ticks() == 0x1F262D34U,
      "v2 blob savings and loans");
  expect(
      player.tech_points() == 0x3B42 && player.mission_points() == 0x4950,
      "v2 blob tech and mission points");
  expect(player.type() == eos::model::PlayerType::kComputer, "v2 blob player type");
  expect(
      player.module_count(1) == 0x737A && player.ready_stock(0) == 0xC5CC &&
          player.research_count(0) == 0x777E,
      "v2 blob module tables");
  // Mission goals are definitions: resolved from play.mission, not saved.
  const auto fresh = eos::state::game_state_from_record(0);
  expect(
      state.mission.goal_a() == fresh.mission.goal_a() &&
          state.mission.goal_b() == fresh.mission.goal_b(),
      "v2 blob mission goals resolved from the mission");
  const auto &st = state.stations.at(0);
  expect(
      st.owner == 1 && eos::model::raw(st.planet) == 2 && st.planet == eos::model::PlanetId::kEarth,
      "v2 blob station owner and planet");
  expect(
      st.module_cells[0] == ((0x20 * 13 + 1) & 0xff) &&
          st.state_cells[0] == ((0xB0 * 13 + 1) & 0xff),
      "v2 blob station cells");
  const auto &v = state.vehicles.at(0);
  expect(
      v.type() == 1 && v.flight() == 0x31 && v.launch_quarter() == 0x32 && v.cargo(0) == 0x34 &&
          v.cargo_owner(0) == 0x3C,
      "v2 blob vehicle record");
  const auto &pr = state.probes.at(0);
  expect(
      pr.quarters_to_arrival() == 5 && pr.world() == 6 && pr.body() == 7, "v2 blob probe record");
  expect(eos::state::save(state).blob == saved.blob, "v2 blob saves to the same bytes");
}

}  // namespace

int main() {
  rng_checks();
  seed_zero_check();
  money_checks();
  persistence_checks();
  legacy_blob_check();
  version2_blob_check();
  accessor_round_trip_check();
  if (failures != 0) {
    std::cerr << failures << " checks failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "eos-model-check: all checks passed\n";
  return EXIT_SUCCESS;
}
