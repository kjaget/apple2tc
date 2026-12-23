#include "Game.hpp"

#include <algorithm>
#include <utility>

#include "../data/generated/records.hpp"
#include "../model/PlayerType.hpp"
#include "../state/Difficulty.hpp"
#include "../state/Rebalanced.hpp"
#include "GameConstants.hpp"
#include "activities/ShuttleSchedule.hpp"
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
  station.owner = static_cast<std::uint8_t>(player);
  station.location = body;
  station.start_quarter = quarter;
  station.fuel = constants::kStationFuelMax;
  return station;
}

void rerollLocationEntries(eos::state::GameState &state) {
  constexpr std::uint16_t kRerollFlag = 0x0800; // $401A bit 3 ($EADB)
  constexpr unsigned kFirstType = 0x0F; // types $0F-$2C are re-rolled, in
  constexpr unsigned kLastType = 0x2C; // three groups of ten ($E040, $E060)
  constexpr unsigned kGroupSize = 10;
  if ((state.mission.flags & kRerollFlag) == 0)
    return;
  // Planets Pluto to Mercury, locations 13 to 0, station entries 1-3, then the probe.
  for (std::size_t p = state.planets.size(); p-- > 0;) {
    auto &sites = state.planets[p].sites;
    for (std::size_t l = sites.size(); l-- > 0;) {
      // No draw at a location may exceed an earlier one there ($E0AC, 9 at the start).
      std::uint32_t cap = kGroupSize - 1;
      const auto reroll = [&](std::uint8_t &type, std::uint8_t &points) {
        if (type < kFirstType || type > kLastType)
          return;
        const unsigned offset = type - kFirstType;
        const unsigned step = offset % kGroupSize;
        cap = std::min(state.random.draw(step + 1), cap);
        type = static_cast<std::uint8_t>(type - step + cap);
        points = static_cast<std::uint8_t>(points / 10U * (cap + 1));
      };
      for (auto &entry : sites[l].stations)
        reroll(entry.type, entry.points);
      reroll(sites[l].probe_type, sites[l].probe_points);
    }
  }
}

