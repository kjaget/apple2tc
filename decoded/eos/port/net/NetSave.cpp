#include "NetSave.hpp"

#include <algorithm>
#include <cstddef>

#include "../game/Controller.hpp"
#include "SeatView.hpp"
#include "wire/Limits.hpp"

namespace eos::net {

namespace {

constexpr std::size_t kNameLength = 18;

// A state of a network game that has started.
bool loadGame(game::Controller &controller, const state::Blob &blob) {
  if (!controller.load(blob))
    return false;
  const auto phase = controller.game().phase();
  if (phase != game::Phase::kPlayerTurn && phase != game::Phase::kMissionEnd)
    return false;
  const auto &play = controller.game().state().play;
  // What the Roster carries must be what a client can read.
  for (std::size_t p = 0; p < play.kinds.size(); ++p) {
    if (play.kinds[p] >= 3 || play.levels[p] >= 5 || play.colors[p] >= 4)
      return false;
  }
  return play.rebalanced && play.own_technology_spread && play.mission < 7 &&
      static_cast<unsigned>(play.difficulty) < 3;
}

// Whether the seats and their moves fit the two states.
bool consistent(const NetSave &save) {
  game::Controller start;
  game::Controller restart;
  if (!loadGame(start, save.start) || !loadGame(restart, save.restart))
    return false;
  const auto &play = start.game().state().play;
  if (play.kinds != restart.game().state().play.kinds)
    return false;
  bool host = true; // the first Human slot
  for (std::size_t p = 0; p < save.seats.size(); ++p) {
    const NetSaveSeat &seat = save.seats[p];
    if (play.kinds[p] != static_cast<std::uint8_t>(game::PlayerKind::kHuman)) {
      if (seat.token != Token{} || !seat.name.empty() || seat.ended || seat.standIn ||
          !seat.moves.empty())
        return false;
      continue;
    }
    if (seat.name.empty() || (host && seat.standIn))
      return false;
    host = false;
    for (std::size_t q = 0; q < p; ++q) {
      if (seat.token != Token{} && seat.token == save.seats[q].token)
        return false;
    }
    if (seat.moves.empty())
      continue;
    const auto view = state::save(seatView(start.game().state(), p));
    game::Controller copy;
    if (!view || !copy.load(view.blob))
      return false;
    for (const Move &move : seat.moves) {
      const auto command = commandOf(move, copy.game().state(), p);
      if (!command || !copy.process(*command))
        return false;
    }
  }
  return !host; // somebody is Human
}

} // namespace

Bytes writeNetSave(const NetSave &save) {
  Writer out;
  out.raw(kMagic);
  out.u16(kNetSaveFormat);
  out.raw(save.gameId);
  out.u8(save.timerMinutes);
  out.u32(save.quartersSettled);
  for (const NetSaveSeat &seat : save.seats) {
    out.raw(seat.token);
    out.text(seat.name);
    out.boolean(seat.ended);
    out.boolean(seat.standIn);
  }
  out.blob(save.start);
  out.blob(save.restart);
  for (const NetSaveSeat &seat : save.seats) {
    out.u16(static_cast<std::uint16_t>(seat.moves.size()));
    for (const Move &move : seat.moves)
      writeMove(out, move);
  }
  return out.take();
}

std::optional<NetSave> readNetSave(const Bytes &file) {
  Reader in(file);
  if (in.raw<4>() != kMagic || in.u16() != kNetSaveFormat)
    return std::nullopt;
  NetSave save;
  save.gameId = in.raw<8>();
  save.timerMinutes = in.u8();
  save.quartersSettled = in.u32();
  for (NetSaveSeat &seat : save.seats) {
    seat.token = in.raw<16>();
    seat.name = in.text(0, kNameLength);
    seat.ended = in.boolean();
    seat.standIn = in.boolean();
  }
  save.start = in.blob(limits::kHostFrame);
  save.restart = in.blob(limits::kHostFrame);
  for (NetSaveSeat &seat : save.seats) {
    const std::size_t count = in.u16();
    // A move takes at least one byte.
    if (count > limits::kMovesPerQuarter || count > in.remaining())
      in.fail();
    for (std::size_t i = 0; in.ok() && i < count; ++i) {
      auto move = readMove(in);
      if (!move)
        return std::nullopt;
      seat.moves.push_back(std::move(*move));
    }
  }
  if (!in.complete() || !consistent(save))
    return std::nullopt;
  return save;
}

} // namespace eos::net
