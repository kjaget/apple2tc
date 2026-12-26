#include "DemoGame.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include "../../frontend/Intents.hpp"
#include "../../frontend/UiState.hpp"
#include "../../game/GameConstants.hpp"
#include "../../game/queries/Modules.hpp"
#include "../../game/queries/Shuttles.hpp"
#include "../../game/queries/Stations.hpp"
#include "../../state/State.hpp"
#include "../Require.hpp"

namespace eos::checks {

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;
using game::construction::Rotation;
using game::construction::UseState;
using model::Megacredits;
using state::GameState;

// A module of a station: its type, the cell of its anchor, its turns, and what it is switched to:
// c commerce, r research, o nothing, and . for a support module that is on, or one without a
// switch.
struct Part {
  std::uint8_t module, cell, turns;
  char use;
};

const std::vector<Part> kFreedom = {
    {2, 3, 2, '.'},   {7, 4, 0, '.'},   {6, 5, 0, '.'},   {4, 28, 3, '.'},   {12, 52, 3, 'r'},
    {9, 55, 3, 'c'},  {9, 63, 2, 'c'},  {0, 64, 0, '.'},  {8, 66, 0, '.'},   {19, 68, 0, 'c'},
    {7, 76, 0, '.'},  {3, 77, 0, '.'},  {8, 78, 1, '.'},  {2, 79, 0, '.'},   {11, 89, 2, 'o'},
    {1, 101, 2, '.'}, {8, 102, 1, '.'}, {5, 111, 2, '.'}, {20, 113, 2, 'r'}, {22, 115, 0, 'c'},
    {21, 126, 0, 'c'}};
const std::vector<Part> kLunaGate = {
    {15, 19, 3, 'c'},
    {2, 30, 2, '.'},
    {8, 31, 0, '.'},
    {11, 33, 0, 'r'},
    {25, 44, 1, 'c'},
    {2, 53, 3, '.'},
    {6, 55, 3, '.'},
    {5, 64, 2, '.'},
    {0, 65, 0, '.'},
    {8, 67, 1, '.'},
    {8, 68, 1, '.'},
    {2, 69, 0, '.'},
    {1, 77, 1, '.'},
    {17, 81, 0, 'r'},
    {9, 92, 1, 'c'},
    {10, 101, 2, 'c'},
    {24, 103, 3, 'c'},
    {14, 115, 2, 'r'}};
const std::vector<Part> kAresOne = {
    {24, 8, 1, 'r'},
    {2, 19, 3, '.'},
    {18, 29, 3, 'r'},
    {8, 31, 0, '.'},
    {14, 33, 1, 'r'},
    {4, 41, 1, '.'},
    {4, 44, 1, '.'},
    {13, 55, 3, 'c'},
    {2, 64, 2, '.'},
    {0, 65, 0, '.'},
    {8, 67, 1, '.'},
    {8, 68, 1, '.'},
    {16, 69, 0, 'c'},
    {1, 77, 1, '.'},
    {8, 78, 1, '.'},
    {6, 91, 1, '.'},
    {9, 92, 1, 'c'},
    {23, 102, 1, 'c'}};
// Seven modules of communications, so that it hears the probes.
const std::vector<Part> kListener = {
    {15, 49, 3, 'c'}, {15, 51, 3, 'c'}, {1, 52, 3, '.'},  {15, 55, 3, 'c'}, {15, 57, 3, 'c'},
    {15, 59, 3, 'c'}, {8, 60, 0, '.'},  {8, 62, 0, '.'},  {0, 64, 0, '.'},  {8, 66, 0, '.'},
    {8, 68, 0, '.'},  {8, 70, 0, '.'},  {15, 72, 1, 'c'}, {15, 74, 1, 'c'}, {5, 76, 1, '.'},
    {6, 78, 1, '.'},  {2, 79, 1, '.'},  {2, 80, 1, '.'},  {2, 81, 1, '.'},  {2, 82, 1, '.'},
    {2, 83, 1, '.'}};

UseState useOf(char use) {
  return use == 'c' ? UseState::kCommerce : use == 'o' ? UseState::kInactive : UseState::kResearch;
}

constexpr std::size_t kOwn = 0; // the player that is shown

class Maker {
public:
  app::GameSession session;

