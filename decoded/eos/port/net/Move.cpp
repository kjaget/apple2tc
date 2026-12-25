#include "Move.hpp"

#include <type_traits>
#include <utility>
#include <variant>

#include "../game/GameConstants.hpp"
#include "../model/RecordTypes.hpp"

namespace eos::net {

namespace {

// Whether a command has a station (its index) and a player (the seat that sends it).
template <typename C, typename = void>
struct HasStation : std::false_type {};
template <typename C>
struct HasStation<C, std::void_t<decltype(std::declval<C &>().station)>> : std::true_type {};

template <typename C, typename = void>
struct HasPlayer : std::false_type {};
template <typename C>
struct HasPlayer<C, std::void_t<decltype(std::declval<C &>().player)>> : std::true_type {};

template <typename C>
constexpr bool isSetupOrNext =
    std::is_same<C, game::SetupGame>::value || std::is_same<C, game::NextQuarter>::value;

// The index of the station with this id that belongs to the seat.
std::optional<std::size_t>
stationIndex(const state::GameState &state, std::uint16_t id, std::size_t player) {
  if (id == kNoStation || id / game::constants::kStationSlotsPerPlayer != player)
    return std::nullopt;
  for (std::size_t i = 0; i < state.stations.size(); ++i) {
    if (state.stations[i].id.value() == id)
      return i;
  }
  return std::nullopt;
}

// Writes the code and the fields of one command. Station-less commands ignore move.station.
struct Writing {
  Writer &out;
  std::uint16_t station;

  void begin(std::uint8_t code) const {
    out.u8(code);
  }
  void withStation(std::uint8_t code) const {
    begin(code);
    out.u16(station);
  }

