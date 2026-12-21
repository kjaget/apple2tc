#include "Game.hpp"

#include <algorithm>
#include <utility>

#include "../data/generated/records.hpp"
#include "../model/PlayerType.hpp"
#include "GameConstants.hpp"
#include "settlement/Settlement.hpp"

namespace eos::game {

eos::model::Station makeStationRecord(
    std::size_t player,
    std::size_t slot,
    std::uint8_t planet,
    std::uint8_t body,
    std::uint8_t quarter) {
  eos::model::Station station;
  station.id = eos::model::StationId(
      static_cast<std::uint16_t>(player * constants::kStationSlotsPerPlayer + slot));
  station.planet = static_cast<eos::model::PlanetId>(planet);
  station.metadata.resize(constants::kStationMetadataSize);
  station.set_owner(static_cast<std::uint8_t>(player));
  station.set_planet_byte(planet);
  station.metadata[eos::model::Station::kLocationOffset] = body;
  station.metadata[constants::kStationStartQuarterOffset] = quarter;
  station.set_fuel(constants::kStationFuelMax);
  std::fill(
      station.metadata.begin() + eos::model::Station::kModuleCellBase,
      station.metadata.begin() + eos::model::Station::kStateCellBase,
      constants::kEmptyGridCell);
  return station;
}

namespace {

bool validName(const PlayerSetup &setup) {
  if (setup.name.empty() || setup.name.size() > constants::kPlayerNameLength ||
      static_cast<unsigned>(setup.kind) > 1 || static_cast<unsigned>(setup.color) > 3) {
    return false;
  }
  return std::all_of(setup.name.begin(), setup.name.end(), [](char c) {
    return c >= ' ' && c <= '~';
  });
}

// An empty slot keeps no name.
bool validSetup(const PlayerSetup &setup) {
  if (setup.kind == PlayerKind::kEmpty) {
    return setup.name.empty() && static_cast<unsigned>(setup.color) <= 3;
  }
  return validName(setup);
}

// startNewGame and restore see names already cleared for empty slots.
PlayerSetup normalized(PlayerSetup setup) {
  if (setup.kind == PlayerKind::kEmpty)
    setup.name.clear();
  return setup;
}

// The EOS state is never reseeded; the only variety is how many key-poll
// draws (ceiling 16, rng.md 3) happen before a rule draws.
void seedRandom(eos::state::GameState &state, std::uint64_t seed) {
  state.random.restore(eos::model::kInitialRngState);
  for (std::uint64_t i = 0; i < seed % 65536U; ++i) { // unexplained: GAM-24
    (void)state.random.draw(16); // unexplained: GAM-24
  }
}

// New Game step 6 (setup.md R1): $6F = rand(90), then op 55 for technologies 15..0 draws
// each growth factor (0 on the disk), before the first settlement.
void drawGrowthFactors(eos::state::GameState &state) {
  struct StateRandom final : eos::model::RandomSource {
    explicit StateRandom(eos::state::GameState &s) : state(s) {}
    std::uint32_t next(std::uint32_t ceiling, const char *) override {
      return state.random.draw(ceiling);
    }
    eos::state::GameState &state;
  } rng(state);
  state.play.growth_random = static_cast<std::uint8_t>(rng.next(90, "setup:growth-random"));
  for (std::size_t t = state.technologies.size(); t-- > 0;) {
    auto &technology = state.technologies[t];
    technology.set_growth_factor(settlement::drawGrowthFactor(
        technology.byte_2e_opaque, settlement::SettlementState::kGrowthBase,
        state.play.growth_random, rng));
  }
}

void initializeStations(eos::state::GameState &state) {
  state.stations.clear();
  for (std::size_t p = 0; p < state.players.size(); ++p) {
    state.stations.push_back(
        makeStationRecord(p, 0, eos::model::raw(eos::model::PlanetId::kEarth), 0, 0));
  }
}

bool initializeFlights(eos::state::GameState &state) {
  std::vector<std::uint8_t> types;
  for (const auto &definition : state.vehicle_definitions) {
    const auto capacity = definition.value_opaque >> 8U;
    if (capacity == 2 || capacity == 4) {
      types.push_back(definition.id.value());
    }
  }
  if (types.empty()) return false;
  state.vehicles.clear();
  // Quarter-one schedule: six flights next quarter, then one in each of
  // the following two quarters.
  for (std::size_t i = 0; i < 8; ++i) {
    const auto type = types[i % types.size()];
    eos::model::VehicleState vehicle;
    vehicle.definition = eos::model::VehicleDefinitionId(type);
    vehicle.owner = eos::model::PlayerId(4);
    vehicle.opaque.resize(eos::model::VehicleState::kOpaqueSize);
    vehicle.opaque[eos::model::VehicleState::kTypeOffset] = type;
    vehicle.opaque[eos::model::VehicleState::kFlightOffset] = static_cast<std::uint8_t>(i + 1);
    vehicle.opaque[eos::model::VehicleState::kLaunchQuarterOffset] = static_cast<std::uint8_t>(
        state.quarter +
        (i < 6        ? 1
             : i == 6 ? 2
                      : 3));
    std::fill(
        vehicle.opaque.begin() + eos::model::VehicleState::kCargoOffset,
        vehicle.opaque.end(),
        0x64);
    state.vehicles.push_back(std::move(vehicle));
  }
  return true;
}

}  // namespace

bool Game::chooseTitle(const ChooseTitle &command) {
  if (phase_ != Phase::kTitle || command.choice != TitleChoice::kNewGame) {
    return false;
  }
  phase_ = Phase::kMissionChoice;
  return true;
}

bool Game::chooseMission(const ChooseMission &command) {
  if (phase_ != Phase::kMissionChoice ||
      command.mission >= eos::data::kGameStates.size()) {
    return false;
  }
  mission_ = command.mission;
  configured_.fill(false);
  phase_ = Phase::kPlayerSetup;
  return true;
}

bool Game::chooseColor(const ChooseColor &command) {
  if (phase_ != Phase::kPlayerSetup || command.player >= players_.size() ||
      static_cast<unsigned>(command.color) > 3) {
    return false;
  }
  players_[command.player].color = command.color;
  return true;
}

bool Game::configurePlayer(const ConfigurePlayer &command) {
  if (phase_ != Phase::kPlayerSetup || command.player >= players_.size() ||
      !validSetup(normalized(command.setup))) {
    return false;
  }
  Game candidate = *this;
  candidate.players_[command.player] = normalized(command.setup);
  candidate.configured_[command.player] = true;
  if (!candidate.completeSetup()) return false;
  *this = std::move(candidate);
  return true;
}

RuleFlags missionRuleDefaults(std::size_t mission) {
  if (mission >= eos::data::kGameStates.size())
    return {};
  const auto low = static_cast<std::uint8_t>(eos::data::kGameStates[mission].mission.flags_1a);
  return {(low & 0x10U) != 0, (low & 0x02U) != 0, (low & 0x01U) != 0};
}

bool Game::startNewGame(const NewGame &request) {
  return startWithFlags(request, {true, true, true});
}

bool Game::setupGame(const SetupGame &command) {
  if ((phase_ != Phase::kTitle && phase_ != Phase::kMissionChoice &&
       phase_ != Phase::kPlayerSetup) ||
      command.mission >= 7) {
    return false;
  }
  NewGame request;
  request.mission = command.mission;
  request.rng_seed = rng_seed_;
  bool human = false;
  for (std::size_t p = 0; p < request.players.size(); ++p) {
    request.players[p] = command.players[p];
    human = human || command.players[p].kind == PlayerKind::kHuman;
  }
  if (!human)
    return false;
  return startWithFlags(request, {command.shuttles, command.sponsors, command.ads});
}

bool Game::startWithFlags(const NewGame &request_in, const RuleFlags &flags) {
  NewGame request = request_in;
  for (auto &setup : request.players)
    setup = normalized(std::move(setup));
  if (request.mission >= eos::data::kGameStates.size() ||
      !std::all_of(request.players.begin(), request.players.end(), validSetup)) {
    return false;
  }
  Game candidate = *this;
  candidate.state_ = eos::state::game_state_from_record(request.mission);
  candidate.mission_ = request.mission;
  candidate.rng_seed_ = request.rng_seed;
  candidate.players_ = request.players;
  candidate.configured_.fill(true);
  auto &state = candidate.state_;
  state.play.version = 1;
  state.play.mission = static_cast<std::uint8_t>(request.mission);
  state.play.seed = request.rng_seed;
  state.play.shuttles = flags.shuttles;
  state.play.sponsors = flags.sponsors;
  state.play.ads = flags.ads;
  state.quarter = 0;
  state.accounts.clear();
  state.progress = {};
  for (std::size_t p = 0; p < request.players.size(); ++p) {
    const auto &setup = request.players[p];
    auto &player = state.players[p];
    player.name.bytes.fill(0);
    std::copy(setup.name.begin(), setup.name.end(), player.name.bytes.begin());
    player.set_type(
        setup.kind == PlayerKind::kHuman          ? eos::model::PlayerType::kHuman
            : setup.kind == PlayerKind::kComputer ? eos::model::PlayerType::kComputer
                                                  : eos::model::PlayerType::kEmpty);
    state.play.kinds[p] = static_cast<std::uint8_t>(setup.kind);
    state.play.colors[p] = static_cast<std::uint8_t>(setup.color);
  }
  initializeStations(state);
  seedRandom(state, request.rng_seed);
  drawGrowthFactors(state);
  const bool settled = candidate.runInitialSettlement();
  if (!settled || !initializeFlights(state) ||
      eos::state::validate(state) != eos::state::StateError::kNone) {
    return false;
  }
  candidate.phase_ = Phase::kPlayerTurn;
  *this = std::move(candidate);
  return true;
}

bool Game::completeSetup() {
  for (const bool configured : configured_) {
    if (!configured) {
      return true;
    }
  }
  return startNewGame({mission_, rng_seed_, players_});
}

eos::state::SaveResult Game::checkpoint() const {
  return eos::state::save(state_);
}

eos::state::LoadResult Game::restore(const eos::state::Blob &checkpoint) {
  eos::state::GameState restored{};
  const auto result = eos::state::load(restored, checkpoint);
  if (!result) {
    return result;
  }
  if (restored.play.version != 1 || !restored.accounts.empty()) {
    return {eos::state::StateError::kInvalidEncoding};
  }
  std::array<PlayerSetup, 4> setups;
  for (std::size_t p = 0; p < setups.size(); ++p) {
    const auto &bytes = restored.players[p].name.bytes;
    const auto end = std::find(bytes.begin(), bytes.end(), 0);
    if (std::find_if(end, bytes.end(), [](std::uint8_t b) { return b != 0; }) !=
        bytes.end()) {
      return {eos::state::StateError::kInvalidEncoding};
    }
    setups[p].name.assign(bytes.begin(), end);
    if (restored.play.kinds[p] > 2)
      return {eos::state::StateError::kInvalidEncoding};
    setups[p].kind = static_cast<PlayerKind>(restored.play.kinds[p]);
    setups[p].color = static_cast<PlayerColor>(restored.play.colors[p]);
    if (!validSetup(setups[p])) {
      return {eos::state::StateError::kInvalidEncoding};
    }
    const auto type = eos::model::raw(restored.players[p].type());
    using eos::model::PlayerType;
    if ((setups[p].kind == PlayerKind::kHuman && type != eos::model::raw(PlayerType::kHuman) &&
         type != eos::model::raw(PlayerType::kHumanBeforeSettlement)) ||
        (setups[p].kind == PlayerKind::kComputer &&
         type != eos::model::raw(PlayerType::kComputer)) ||
        (setups[p].kind == PlayerKind::kEmpty && type != eos::model::raw(PlayerType::kEmpty))) {
      return {eos::state::StateError::kInvalidEncoding};
    }
  }
  state_ = std::move(restored);
  mission_ = state_.play.mission;
  rng_seed_ = state_.play.seed;
  players_ = std::move(setups);
  configured_.fill(true);
  phase_ = state_.play.ended ? Phase::kMissionEnd : Phase::kPlayerTurn;
  return result;
}

}  // namespace eos::game
