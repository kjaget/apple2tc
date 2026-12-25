#pragma once

// Random commands for checks that play many games: the commands of q_same_time, and its edit that
// gives every player money, stock, technology and stations to use them with.
#include <array>
#include <cstddef>
#include <cstdint>
#include <random>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "Require.hpp"

namespace eos::checks {

using namespace eos::game;
using eos::state::GameState;

inline constexpr std::size_t kPlayers = 4;
// Free Form, Cargoliner, Hospital, Dry Dock and the other advanced classes.
inline constexpr std::array<std::uint8_t, 8> kClasses{0, 7, 8, 9, 0x0A, 0x0C, 0x0E, 0x14};

inline Command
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

inline void edit(Controller &controller, unsigned seed) {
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
    if (!controller.game().isPlayerTurn(p))
      continue; // a computer player takes no commands
    for (const std::uint8_t code : {9, 0x0E})
      EOS_REQUIRE(controller.process(Command{NewStation{p, 2, 0, code}}));
  }
}

// Makes up to `wanted` accepted commands of the player; returns how many.
inline unsigned
randomPlay(Controller &game, std::mt19937 &random, std::size_t player, unsigned wanted) {
  const bool shuttles = game.game().state().play.shuttles;
  unsigned accepted = 0;
  for (unsigned n = 0; n < 3000 && accepted < wanted; ++n) {
    if (game.process(randomCommand(random, game.game().state(), player, shuttles)))
      ++accepted;
  }
  return accepted;
}

} // namespace eos::checks