  void operator()(const game::SetupGame &) const {
    begin(0);
  }
  void operator()(const game::NextQuarter &) const {
    begin(0);
  }
  void operator()(const game::PlaceModule &c) const {
    withStation(1);
    out.u8(static_cast<std::uint8_t>(c.row));
    out.u8(static_cast<std::uint8_t>(c.column));
    out.u8(static_cast<std::uint8_t>(c.module));
    out.u8(static_cast<std::uint8_t>(c.rotation));
    out.u8(static_cast<std::uint8_t>(c.use));
    out.boolean(c.fromReadyStock);
  }
  void operator()(const game::ChangeUse &c) const {
    withStation(2);
    out.u8(static_cast<std::uint8_t>(c.cell));
    out.u8(static_cast<std::uint8_t>(c.use));
    out.boolean(c.allOfType);
  }
  void operator()(const game::Bank &c) const {
    begin(3);
    out.u8(static_cast<std::uint8_t>(c.operation));
    out.u32(c.amount.ticks());
  }
  void operator()(const game::TradeCash &c) const {
    begin(4);
    out.u8(static_cast<std::uint8_t>(c.recipient));
    out.u32(c.amount.ticks());
  }
  void operator()(const game::TradeModule &c) const {
    begin(5);
    out.u8(static_cast<std::uint8_t>(c.recipient));
    out.u8(static_cast<std::uint8_t>(c.module));
  }
  void operator()(const game::TradeTechnology &c) const {
    begin(6);
    out.u8(static_cast<std::uint8_t>(c.recipient));
    out.u8(static_cast<std::uint8_t>(c.technology));
  }
  void operator()(const game::LaunchProbe &c) const {
    begin(7);
    out.u8(static_cast<std::uint8_t>(c.planet));
    out.u8(static_cast<std::uint8_t>(c.body));
  }
  void operator()(const game::LoadShuttle &c) const {
    begin(8);
    out.u16(static_cast<std::uint16_t>(c.flight));
    out.u8(static_cast<std::uint8_t>(c.module));
  }
  void operator()(const game::SetCharge &c) const {
    begin(9);
    out.u8(static_cast<std::uint8_t>(c.module));
    out.boolean(c.increase);
    out.u32(c.amount.ticks());
  }
  void operator()(const game::SetResearchGoal &c) const {
    begin(10);
    out.u8(static_cast<std::uint8_t>(c.module));
    out.u8(c.goal);
  }
  void operator()(const game::NewStation &c) const {
    begin(11);
    out.u8(static_cast<std::uint8_t>(c.planet));
    out.u8(static_cast<std::uint8_t>(c.body));
    out.u8(c.classCode);
  }
  void operator()(const game::ShiftStation &c) const {
    withStation(12);
    out.u8(static_cast<std::uint8_t>(c.direction));
  }
  void operator()(const game::Advertise &c) const {
    begin(13);
    out.u8(static_cast<std::uint8_t>(c.activity));
    out.u8(static_cast<std::uint8_t>(c.kind));
  }
  void operator()(const game::OpenShuttles &) const {
    begin(14);
  }
  void operator()(const game::ChooseClass &c) const {
    withStation(15);
    out.u8(c.classCode);
  }
  void operator()(const game::Deliver &c) const {
    withStation(16);
    out.u8(static_cast<std::uint8_t>(c.module));
    out.boolean(c.fromReadyStock);
  }
  void operator()(const game::DeliverPlaced &c) const {
    withStation(17);
    out.u8(static_cast<std::uint8_t>(c.cell));
    out.boolean(c.allOfType);
  }
  void operator()(const game::MoveStation &c) const {
    withStation(18);
    out.u8(c.location);
    out.u8(c.planet);
  }
  void operator()(const game::RenameStation &c) const {
    withStation(19);
    out.text(c.name);
  }
  void operator()(const game::LaunchCargoliner &c) const {
    withStation(20);
    out.u8(static_cast<std::uint8_t>(c.planet));
    out.u8(static_cast<std::uint8_t>(c.body));
  }
};

} // namespace

std::optional<Move> moveOf(const game::Command &command, const state::GameState &state) {
  Move move;
  move.command = command;
  const bool sendable = std::visit(
      [&](const auto &c) {
        using C = std::decay_t<decltype(c)>;
        if constexpr (isSetupOrNext<C>)
          return false;
        else if constexpr (HasStation<C>::value) {
          const std::size_t index = c.station;
          if (index >= state.stations.size())
            return false;
          move.station = state.stations[index].id.value();
          return true;
        } else {
          return true;
        }
      },
      command);
  if (!sendable)
    return std::nullopt;

  // The wire form decides: a move that the decoder would refuse is no move.
  Writer out;
  writeMove(out, move);
  Reader in(out.bytes());
  std::optional<Move> decoded = readMove(in);
  if (!decoded || !in.complete())
    return std::nullopt;
  return decoded;
}

std::optional<game::Command>
commandOf(const Move &move, const state::GameState &state, std::size_t player) {
  game::Command command = move.command;
  const bool bound = std::visit(
      [&](auto &c) {
        using C = std::decay_t<decltype(c)>;
        if constexpr (isSetupOrNext<C>)
          return false;
        else {
          if constexpr (HasPlayer<C>::value)
            c.player = player;
          if constexpr (HasStation<C>::value) {
            const auto index = stationIndex(state, move.station, player);
            if (!index)
              return false;
            c.station = *index;
          }
          return true;
        }
      },
      command);
  if (!bound)
    return std::nullopt;
  return command;
}

void writeMove(Writer &out, const Move &move) {
  std::visit(Writing{out, move.station}, move.command);
}

std::optional<Move> readMove(Reader &in) {
  Move move;
  const std::uint8_t code = in.u8();
  // A field below `limit`; any other value fails the reader.
  auto below = [&in](std::size_t limit) -> std::size_t {
    const std::uint8_t value = in.u8();
    if (value >= limit)
      in.fail();
    return value;
  };
  auto station = [&in, &move]() { move.station = in.u16(); };
  auto amount = [&in]() {
    const std::uint32_t ticks = in.u32();
    if (ticks == 0)
      in.fail();
    return model::Megacredits::from_ticks_unchecked(ticks);
  };

  switch (code) {
  case 1: {
    game::PlaceModule c;
    station();
    c.row = below(12);
    c.column = below(12);
    c.module = below(40);
    c.rotation = static_cast<game::construction::Rotation>(below(4));
    c.use = static_cast<game::construction::UseState>(below(3));
    c.fromReadyStock = in.boolean();
    move.command = c;
    break;
  }
  case 2: {
    game::ChangeUse c;
    station();
    c.cell = below(144);
    c.use = static_cast<game::construction::UseState>(below(3));
    c.allOfType = in.boolean();
    move.command = c;
    break;
  }
  case 3: {
    game::Bank c;
    c.operation = static_cast<game::finance::BankOperation>(below(4));
    c.amount = amount();
    move.command = c;
    break;
  }
  case 4: {
    game::TradeCash c;
    c.recipient = below(4);
    c.amount = amount();
    move.command = c;
    break;
  }
  case 5: {
    game::TradeModule c;
    c.recipient = below(4);
    c.module = below(40);
    move.command = c;
    break;
  }
  case 6: {
    game::TradeTechnology c;
    c.recipient = below(4);
    c.technology = below(16);
    move.command = c;
    break;
  }
  case 7: {
    game::LaunchProbe c;
    c.planet = below(9);
    c.body = below(14);
    move.command = c;
    break;
  }
  case 8: {
    game::LoadShuttle c;
    const std::uint16_t flight = in.u16();
    if (flight >= 4096)
      in.fail();
    c.flight = flight;
    c.module = below(40);
    move.command = c;
    break;
  }
  case 9: {
    game::SetCharge c;
    c.module = below(40);
    c.increase = in.boolean();
    c.amount = amount();
    move.command = c;
    break;
  }
  case 10: {
    game::SetResearchGoal c;
    c.module = below(40);
    c.goal = static_cast<std::uint8_t>(below(2));
    move.command = c;
    break;
  }
  case 11: {
    game::NewStation c;
    c.planet = below(9);
    c.body = below(14);
    c.classCode = in.u8();
    move.command = c;
    break;
  }
  case 12: {
    game::ShiftStation c;
    station();
    c.direction = static_cast<game::ShiftStation::Direction>(below(4));
    move.command = c;
    break;
  }
  case 13: {
    game::Advertise c;
    c.activity = below(16);
    c.kind = below(7);
    move.command = c;
    break;
  }
  case 14:
    move.command = game::OpenShuttles{};
    break;
  case 15: {
    game::ChooseClass c;
    station();
    c.classCode = in.u8();
    move.command = c;
    break;
  }
  case 16: {
    game::Deliver c;
    station();
    c.module = below(40);
    c.fromReadyStock = in.boolean();
    move.command = c;
    break;
  }
  case 17: {
    game::DeliverPlaced c;
    station();
    c.cell = below(144);
    c.allOfType = in.boolean();
    move.command = c;
    break;
  }
  case 18: {
    game::MoveStation c;
    station();
    c.location = static_cast<std::uint8_t>(below(14));
    c.planet = in.u8();
    if (c.planet != game::MoveStation::kSamePlanet && c.planet >= 9)
      in.fail();
    move.command = c;
    break;
  }
  case 19: {
    game::RenameStation c;
    station();
    c.name = in.text(1, model::Station::kNameMax);
    move.command = c;
    break;
  }
  case 20: {
    game::LaunchCargoliner c;
    station();
    c.planet = below(9);
    c.body = below(14);
    move.command = c;
    break;
  }
  default:
    in.fail();
    break;
  }

  if (!in.ok())
    return std::nullopt;
  return move;
}

} // namespace eos::net