  void send(const app::Intent &intent) {
    const auto outcome = session.apply(intent);
    if (!outcome.accepted)
      std::cerr << "demo game: refused: " << outcome.reason << "\n";
    EOS_REQUIRE(outcome.accepted);
  }

  template <typename Change>
  void edit(Change change) {
    GameState state;
    EOS_REQUIRE(static_cast<bool>(state::load(state, session.save().blob)));
    change(state);
    const auto saved = state::save(state);
    EOS_REQUIRE(static_cast<bool>(saved));
    EOS_REQUIRE(session.load(saved.blob).accepted);
  }

  void cash(std::uint32_t ticks) {
    edit([&](GameState &state) {
      state.players[kOwn].cash = Megacredits::from_ticks_unchecked(ticks);
    });
  }

  // Places the parts, each as soon as it meets the station, and then switches them: one goes on
  // only when there is enough support.
  void build(std::size_t station, const std::vector<Part> &parts) {
    inRounds(parts, [&](const Part &part) {
      return session
          .apply(app::Intent{fe::place(
              kOwn,
              station,
              part.cell / 12,
              part.cell % 12,
              part.module,
              static_cast<Rotation>(part.turns),
              false)})
          .accepted;
    });
    inRounds(parts, [&](const Part &part) {
      const auto placed = q::placedModule(session.game(), station, part.cell);
      EOS_REQUIRE(placed.has_value());
      const auto commands =
          fe::changeUse(kOwn, station, part.cell, useOf(part.use), fe::UseScope::kModule);
      return placed->allowedUses.empty() || placed->use == useOf(part.use) ||
          session.apply(app::Intent{commands.front()}).accepted;
    });
  }

  std::size_t newStation() {
    const std::size_t index = session.game().state().stations.size();
    send(fe::newStation(kOwn, 2, 0));
    return index;
  }

