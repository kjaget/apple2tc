// Host and client sessions in memory (P17 T5): 2, 3 and 4 people, computers in the other slots,
// Shuttles off and on, 6 seeds, 6 quarters, 30 random moves each, the order of the messages mixed
// by the seed. After every quarter the host's state equals the same game played offline (seats in
// order, then Next Quarter) and every client's copy is its view of it.
#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <random>
#include <type_traits>
#include <variant>
#include <vector>

#include "NetGame.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"

namespace {

using namespace eos::checks;
namespace net = eos::net;

constexpr unsigned kSeeds = 6;
constexpr unsigned kQuarters = 6;
constexpr unsigned kMoves = 30; // accepted per seat and quarter
constexpr unsigned kAttempts = 3000;

template <typename T, typename = void>
struct NamesStation : std::false_type {};
template <typename T>
struct NamesStation<T, std::void_t<decltype(T::station)>> : std::true_type {};

// The id of the station the command names in `state`; -1 for none.
int stationOf(const Command &command, const GameState &state) {
  return std::visit(
      [&](const auto &value) -> int {
        if constexpr (NamesStation<std::decay_t<decltype(value)>>::value)
          return state.stations.at(value.station).id.value();
        else
          return -1;
      },
      command);
}

// The command with that station's index in `state`.
void translate(Command &command, int id, const GameState &state) {
  std::visit(
      [&](auto &value) {
        if constexpr (NamesStation<std::decay_t<decltype(value)>>::value) {
          std::size_t i = 0;
          while (i < state.stations.size() && state.stations[i].id.value() != id)
            ++i;
          EOS_REQUIRE(i < state.stations.size());
          value.station = i;
        }
      },
      command);
}

struct Played {
  Command command;
  int station{-1};
};

struct Totals {
  std::size_t quarters{}, moves{}, takeBacks{}, gifts{}, hiddenLoads{};
};

void hidden(const GameState &full, const GameState &view, std::size_t seat, Totals &totals) {
  EOS_REQUIRE(view.play.seed == 0 && view.play.growth_random == 0);
  EOS_REQUIRE(view.random.state() == eos::model::Random{}.state());
  for (const auto &technology : view.technologies)
    EOS_REQUIRE(technology.growth_factor == 10000);
  for (const auto &expert : view.play.experts)
    EOS_REQUIRE(expert.habits == 0 && expert.deadline == 0);
  for (std::size_t v = 0; v < view.vehicles.size(); ++v) {
    for (const auto &load : view.vehicles[v].loads)
      EOS_REQUIRE(load.player == seat);
    totals.hiddenLoads += full.vehicles[v].loads.size() - view.vehicles[v].loads.size();
  }
}

void play(unsigned seed, std::size_t people, bool shuttles, Totals &totals) {
  const auto setup = netSetup(seed, people, shuttles);
  NetGame table(setup, seed);
  for (std::size_t p = 0; p < people; ++p)
    EOS_REQUIRE(table.join(setup.players[p].name).status() == net::ClientSession::Status::kJoined);
  EOS_REQUIRE(table.host->start());
  table.pump();

  Controller offline;
  EOS_REQUIRE(offline.process(Command{setup}));
  EOS_REQUIRE(saved(offline.game().state()) == saved(table.host->game().state()));
  // Money, stock, technology and stations, so that random commands are worth something.
  edit(offline, seed);
  EOS_REQUIRE(table.host->replaceStart(saved(offline.game().state())));
  table.pump();

  std::mt19937 random(5000 + seed);
  for (unsigned quarter = 0; quarter < kQuarters; ++quarter) {
    if (offline.game().phase() == Phase::kMissionEnd)
      break;
    std::array<std::vector<Played>, kPlayers> played;
    std::array<unsigned, kPlayers> attempts{};
    std::array<bool, kPlayers> tookBack{};
    for (std::size_t p = 0; p < people; ++p) {
      auto &client = *table.clients[p];
      EOS_REQUIRE(client.seat() == p && client.hasTurn() && !client.ended());
      EOS_REQUIRE(hasView(table, client));
      hidden(table.host->game().state(), client.game().state(), p, totals);
    }
    // One step: a random side does one thing, until the host has settled.
    const auto before = table.host->game().state().quarter;
    for (unsigned step = 0; table.host->game().state().quarter == before; ++step) {
      EOS_REQUIRE(step < 100000);
      table.now += random() % 20;
      const std::size_t who = random() % (2 * people + 1);
      if (who == 2 * people) {
        table.host->tick(table.now);
      } else if (who >= people) {
        table.clients[who - people]->tick(table.now);
      } else {
        auto &client = *table.clients[who];
        if (client.ended())
          continue;
        if (played[who].size() < kMoves && attempts[who] < kAttempts) {
          // One accepted move.
          while (attempts[who] < kAttempts) {
            ++attempts[who];
            const Command command = randomCommand(random, client.game().state(), who, shuttles);
            const GameState state = client.game().state();
            if (!client.apply(command).accepted)
              continue;
            played[who].push_back({command, stationOf(command, state)});
            break;
          }
        } else {
          EOS_REQUIRE(client.endQuarter());
          // Now and then it takes the end back and ends again, while somebody else still plays.
          bool othersPlay = false;
          for (std::size_t q = 0; q < people; ++q)
            othersPlay = othersPlay || !table.clients[q]->ended();
          if (!tookBack[who] && othersPlay && random() % 3 == 0) {
            tookBack[who] = true;
            ++totals.takeBacks;
            EOS_REQUIRE(client.takeBack());
          }
        }
      }
    }
    table.pump();

    for (std::size_t p = 0; p < people; ++p) {
      for (auto &one : played[p]) {
        translate(one.command, one.station, offline.game().state());
        EOS_REQUIRE(offline.process(one.command));
      }
      totals.moves += played[p].size();
    }
    totals.gifts += offline.game().state().gifts.size();
    EOS_REQUIRE(offline.process(Command{NextQuarter{}}));
    ++totals.quarters;
    EOS_REQUIRE(saved(offline.game().state()) == saved(table.host->game().state()));
    for (std::size_t p = 0; p < people; ++p) {
      EOS_REQUIRE(!table.clients[p]->takeRefusal());
      EOS_REQUIRE(hasView(table, *table.clients[p]));
    }
    EOS_REQUIRE(table.host->refusedAtSettle() == 0);
    EOS_REQUIRE(table.host->differences() == 0);
  }
  for (std::size_t p = 0; p < people; ++p)
    EOS_REQUIRE(table.clients[p]->status() == net::ClientSession::Status::kJoined);
}

} // namespace

int main() {
  for (std::size_t people = 2; people <= 4; ++people) {
    for (const bool shuttles : {false, true}) {
      Totals totals;
      for (unsigned seed = 0; seed < kSeeds; ++seed)
        play(seed, people, shuttles, totals);
      std::cout << "n_session: people " << people << ", shuttles " << shuttles << ": quarters "
                << totals.quarters << ", moves " << totals.moves << ", take-backs "
                << totals.takeBacks << ", gifts " << totals.gifts << ", loads hidden "
                << totals.hiddenLoads << ", refusedAtSettle 0, differences 0\n";
      EOS_REQUIRE(totals.moves > 0 && totals.gifts > 0 && totals.takeBacks > 0);
    }
  }
  std::cout << "n_session passed\n";
  return 0;
}
