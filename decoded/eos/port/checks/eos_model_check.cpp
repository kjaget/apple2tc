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
  // state 19 82 37 64 19 (rng.md 2). Only the settlement's own draws follow:
  // replay them from the initial state and compare.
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
  eos::game::settlement::SettlementState settlement;
  eos::game::settlement::SettlementService{}.settleQuarter(settlement, replay);
  expect(game.state().random.state() == replay.random.state(),
         "seed 0 starts the initial settlement from state 19 82 37 64 19");
}

void persistence_checks() {
  GameState original = eos::state::game_state_from_record(0);
  original.stations.push_back(
      {eos::model::StationId(3),
       eos::model::PlanetId::kEarth,
       {0xAA, 0x55},
       {{eos::model::ModuleDefinitionId(4), {0x01, 0xFE}}}});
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
  expect(
      static_cast<bool>(saved) && saved.blob[4] == 2 && saved.blob[5] == 0,
      "saved blob is version 2");
  GameState loaded;
  expect(static_cast<bool>(eos::state::load(loaded, saved.blob)), "version-2 blob loads");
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

}  // namespace

int main() {
  rng_checks();
  seed_zero_check();
  money_checks();
  persistence_checks();
  legacy_blob_check();
  version2_blob_check();
  if (failures != 0) {
    std::cerr << failures << " checks failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "eos-model-check: all checks passed\n";
  return EXIT_SUCCESS;
}