  void probe(std::size_t owner, std::size_t planet, std::size_t body, unsigned quarters) {
    edit([&](GameState &state) {
      const bool own = state.play.rules.sameTime; // every player numbers their own
      std::size_t id = own ? 256 * owner : 0;
      for (const auto &other : state.probes) {
        if (!own || other.owner.value() == owner)
          id = std::max(id, static_cast<std::size_t>(other.id.value()) + 1);
      }
      model::Probe probe;
      probe.id = model::ProbeId(static_cast<decltype(probe.id.value())>(id));
      probe.owner = model::PlayerId(static_cast<std::uint8_t>(owner));
      probe.world = static_cast<std::uint8_t>(planet);
      probe.body = static_cast<std::uint8_t>(body);
      probe.quarters_to_arrival = static_cast<std::uint8_t>(quarters);
      state.probes.push_back(probe);
    });
  }

private:
  // Goes through the parts until `done` is true for each. No round may be in vain.
  template <typename Done>
  static void inRounds(std::vector<Part> parts, Done done) {
    while (!parts.empty()) {
      const std::size_t before = parts.size();
      parts.erase(std::remove_if(parts.begin(), parts.end(), done), parts.end());
      EOS_REQUIRE(parts.size() < before);
    }
  }
};

game::SetupGame setupFor(Demo demo) {
  fe::UiState ui;
  ui.setup.seed = 2030;
  const bool goal = demo == Demo::kRace || demo == Demo::kWon;
  const bool plain = demo == Demo::kFirst || demo == Demo::kLost || demo == Demo::kLoss ||
      demo == Demo::kRich || demo == Demo::kFull || demo == Demo::kWide;
  fe::setMission(ui, goal ? 4 : plain ? 0 : 6);
  ui.setup.rebalanced = demo != Demo::kOriginal;
  ui.setup.shuttles = false; // they start when the stations are built
  ui.setup.ads = ui.setup.sponsors = true;
  constexpr const char *kNames[] = {
      "Orbital Dynamics", "Helios Corp", "Tranquility Ltd", "Red Star"};
  const bool wide = demo == Demo::kWide;
  for (std::size_t i = 0; i < 4; ++i) {
    if (i != 0) {
      fe::setSlotType(ui.setup, i, wide ? game::PlayerKind::kHuman : game::PlayerKind::kComputer);
      ui.setup.players[i].level = game::ComputerLevel::kSkilled;
    }
    ui.setup.players[i].name = wide ? std::string(17, 'W') + std::to_string(i + 1) : kNames[i];
  }
  return fe::setupGameOf(ui.setup);
}

void buildStations(Maker &make, bool listener) {
  make.edit([](GameState &state) {
    for (std::size_t t = 0; t < state.technologies.size(); ++t) {
      state.technologies[t].level_letter[kOwn] = static_cast<std::uint8_t>(t % 5 == 3 ? 'B' : 'C');
      state.technologies[t].level_progress[kOwn] = static_cast<std::uint8_t>((37 * t + 12) % 100);
    }
    state.play.station_permits[kOwn] = 6;
  });
  make.cash(90000);
  struct Plan {
    const char *name;
    const std::vector<Part> &parts;
    model::PlanetId planet;
    std::uint8_t body;
  };
  const Plan plans[] = {
      {"Freedom", kFreedom, model::PlanetId::kEarth, 0},
      {"Luna Gate", kLunaGate, model::PlanetId::kEarth, 3},
      {"Ares One", kAresOne, model::PlanetId::kMars, 0},
      {"Listener", kListener, model::PlanetId::kEarth, 1}};
  std::vector<std::size_t> made;
  for (const auto &plan : plans) {
    if (made.size() == 3 && !listener)
      break;
    const auto own = q::stations(make.session.game(), kOwn);
    made.push_back(made.empty() ? own.front().index : make.newStation());
    auto parts = plan.parts;
    for (auto &part :
         parts) { // with the rules of the original there is not enough support for this one
      if (part.module == 25 && !make.session.game().state().play.rebalanced)
        part.use = 'o';
    }
    make.build(made.back(), parts);
    make.cash(90000);
  }
  make.edit([&](GameState &state) {
    for (std::size_t i = 0; i < made.size(); ++i) {
      state.stations[made[i]].name = plans[i].name;
      state.stations[made[i]].planet = plans[i].planet;
      state.stations[made[i]].location = plans[i].body;
    }
  });
}

// Levels as a player has them after a year, and the others not far off.
void setLevels(GameState &state) {
  constexpr int kLevels[4][16] = {
      {88, 71, 52, 90, 64, 35, 44, 47, 57, 26, 12, 19, 104, 83, 41, 92},
      {41, 66, 81, 38, 22, 57, 18, 9, 33, 62, 47, 70, 58, 24, 12, 36},
      {112, 20, 14, 72, 96, 61, 25, 31, 12, 8, 5, 22, 79, 40, 36, 101},
      {33, 48, 27, 16, 43, 12, 76, 68, 94, 39, 28, 15, 46, 109, 63, 54}};
  for (std::size_t t = 0; t < state.technologies.size(); ++t) {
    for (std::size_t p = 0; p < 4; ++p) {
      state.technologies[t].level_letter[p] = static_cast<std::uint8_t>('A' + kLevels[p][t] / 100);
      state.technologies[t].level_progress[p] = static_cast<std::uint8_t>(kLevels[p][t] % 100);
    }
  }
}

void addGifts(GameState &state) {
  using Kind = state::Gift::Kind;
  const auto give = [&](std::uint8_t giver,
                        std::uint8_t recipient,
                        Kind kind,
                        std::uint8_t item,
                        std::uint32_t ticks) {
    state::Gift gift;
    gift.giver = giver;
    gift.recipient = recipient;
    gift.kind = kind;
    gift.item = item;
    gift.amount = Megacredits::from_ticks_unchecked(ticks);
    gift.letter = state.technologies[item].level_letter[giver];
    gift.progress = state.technologies[item].level_progress[giver];
    state.gifts.push_back(gift);
  };
  give(0, 1, Kind::kTechnology, 3, 0);
  give(0, 3, Kind::kCash, 0, 250);
  give(1, 0, Kind::kTechnology, 2, 0);
  give(2, 0, Kind::kTechnology, 0, 0);
  give(3, 0, Kind::kModule, 9, 0);
}

// The four quarters, with the probes of each and the flights from the last one on.
void playYear(Maker &make, Demo demo, bool space) {
  if (space) {
    make.cash(20000);
    constexpr std::pair<int, int> kFirst[] = {{2, 3}, {1, 0}, {3, 1}, {4, 3}, {5, 7}, {8, 1}};
    for (const auto &[planet, body] : kFirst)
      make.send(
          fe::launchProbe(kOwn, static_cast<std::size_t>(planet), static_cast<std::size_t>(body)));
    struct Other {
      std::size_t owner, planet, body;
      unsigned quarters;
    };
    constexpr Other kOthers[] = {
        {1, 3, 0, 4},
        {1, 4, 0, 6},
        {1, 2, 3, 1},
        {2, 1, 0, 3},
        {2, 5, 0, 8},
        {3, 3, 0, 4},
        {3, 6, 0, 10},
        {3, 0, 0, 5}};
    for (const auto &other : kOthers)
      make.probe(other.owner, other.planet, other.body, other.quarters);
  }
  constexpr std::pair<std::size_t, std::size_t> kLater[] = {{3, 0}, {4, 5}, {4, 2}, {7, 1}};
  for (std::uint32_t quarter = 0; quarter < 4; ++quarter) {
    make.cash(4300 + 608 * quarter);
    if (space)
      make.send(fe::launchProbe(kOwn, kLater[quarter].first, kLater[quarter].second));
    if (quarter == 3) {
      make.edit([&](GameState &state) {
        state.play.shuttles = space;
        if (demo == Demo::kGifts)
          addGifts(state);
      });
    }
    make.send(fe::nextQuarter());
  }
  make.edit([](GameState &state) {
    state.players[kOwn].savings = Megacredits::from_ticks_unchecked(2200);
    state.players[kOwn].loans = Megacredits::from_ticks_unchecked(300);
  });
}

// Something is on its way up, and something has arrived.
void loadFlights(Maker &make, Demo demo) {
  make.send(fe::openShuttles(kOwn));
  make.cash(20000);
  bool orbiter = false, lifter = false;
  for (const auto &flight : q::flights(make.session.game(), kOwn)) {
    const bool heavy = q::hold(make.session.game(), flight.index, kOwn).tons > 2;
    bool &done = heavy ? lifter : orbiter;
    if (flight.freeTons == 0 || done)
      continue;
    done = true;
    if (heavy)
      make.send(fe::loadShuttle(kOwn, flight.index, 4));
    make.send(fe::loadShuttle(kOwn, flight.index, 13));
  }
  EOS_REQUIRE(orbiter || lifter);
  make.edit([&](GameState &state) {
    state.players[kOwn].ready_stock[9] = 1;
    state.players[kOwn].ready_stock[17] = 2;
    if (demo != Demo::kOriginal)
      return;
    for (auto &vehicle : state.vehicles) { // the bays are shared
      const auto free =
          std::find(vehicle.cargo.begin(), vehicle.cargo.end(), game::constants::kFreeRecord);
      if (vehicle.cargo_owner[0] != kOwn || vehicle.cargo[0] >= 40 ||
          free != vehicle.cargo.begin() + 1)
        continue;
      *free = 3; // Life A, one ton
      vehicle.cargo_owner[1] = 1;
      break;
    }
  });
}

void setMissionPoints(GameState &state, Demo demo) {
  constexpr std::uint16_t kPoints[4] = {185, 60, 120, 0};
  for (std::size_t p = 0; p < 4; ++p)
    state.players[p].mission_points = kPoints[demo == Demo::kLost ? 3 - p : p];
  if (demo == Demo::kWon)
    state.players[kOwn].mission_points += 80;
  if (demo == Demo::kLost)
    state.quarter = 8; // the last one of that mission
}

void makeRich(GameState &state) {
  auto &player = state.players[kOwn];
  for (auto &charge : player.charge_last_quarter)
    charge = Megacredits::from_ticks_unchecked(charge.ticks() * 87);
  player.last_quarter_cash = Megacredits::from_ticks_unchecked(1834510);
  player.savings = Megacredits::from_ticks_unchecked(2511234);
  player.loans = Megacredits::from_ticks_unchecked(4000);
  for (const std::size_t module : {9U, 14U, 22U, 30U})
    player.ready_stock[module] = 1;
}

void openEverything(GameState &state) {
  for (std::size_t t = 0; t < state.technologies.size(); ++t) {
    for (std::size_t p = 0; p < 4; ++p) {
      const std::size_t level = 300 + (t * 37 + p * 53) % 190;
      state.technologies[t].level_letter[p] = static_cast<std::uint8_t>('A' + level / 100);
      state.technologies[t].level_progress[p] = static_cast<std::uint8_t>(level % 100);
    }
    if (t % 5 == 0)
      state.technologies[t].sponsor = kOwn;
  }
  auto &player = state.players[kOwn];
  for (std::size_t i = 0; i < player.research_count.size(); ++i) {
    const std::size_t module = model::Player::kFirstCommerceType + i;
    player.research_count[i] = player.research_count_prev[i] =
        static_cast<std::uint16_t>(1 + i % 3);
    player.module_count[module] = player.module_count_prev[module] =
        static_cast<std::uint16_t>(3 + i % 4);
    player.use_percent[i] = static_cast<std::uint8_t>(100 - (i * 29) % 90);
    player.charge_last_quarter[i] =
        Megacredits::from_ticks_unchecked(static_cast<std::uint32_t>(150 + (i * 71) % 400));
    player.enhancements[i] = static_cast<std::uint16_t>((i * 7) % 13);
    player.breakthroughs[i] = static_cast<std::uint16_t>((i * 5) % 4);
  }
}

// The records of the news as the game keeps them (kb/notes/news.md 2): the second byte is the sort.
void addNews(GameState &state) {
  const auto station = static_cast<std::uint8_t>(state.stations.front().id.value());
  const std::uint8_t items[][7] = {
      {0, 8, 0, 0, 0, 0, 0},     {2, 8, 3, 4, 18, 2, 0},    {0, 8, 8, 2, 0, 0, 0},
      {0, 8, 15, 1, 0, 0, 0},    {0, 1, 0, 1, 0, 0, 0},     {4, 1, 10, 2, 7, 6, 2},
      {0, 2, 0x00, 1, 0, 0, 0},  {0, 2, 0x2B, 3, 0, 0, 0},  {0, 3, 0x20, 4, station, 6, 0},
      {0, 4, 0x44, 40, 0, 4, 0}, {0, 4, 0x70, 55, 1, 5, 0}, {0, 5, 22, 1, 0, 0, 0},
      {0, 5, 11, 5, 0, 0, 0},    {0, 6, 14, 0, 0, 0, 0},    {0, 9, 2, 0, 0, 0, 0},
      {0, 0, 0, 0, 0, 0, 0},     {0, 0, 1, 4, 0, 0, 0},     {0, 0, 2, 6, 0, 0, 0},
      {0, 0, 1, 8, 0, 0, 0},     {0, 0, 2, 10, 0, 0, 0}};
  state.news.resize(std::size(items));
  for (std::size_t i = 0; i < std::size(items); ++i)
    state.news[i].opaque.assign(std::begin(items[i]), std::end(items[i]));
}

void addCargoStations(GameState &state) {
  struct Sort {
    const char *name;
    std::uint8_t code, planet, body;
    std::array<std::uint8_t, 4> cargo;
    std::uint8_t ore;
    bool complete;
  };
  constexpr Sort kSorts[] = {
      {"Mercy", 8, 2, 0, {5, 0, 0, 0}, 0, false},
      {"Slipway", 9, 2, 0, {20, 0, 0, 0}, 0, true},
      {"Tycho", 20, 2, 3, {4, 8, 8, 16}, 1, true},
      {"Kepler", 20, 2, 3, {4, 5, 2, 0}, 0, false},
      {"Net One", 11, 2, 2, {8, 0, 0, 0}, 1, true},
      {"Smelter", 12, 2, 1, {32, 0, 0, 0}, 1, true},
      {"Foundry", 13, 2, 1, {21, 0, 0, 0}, 0, false},
      {"Eden", 14, 2, 1, {23, 0, 0, 0}, 12, false},
      {"Argo", 15, 2, 0, {15, 0, 0, 0}, 0, true},
      {"Phobos B", 10, 3, 1, {0, 0, 0, 0}, 0, false},
      {"Outpost", 0, 2, 0, {0, 0, 0, 0}, 0, false}};
  std::size_t slot = 0;
  for (auto &station : state.stations) {
    if (station.owner != kOwn)
      continue;
    ++slot;
    if (station.name == "Ares One" || station.name == "Luna Gate")
      station.station_class = 7;
    if (station.name == "Ares One")
      station.fuel = 24;
    if (station.name == "Luna Gate")
      station.arrival = 3;
  }
  for (const auto &sort : kSorts) {
    auto station =
        game::makeStationRecord(kOwn, static_cast<std::uint8_t>(slot++), sort.planet, sort.body, 2);
    station.name = sort.name;
    station.station_class = sort.code;
    std::copy(sort.cargo.begin(), sort.cargo.end(), station.delivery_counters.begin());
    station.ore_units = sort.ore;
    station.complete = sort.complete;
    state.stations.push_back(station);
  }
  for (std::size_t module = 27; module <= 37; ++module)
    state.players[kOwn].ready_stock[module] = static_cast<std::uint8_t>(module % 3);
}

} // namespace

