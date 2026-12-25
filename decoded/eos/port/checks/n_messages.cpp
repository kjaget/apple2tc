// Network messages and moves (P17 T3): every message and every move code survives encode and
// decode; moveOf and commandOf map stations by id across states that hold them in another
// order; a foreign or a missing station gives no command; the seat given is the seat set.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <optional>
#include <string>
#include <variant>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/GameConstants.hpp"
#include "../model/RecordTypes.hpp"
#include "../net/Fingerprint.hpp"
#include "../net/Messages.hpp"
#include "../net/Move.hpp"
#include "../state/State.hpp"
#include "NetSamples.hpp"
#include "Require.hpp"

namespace {

using eos::checks::net_samples::sampleMessages;
using eos::checks::net_samples::sampleMoves;
using eos::checks::net_samples::stateWith;
using eos::checks::net_samples::station;
using eos::checks::net_samples::token;
using eos::game::Command;
using eos::model::Station;
using eos::net::Bytes;
using eos::net::kNoStation;
using eos::net::Message;
using eos::net::Move;

int messages = 0;
int moves = 0;

// Each message: its type, its content, decoded, and encoded again to the same bytes.
void checkMessage(const Message &message) {
  const std::uint8_t type = static_cast<std::uint8_t>(eos::net::typeOf(message));
  const Bytes content = eos::net::encode(message);
  const auto decoded = eos::net::decode(type, content);
  EOS_REQUIRE(decoded.has_value());
  EOS_REQUIRE(eos::net::typeOf(*decoded) == eos::net::typeOf(message));
  EOS_REQUIRE(eos::net::encode(*decoded) == content);
  ++messages;
}

void checkMoves(const std::vector<Move> &allMoves) {
  for (const Move &move : allMoves) {
    eos::net::Writer out;
    eos::net::writeMove(out, move);
    eos::net::Reader in(out.bytes());
    const auto back = eos::net::readMove(in);
    EOS_REQUIRE(back.has_value());
    EOS_REQUIRE(in.complete());
    eos::net::Writer again;
    eos::net::writeMove(again, *back);
    EOS_REQUIRE(again.bytes() == out.bytes());
    ++moves;
  }
  // Spot checks: the fields come back as sent.
  eos::net::Writer out;
  eos::net::writeMove(out, allMoves[0]);
  eos::net::Reader in(out.bytes());
  const auto place = eos::net::readMove(in);
  EOS_REQUIRE(place && in.complete());
  const auto *p = std::get_if<eos::game::PlaceModule>(&place->command);
  EOS_REQUIRE(p != nullptr);
  EOS_REQUIRE(place->station == 34 && p->row == 11 && p->module == 39 && p->fromReadyStock);
  EOS_REQUIRE(p->rotation == eos::game::construction::Rotation::kThreeQuarter);
}

template <typename C>
auto playerOf(const C &c, int) -> decltype(static_cast<std::size_t>(c.player)) {
  return static_cast<std::size_t>(c.player);
}
template <typename C>
std::size_t playerOf(const C &, long) {
  return 99;
}

void checkStations() {
  // State A holds seat 1's slot 2 at index 2 and seat 2's slot 1 at index 1; B holds the same
  // stations in the reverse order.
  const std::vector<Station> order = {station(0, 0), station(2, 1), station(1, 2)};
  const std::vector<Station> reversed = {station(1, 2), station(2, 1), station(0, 0)};
  const auto a = stateWith(order);
  const auto b = stateWith(reversed);

  // The station at index 2 of A is seat 1's slot 2 (id 34); in B that id is at index 0.
  eos::game::PlaceModule place;
  place.station = 2;
  place.row = 1;
  place.column = 2;
  place.module = 3;
  const auto move = eos::net::moveOf(place, a);
  EOS_REQUIRE(move.has_value());
  EOS_REQUIRE(move->station == 34);
  eos::game::PlaceModule outside;
  outside.station = 3;
  EOS_REQUIRE(!eos::net::moveOf(outside, a).has_value());

  // Setup and the next quarter are never sent.
  EOS_REQUIRE(!eos::net::moveOf(eos::game::SetupGame{}, a).has_value());
  EOS_REQUIRE(!eos::net::moveOf(eos::game::NextQuarter{}, a).has_value());
  const auto open = eos::net::moveOf(eos::game::OpenShuttles{1}, a);
  EOS_REQUIRE(open.has_value() && open->station == kNoStation);

  // The same move in B is the same station, at its index in B, for the seat given.
  const auto inB = eos::net::commandOf(*move, b, 1);
  EOS_REQUIRE(inB.has_value());
  const auto *pb = std::get_if<eos::game::PlaceModule>(&*inB);
  EOS_REQUIRE(pb != nullptr && pb->station == 0 && pb->player == 1);
  EOS_REQUIRE(pb->row == 1 && pb->column == 2 && pb->module == 3);

  // The station of seat 1 (id 34) is at index 0 in B and index 2 in A.
  Move seatOne = *move;
  seatOne.station = 34;
  const auto inA = eos::net::commandOf(seatOne, a, 1);
  const auto inBOne = eos::net::commandOf(seatOne, b, 1);
  EOS_REQUIRE(inA && inBOne);
  EOS_REQUIRE(std::get<eos::game::PlaceModule>(*inA).station == 2);
  EOS_REQUIRE(std::get<eos::game::PlaceModule>(*inBOne).station == 0);

  // A foreign station (seat 1's, sent by seat 2) and a missing one give nothing.
  EOS_REQUIRE(!eos::net::commandOf(seatOne, a, 2).has_value());
  Move missing = *move;
  missing.station = 99; // seat 3, slot 3: not in either state
  EOS_REQUIRE(!eos::net::commandOf(missing, a, 3).has_value());
  EOS_REQUIRE(!eos::net::commandOf(missing, b, 3).has_value());

  // Setup and the next quarter give nothing, whatever the move says.
  Move setup;
  setup.command = eos::game::SetupGame{};
  EOS_REQUIRE(!eos::net::commandOf(setup, a, 0).has_value());
}

// Every move that the state accepts is set to the seat given, and a station-less command takes it
// too.
void checkPlayerSet(const std::vector<Move> &allMoves) {
  const auto s = stateWith({station(1, 2)});
  for (const Move &move : allMoves) {
    for (std::size_t seat = 0; seat < 4; ++seat) {
      const auto command = eos::net::commandOf(move, s, seat);
      const bool stationMove = move.station != kNoStation;
      if (!command) {
        EOS_REQUIRE(stationMove && seat != 1);
        continue;
      }
      const std::size_t player = std::visit([](const auto &c) { return playerOf(c, 0); }, *command);
      EOS_REQUIRE(player == seat);
    }
  }
}

void checkHello() {
  eos::net::Hello hello;
  hello.header.magic = eos::net::kMagic;
  hello.header.protocol = eos::net::kProtocol;
  hello.header.version = "0.1";
  hello.header.fingerprint = {9, 9, 9, 9, 9, 9, 9, 9};
  hello.code = "";
  hello.name = "Ann";
  hello.token = token(0);
  const Bytes content = eos::net::encode(Message{hello});
  // The header reads with the rest unjudged: a version other than ours is read through.
  const auto header = eos::net::decodeHelloHeader(content);
  EOS_REQUIRE(header.has_value());
  EOS_REQUIRE(header->version == "0.1" && header->protocol == eos::net::kProtocol);
  EOS_REQUIRE(header->fingerprint == eos::net::Fingerprint({9, 9, 9, 9, 9, 9, 9, 9}));
  // A Hello of another protocol or magic is not a Hello of ours.
  Bytes wrongMagic = content;
  wrongMagic[0] = 'X';
  EOS_REQUIRE(!eos::net::decode(1, wrongMagic).has_value());
  // A name of 19 characters is refused.
  hello.name = std::string(19, 'n');
  EOS_REQUIRE(!eos::net::decode(1, eos::net::encode(Message{hello})).has_value());
}

} // namespace

int main() {
  const std::vector<Move> allMoves = sampleMoves();
  const std::vector<Message> allMessages = sampleMessages(allMoves);
  for (const Message &message : allMessages)
    checkMessage(message);
  checkMoves(allMoves);
  checkStations();
  checkPlayerSet(allMoves);
  checkHello();
  std::printf(
      "messages survive encode and decode: %d messages, %d moves of 20 codes\n", messages, moves);
  std::printf(
      "moveOf and commandOf: stations by id across two orders, foreign and missing refused\n");
  return 0;
}
