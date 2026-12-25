// Sample messages and moves for the network checks (P17 T3): one of each message, and one move
// of each code. Shared by n_messages.cpp and n_malformed.cpp.
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/GameConstants.hpp"
#include "../model/RecordTypes.hpp"
#include "../net/Messages.hpp"
#include "../net/Move.hpp"
#include "../state/State.hpp"

namespace eos::checks::net_samples {

using eos::game::Command;
using eos::model::Megacredits;
using eos::model::PlanetId;
using eos::model::Station;
using eos::model::StationId;
using eos::net::kNoStation;
using eos::net::Message;
using eos::net::Move;

// One station of a seat, the slot as the game numbers it (32 x player + slot).
inline Station station(std::size_t player, std::size_t slot) {
  Station s;
  s.id = StationId(
      static_cast<std::uint16_t>(player * eos::game::constants::kStationSlotsPerPlayer + slot));
  s.owner = static_cast<std::uint8_t>(player);
  s.planet = PlanetId::kEarth;
  return s;
}

inline eos::state::GameState stateWith(const std::vector<Station> &stations) {
  eos::state::GameState state = eos::state::game_state_from_record(0);
  state.stations = stations;
  return state;
}

// One move of every code, with values inside the bounds. Station codes name station 34 (seat 1,
// slot 2).
inline std::vector<Move> sampleMoves() {
  constexpr std::uint16_t kStation = 34;
  std::vector<Move> out;
  auto add = [&out](Command command, std::uint16_t id = kNoStation) {
    Move move;
    move.command = std::move(command);
    move.station = id;
    out.push_back(std::move(move));
  };
  using namespace eos::game;
  using eos::game::construction::Rotation;
  using eos::game::construction::UseState;
  add(PlaceModule{0, 0, 11, 0, 39, Rotation::kThreeQuarter, UseState::kInactive, true}, kStation);
  add(ChangeUse{0, 0, 143, UseState::kResearch, true}, kStation);
  add(Bank{
      0, eos::game::finance::BankOperation::kMakeLoan, Megacredits::from_ticks_unchecked(1234)});
  add(TradeCash{0, 3, Megacredits::from_ticks_unchecked(5)});
  add(TradeModule{0, 1, 20});
  add(TradeTechnology{0, 2, 15});
  add(LaunchProbe{0, 8, 13});
  add(LoadShuttle{0, 4095, 39});
  add(SetCharge{0, 0, false, Megacredits::from_ticks_unchecked(1)});
  add(SetResearchGoal{0, 39, 1});
  add(NewStation{0, 2, 0, 0x20});
  add(ShiftStation{0, 0, ShiftStation::Direction::kLeft}, kStation);
  add(Advertise{0, 15, 6});
  add(OpenShuttles{0});
  add(ChooseClass{0, 0, 0x0E}, kStation);
  add(Deliver{0, 0, 27, false}, kStation);
  add(DeliverPlaced{0, 0, 0, false}, kStation);
  add(MoveStation{0, 0, 13, 255}, kStation);
  add(RenameStation{0, 0, "Hub 1"}, kStation);
  add(LaunchCargoliner{0, 0, 4, 2}, kStation);
  return out;
}

inline eos::net::Token token(std::uint8_t start) {
  eos::net::Token t{};
  for (std::size_t i = 0; i < t.size(); ++i)
    t[i] = static_cast<std::uint8_t>(start + i);
  return t;
}

inline eos::net::SeatInfo seat(eos::game::PlayerKind kind, std::string name) {
  eos::net::SeatInfo s;
  s.kind = kind;
  s.level = eos::game::ComputerLevel::kExpert;
  s.colour = eos::game::PlayerColor::kCyan;
  s.name = std::move(name);
  s.presence = eos::net::Presence::kAway;
  s.progress = eos::net::SeatProgress::kComputerStands;
  return s;
}

inline std::vector<Message> sampleMessages(const std::vector<Move> &allMoves) {
  std::vector<Message> out;
  eos::net::Hello hello;
  hello.header.magic = eos::net::kMagic;
  hello.header.protocol = eos::net::kProtocol;
  hello.header.version = "0.2";
  hello.header.fingerprint = {1, 2, 3, 4, 5, 6, 7, 8};
  hello.code = "7KQ2";
  hello.name = "Ann";
  hello.token = token(0);
  out.push_back(hello);
  out.push_back(eos::net::Command{5, 2, allMoves.front()});
  out.push_back(eos::net::EndQuarter{5, 3, 0xDEADBEEFU});
  out.push_back(eos::net::TakeBack{5});
  out.push_back(eos::net::Ping{77});
  out.push_back(eos::net::Pong{77});
  out.push_back(eos::net::Leave{});
  out.push_back(eos::net::Refused{"Wrong code."});
  eos::net::Welcome welcome;
  welcome.seat = 2;
  welcome.token = token(9);
  welcome.gameId = {8, 7, 6, 5, 4, 3, 2, 1};
  out.push_back(welcome);
  eos::net::Roster roster;
  roster.phase = eos::net::RosterPhase::kPlaying;
  roster.quarter = 3;
  roster.seats[0] = seat(eos::game::PlayerKind::kHuman, "Ann");
  roster.seats[1] = seat(eos::game::PlayerKind::kComputer, "Bo");
  roster.seats[2] = seat(eos::game::PlayerKind::kEmpty, "");
  roster.seats[3] = seat(eos::game::PlayerKind::kHuman, "Cy");
  roster.secondsLeft = 65535;
  roster.mission = 6;
  roster.difficulty = eos::state::MissionDifficulty::kHard;
  roster.rules = 0x1F;
  out.push_back(roster);
  eos::net::TurnStart turn;
  turn.epoch = 9;
  turn.why = eos::net::TurnWhy::kCatchingUp;
  turn.state = {1, 2, 3, 4, 5};
  turn.ended = true;
  turn.moves = allMoves;
  out.push_back(turn);
  out.push_back(eos::net::MoveRefused{9, 4, "No money."});
  out.push_back(eos::net::Bye{"Bye."});
  return out;
}

} // namespace eos::checks::net_samples