app::GameSession demoGame(Demo demo) {
  Maker make;
  make.send(setupFor(demo));
  if (demo == Demo::kFirst)
    return make.session;
  const bool space =
      demo != Demo::kLoss && demo != Demo::kRich && demo != Demo::kFull && demo != Demo::kWide;
  buildStations(make, space);
  make.edit(setLevels);
  for (const std::size_t module : {20U, 24U})
    make.send(fe::setGoal(kOwn, module, 1));
  playYear(make, demo, space);
  if (space)
    loadFlights(make, demo);
  make.cash(4869);
  switch (demo) {
  case Demo::kRace:
    make.edit([](GameState &state) { setMissionPoints(state, Demo::kRace); });
    break;
  case Demo::kWon:
  case Demo::kLost:
    make.edit([&](GameState &state) { setMissionPoints(state, demo); });
    make.send(fe::nextQuarter());
    EOS_REQUIRE(make.session.game().phase() == game::Phase::kMissionEnd);
    break;
  case Demo::kLoss:
    make.edit([](GameState &state) {
      for (auto &use : state.players[kOwn].use_percent)
        use = static_cast<std::uint8_t>(use / 4);
      state.players[kOwn].last_quarter_cash = Megacredits::from_ticks_unchecked(3120);
    });
    make.cash(1513);
    break;
  case Demo::kRich:
    make.edit(makeRich);
    make.cash(2017334);
    break;
  case Demo::kFull:
    make.edit(openEverything);
    break;
  case Demo::kNews:
    make.edit(addNews);
    break;
  case Demo::kCargo:
    make.edit(addCargoStations);
    break;
  case Demo::kFirst:
  case Demo::kYear:
  case Demo::kGifts:
  case Demo::kOriginal:
  case Demo::kWide:
    break;
  }
  return make.session;
}

} // namespace eos::checks
