// All players move at the same time (Rebalanced; deliberate difference, user decision,
// 2026-12-23): the order of the players does not matter. Four people each make random commands on
// a private copy of the game; the accepted ones are played on two common games, one in the order
// of players 0-3 and one in 3-0, and both must be the same after Next Quarter. The same for four
// computers of each level, called in both orders. All of it with Shuttles off and on; on, the
// people and the computers that obey the shuttle rule also load flights.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <type_traits>
#include <variant>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/activities/ShuttleSchedule.hpp"
#include "../game/events/Events.hpp"
#include "../game/opponents/Opponents.hpp"
#include "../game/settlement/Settlement.hpp"
#include "Parallel.hpp"
#include "Require.hpp"

namespace {

using namespace eos::game;
using eos::state::GameState;

constexpr unsigned kSeeds = 6;
constexpr unsigned kQuarters = 3;
constexpr unsigned kCommands = 30; // accepted per player and quarter
constexpr unsigned kAttempts = 20000;
constexpr std::size_t kPlayers = 4;
// Free Form, Cargoliner, Hospital, Dry Dock and the other advanced classes.
constexpr std::array<std::uint8_t, 8> kClasses{0, 7, 8, 9, 0x0A, 0x0C, 0x0E, 0x14};

// The state as bytes, the stations in the order of their ids.
eos::state::Blob bytesOf(GameState state) {
  std::sort(state.stations.begin(), state.stations.end(), [](const auto &a, const auto &b) {
    return a.id.value() < b.id.value();
  });
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  return saved.blob;
}

struct Move {
  Command command;
  int station{-1}; // the id of the station the command names, which is an index in its copy
};

template <typename T, typename = void>
struct NamesStation : std::false_type {};
template <typename T>
struct NamesStation<T, std::void_t<decltype(T::station)>> : std::true_type {};

// The command with its station's index in `state`, or false when there is no such station.
bool translate(Move &move, const GameState &state) {
  return std::visit(
      [&](auto &command) {
        if constexpr (NamesStation<std::decay_t<decltype(command)>>::value) {
          for (std::size_t i = 0; i < state.stations.size(); ++i) {
            if (state.stations[i].id.value() == move.station) {
              command.station = i;
              return true;
            }
          }
          return false;
        } else {
          return true;
        }
      },
      move.command);
}

Command
randomCommand(std::mt19937 &random, const GameState &state, std::size_t player, bool shuttles) {
  const auto below = [&](std::size_t n) { return static_cast<std::size_t>(random() % n); };
  const auto money = [&](std::size_t n) {
    return eos::model::Megacredits::from_ticks_unchecked(static_cast<std::uint32_t>(below(n) + 1));
  };
  std::vector<std::size_t> own;
  for (std::size_t i = 0; i < state.stations.size(); ++i) {
    if (state.stations[i].owner == player)
      own.push_back(i);
  }
  const std::size_t station = own.empty() ? 0 : own[below(own.size())];
  const std::size_t other = (player + 1 + below(kPlayers - 1)) % kPlayers;
  // A cell of the station that holds a module, where there is one.
  std::size_t cell = below(eos::model::Station::kCellCount);
  if (station < state.stations.size()) {
    std::vector<std::size_t> used;
    for (std::size_t c = 0; c < eos::model::Station::kCellCount; ++c) {
      const auto module = state.stations[station].module_cells[c];
      // Cargo modules several times over: DeliverPlaced takes only these.
      for (int n = module >= 27 && module < 38 ? 8 : 1;
           module < eos::model::Station::kEmptyCell && n > 0;
           --n)
        used.push_back(c);
    }
    if (!used.empty())
      cell = used[below(used.size())];
  }
  const auto use = static_cast<construction::UseState>(below(3));
  // With Shuttles one command more, and often.
  if (shuttles && !state.vehicles.empty() && below(4) == 0)
    return LoadShuttle{player, below(state.vehicles.size()), 9 + below(29)};
  switch (below(19)) {
  case 0:
    return NewStation{player, 2, 0, kClasses[below(kClasses.size())]};
  case 1:
    return PlaceModule{
        player,
        station,
        below(12),
        below(12),
        below(3) == 0       ? 27 + below(11)
            : below(3) == 0 ? below(27)
                            : 9 + below(18),
        static_cast<construction::Rotation>(below(4)),
        use,
        below(4) == 0};
  case 2:
    return ChangeUse{player, station, cell, use, below(4) == 0};
  case 3:
    return ShiftStation{player, station, static_cast<ShiftStation::Direction>(below(4))};
  case 4:
    return RenameStation{player, station, "S" + std::to_string(below(1000))};
  case 5:
    return ChooseClass{player, station, static_cast<std::uint8_t>(below(2) == 0 ? 0x20 : 7)};
  case 6:
    return Deliver{player, station, 27 + below(11), below(4) == 0};
  case 7:
    return DeliverPlaced{player, station, cell, below(2) == 0};
  case 8:
    return MoveStation{player, station, static_cast<std::uint8_t>(below(3))};
  case 9:
    return LaunchCargoliner{player, station, 2 + below(3), below(3)};
  case 10:
    return SetCharge{player, 9 + below(20), below(2) == 0, money(50)};
  case 11:
    return SetResearchGoal{player, 9 + below(20), static_cast<std::uint8_t>(below(2))};
  case 12:
    return Advertise{player, below(16), below(7)};
  case 13:
    return Bank{player, static_cast<finance::BankOperation>(below(4)), money(2000)};
  case 14:
    return TradeCash{player, other, money(500)};
  case 15:
    return TradeModule{player, other, 9 + below(8)};
  case 16:
    return TradeTechnology{player, other, below(16)};
  default:
    return LaunchProbe{player, below(9), below(14)};
  }
}

void edit(Controller &controller, unsigned seed) {
  GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  std::mt19937 random(seed);
  for (std::size_t p = 0; p < kPlayers; ++p) {
    auto &player = state.players[p];
    player.cash = eos::model::Megacredits::from_ticks_unchecked(200000);
    for (std::size_t m = 9; m < 40; ++m)
      player.ready_stock[m] = static_cast<std::uint16_t>(random() % 3);
    for (auto &technology : state.technologies) {
      technology.level_letter[p] = static_cast<std::uint8_t>('A' + random() % 26);
      technology.level_progress[p] = static_cast<std::uint8_t>(random() % 100);
    }
    state.play.station_permits[p] = 6;
    // A Cargoliner to launch.
    state.stations.push_back(makeStationRecord(p, 20, 2, 0, state.quarter));
    state.stations.back().station_class = 7;
  }
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
  // Stations that the deliveries need: a Dry Dock and a Space Colony each.
  for (std::size_t p = 0; p < kPlayers; ++p) {
    for (const std::uint8_t code : {9, 0x0E})
      EOS_REQUIRE(controller.process(Command{NewStation{p, 2, 0, code}}));
  }
}

using Counts = std::map<std::size_t, unsigned>; // accepted commands by kind (variant index)

// The players that two or more others give a technology this quarter.
unsigned twoGivers(const GameState &state) {
  unsigned result = 0;
  for (std::size_t p = 0; p < kPlayers; ++p) {
    unsigned givers = 0;
    int last = -1; // the gifts are sorted by giver
    for (const auto &gift : state.gifts) {
      if (gift.kind == eos::state::Gift::Kind::kTechnology && gift.recipient == p &&
          gift.giver != last) {
        last = gift.giver;
        ++givers;
      }
    }
    result += givers >= 2;
  }
  return result;
}

void playPeople(unsigned seed, bool shuttles, Counts &counts, unsigned &shared) {
  SetupGame setup;
  setup.rebalanced = true;
  setup.shuttles = shuttles;
  setup.sponsors = true;
  setup.ads = true;
  setup.seed = static_cast<std::uint16_t>(seed);
  setup.mission = seed % 7;
  for (auto &player : setup.players)
    player = {"P", PlayerKind::kHuman};
  Controller forward;
  EOS_REQUIRE(forward.process(Command{setup}));
  EOS_REQUIRE(forward.game().state().play.rules.sameTime);
  edit(forward, seed);
  auto backward = forward;

  std::mt19937 random(1000 + seed);
  for (unsigned quarter = 0; quarter < kQuarters; ++quarter) {
    std::array<std::vector<Move>, kPlayers> moves;
    for (std::size_t p = 0; p < kPlayers; ++p) {
      auto copy = forward;
      for (unsigned n = 0; n < kAttempts && moves[p].size() < kCommands; ++n) {
        Move move{randomCommand(random, copy.game().state(), p, shuttles)};
        std::visit(
            [&](const auto &command) {
              if constexpr (NamesStation<std::decay_t<decltype(command)>>::value) {
                if (command.station < copy.game().state().stations.size())
                  move.station = copy.game().state().stations[command.station].id.value();
              }
            },
            move.command);
        if (!copy.process(move.command))
          continue;
        ++counts[move.command.index()];
        moves[p].push_back(move);
      }
    }
    const auto play = [&](Controller &game, std::size_t p) {
      for (auto move : moves[p]) {
        EOS_REQUIRE(translate(move, game.game().state()));
        const auto done = game.process(move.command);
        if (!done)
          std::cerr << "seed " << seed << " quarter " << quarter << " player " << p << " command "
                    << move.command.index() << ": " << done.reason << '\n';
        EOS_REQUIRE(done);
      }
    };
    for (std::size_t i = 0; i < kPlayers; ++i) {
      play(forward, i);
      play(backward, kPlayers - 1 - i);
    }
    EOS_REQUIRE(bytesOf(forward.game().state()) == bytesOf(backward.game().state()));
    shared += twoGivers(forward.game().state());
    EOS_REQUIRE(forward.process(Command{NextQuarter{}}));
    EOS_REQUIRE(backward.process(Command{NextQuarter{}}));
    EOS_REQUIRE(bytesOf(forward.game().state()) == bytesOf(backward.game().state()));
  }
}

// Returns the loads that the computers made.
std::size_t playComputers(unsigned seed, ComputerLevel level, bool shuttles) {
  SetupGame setup;
  setup.rebalanced = true;
  setup.shuttles = shuttles;
  setup.sponsors = true;
  setup.ads = true;
  setup.seed = static_cast<std::uint16_t>(seed);
  setup.mission = seed % 7;
  for (auto &player : setup.players)
    player = {"P", PlayerKind::kHuman};
  Controller start;
  EOS_REQUIRE(start.process(Command{setup}));
  GameState forward = start.game().state();
  for (std::size_t p = 0; p < kPlayers; ++p) {
    forward.players[p].type = eos::model::PlayerType::kComputer;
    forward.play.kinds[p] = static_cast<std::uint8_t>(PlayerKind::kComputer);
    forward.play.levels[p] = static_cast<std::uint8_t>(level);
  }
  eos::model::Random habits = forward.random;
  opponents::startExperts(forward, habits);
  GameState backward = forward;

  // Each computer has its own random source, the same in both orders.
  std::array<eos::model::Random, kPlayers> first;
  for (std::size_t p = 0; p < kPlayers; ++p) {
    first[p] = forward.random;
    for (std::size_t n = 0; n < 100 * (p + 1); ++n)
      (void)first[p].draw(100);
  }
  auto second = first;
  std::size_t loads = 0;
  for (unsigned quarter = 0; quarter < kQuarters; ++quarter) {
    for (std::size_t i = 0; i < kPlayers; ++i) {
      const std::size_t q = kPlayers - 1 - i;
      opponents::playComputerLevel(forward, i, level, first[i]);
      opponents::playComputerLevel(backward, q, level, second[q]);
    }
    const bool same = bytesOf(forward) == bytesOf(backward);
    if (!same)
      std::cerr << "computers: seed " << seed << " level " << static_cast<int>(level) << " quarter "
                << quarter << " differs after the turns\n";
    EOS_REQUIRE(same);
    for (const auto &flight : forward.vehicles)
      loads += flight.loads.size();
    // The rest of Next Quarter.
    for (auto *state : {&forward, &backward}) {
      settlement::settleAds(*state);
      settlement::SettlementScratch scratch;
      EOS_REQUIRE(
          settlement::SettlementService{}.settleQuarter(*state, scratch, state->random).ok());
      events::quarterEndTopic(*state, state->random);
      activities::startShuttleQuarter(*state);
    }
    EOS_REQUIRE(bytesOf(forward) == bytesOf(backward));
  }
  return loads;
}

} // namespace