namespace {

bool validName(const PlayerSetup &setup) {
  if (setup.name.empty() || setup.name.size() > constants::kPlayerNameLength ||
      static_cast<unsigned>(setup.kind) > 1 || static_cast<unsigned>(setup.color) > 3 ||
      static_cast<unsigned>(setup.level) > static_cast<unsigned>(ComputerLevel::kExpert)) {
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

// setupGame and restore see names already cleared for empty slots.
PlayerSetup normalized(PlayerSetup setup) {
  if (setup.kind == PlayerKind::kEmpty)
    setup.name.clear();
  if (setup.kind != PlayerKind::kComputer)
    setup.level = ComputerLevel::kNovice;
  return setup;
}

// The EOS state is never reseeded; the only variety is how many key-poll
// draws (ceiling 16, rng.md 3) happen before a rule draws.
// The seed is that number.
void seedRandom(eos::state::GameState &state, std::uint16_t seed) {
  state.random.restore(eos::model::kInitialRngState);
  for (std::uint32_t i = 0; i < seed; ++i) {
    (void)state.random.draw(16);
  }
}

// New Game step 6 (setup.md R1): $6F = rand(90), then op 55 for technologies 15..0 draws
// each growth factor (0 on the disk), before the first settlement.
void drawGrowthFactors(eos::state::GameState &state) {
  auto &rng = state.random;
  state.play.growth_random = static_cast<std::uint8_t>(rng.next(90, "setup:growth-random"));
  std::array<std::uint8_t, constants::kTechnologyCount> spreads{};
  for (std::size_t t = 0; t < spreads.size(); ++t)
    spreads[t] = state.technologies[t].spread;
  const auto factors = settlement::drawNewGameFactors(
      spreads,
      state.play.own_technology_spread,
      settlement::kGrowthBase,
      state.play.growth_random,
      rng);
  for (std::size_t t = 0; t < factors.size(); ++t)
    state.technologies[t].growth_factor = factors[t];
}

void initializeStations(eos::state::GameState &state) {
  state.stations.clear();
  for (std::size_t p = 0; p < state.players.size(); ++p) {
    state.stations.push_back(
        makeStationRecord(p, 0, eos::model::raw(eos::model::PlanetId::kEarth), 0, 0));
  }
}

}  // namespace

RuleFlags missionRuleDefaults(std::size_t mission) {
  if (mission >= eos::data::kGameStates.size())
    return {};
  const auto low = static_cast<std::uint8_t>(eos::data::kGameStates[mission].mission.flags_1a);
  return {(low & 0x10U) != 0, (low & 0x02U) != 0, (low & 0x01U) != 0};
}

namespace {

// The slot as the state stores it; the name ends at the first 0 byte.
PlayerSetup storedSetup(const eos::state::GameState &state, std::size_t player) {
  const auto &bytes = state.players[player].name.bytes;
  return {
      std::string(bytes.begin(), std::find(bytes.begin(), bytes.end(), 0)),
      static_cast<PlayerKind>(state.play.kinds[player]),
      static_cast<PlayerColor>(state.play.colors[player]),
      static_cast<ComputerLevel>(state.play.levels[player])};
}

} // namespace

std::array<PlayerSetup, 4> Game::playerSetups() const {
  std::array<PlayerSetup, 4> setups;
  for (std::size_t p = 0; p < setups.size(); ++p)
    setups[p] = storedSetup(state_, p);
  return setups;
}

CommandCheck Game::setupGame(const SetupGame &command) {
  const CommandCheck cannot{false, kCannotStartText};
  if (phase_ != Phase::kTitle || command.mission >= 7 ||
      static_cast<unsigned>(command.difficulty) > static_cast<unsigned>(MissionDifficulty::kHard)) {
    return cannot;
  }
  auto players = command.players;
  bool human = false;
  for (auto &setup : players) {
    human = human || setup.kind == PlayerKind::kHuman;
    setup = normalized(std::move(setup));
  }
  if (!human || !std::all_of(players.begin(), players.end(), validSetup))
    return cannot;
  Game candidate = *this;
  candidate.state_ = eos::state::game_state_from_record(command.mission);
  auto &state = candidate.state_;
  state.play.version = 1;
  state.play.mission = static_cast<std::uint8_t>(command.mission);
  state.play.seed = command.seed;
  state.play.shuttles = command.shuttles;
  state.play.sponsors = command.sponsors;
  state.play.ads = command.ads;
  state.play.own_technology_spread = command.ownTechnologySpread;
  state.play.rebalanced = command.rebalanced;
  if (state.play.rebalanced)
    eos::state::applyRebalanced(state);
  state.play.difficulty = command.difficulty;
  eos::state::setTimeLimit(state);
  state.quarter = 0;
  for (std::size_t p = 0; p < players.size(); ++p) {
    const auto &setup = players[p];
    auto &player = state.players[p];
    player.name.bytes.fill(0);
    std::copy(setup.name.begin(), setup.name.end(), player.name.bytes.begin());
    player.type = setup.kind == PlayerKind::kHuman ? eos::model::PlayerType::kHuman
        : setup.kind == PlayerKind::kComputer      ? eos::model::PlayerType::kComputer
                                                   : eos::model::PlayerType::kEmpty;
    if (setup.kind == PlayerKind::kHuman)
      player.cash = eos::state::personStartMoney(command.mission, command.difficulty, player.cash);
    state.play.kinds[p] = static_cast<std::uint8_t>(setup.kind);
    state.play.colors[p] = static_cast<std::uint8_t>(setup.color);
    state.play.levels[p] = static_cast<std::uint8_t>(setup.level);
  }
  initializeStations(state);
  seedRandom(state, command.seed);
  rerollLocationEntries(state);
  drawGrowthFactors(state);
  const bool settled = candidate.runInitialSettlement();
  activities::startShuttleQuarter(state); // the first quarter's flights, if all move at once
  // After every other draw, so a game without an Expert is the same as before there were any.
  opponents::startExperts(state, state.random);
  if (!settled || eos::state::validate(state) != eos::state::StateError::kNone) {
    return cannot;
  }
  candidate.phase_ = Phase::kPlayerTurn;
  *this = std::move(candidate);
  return {};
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
  if (restored.play.version != 1) {
    return {eos::state::StateError::kInvalidEncoding};
  }
  for (std::size_t p = 0; p < restored.players.size(); ++p) {
    const auto &bytes = restored.players[p].name.bytes;
    const auto end = std::find(bytes.begin(), bytes.end(), 0);
    if (std::find_if(end, bytes.end(), [](std::uint8_t b) { return b != 0; }) !=
        bytes.end()) {
      return {eos::state::StateError::kInvalidEncoding};
    }
    if (restored.play.kinds[p] > 2)
      return {eos::state::StateError::kInvalidEncoding};
    const PlayerSetup setup = storedSetup(restored, p);
    if (!validSetup(setup) ||
        (setup.kind != PlayerKind::kComputer && setup.level != ComputerLevel::kNovice)) {
      return {eos::state::StateError::kInvalidEncoding};
    }
    const auto type = eos::model::raw(restored.players[p].type);
    using eos::model::PlayerType;
    if ((setup.kind == PlayerKind::kHuman && type != eos::model::raw(PlayerType::kHuman) &&
         type != eos::model::raw(PlayerType::kHumanOpenedShuttles)) ||
        (setup.kind == PlayerKind::kComputer && type != eos::model::raw(PlayerType::kComputer)) ||
        (setup.kind == PlayerKind::kEmpty && type != eos::model::raw(PlayerType::kEmpty))) {
      return {eos::state::StateError::kInvalidEncoding};
    }
  }
  state_ = std::move(restored);
  phase_ = state_.play.ended ? Phase::kMissionEnd : Phase::kPlayerTurn;
  return result;
}

}  // namespace eos::game