int main() {
  for (const bool shuttles : {false, true}) {
    std::array<Counts, kSeeds> counts;
    std::array<unsigned, kSeeds> shared{};
    eos::checks::inParallel(
        kSeeds, [&](unsigned seed) { playPeople(seed, shuttles, counts[seed], shared[seed]); });
    unsigned twice = 0;
    for (const auto n : shared)
      twice += n;
    std::cout << "q_same_time: shuttles " << shuttles
              << ", receivers of technology from two or more givers: " << twice << '\n';
    EOS_REQUIRE(twice > 0);
    Counts all;
    for (const auto &one : counts) {
      for (const auto &[kind, n] : one)
        all[kind] += n;
    }
    std::cout << "q_same_time: shuttles " << shuttles << ", accepted commands by kind:";
    for (const auto &[kind, n] : all)
      std::cout << ' ' << kind << ':' << n;
    std::cout << '\n';
    EOS_REQUIRE((all[Command{LoadShuttle{}}.index()] > 0) == shuttles);
    constexpr unsigned kLevels = static_cast<unsigned>(ComputerLevel::kExpert) + 1;
    std::array<std::size_t, kLevels * kSeeds> loads{};
    eos::checks::inParallel(kLevels * kSeeds, [&](unsigned i) {
      loads[i] = playComputers(i / kLevels, static_cast<ComputerLevel>(i % kLevels), shuttles);
    });
    std::size_t made = 0;
    for (const auto n : loads)
      made += n;
    std::cout << "q_same_time: shuttles " << shuttles << ", loads of the computers: " << made
              << '\n';
    EOS_REQUIRE((made > 0) == shuttles);
  }
  std::cout << "q_same_time passed\n";
  return 0;
}
