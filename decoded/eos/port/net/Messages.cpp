#include "Messages.hpp"

#include <type_traits>
#include <utility>

#include "wire/Limits.hpp"

namespace eos::net {

namespace {

// The header fields, from a reader that may hold more.
HelloHeader readHeader(Reader &in) {
  HelloHeader header;
  header.magic = in.raw<4>();
  header.protocol = in.u16();
  header.version = in.text(0, 255);
  header.fingerprint = in.raw<8>();
  return header;
}

void writeHeader(Writer &out, const HelloHeader &header) {
  out.raw(header.magic);
  out.u16(header.protocol);
  out.text(header.version);
  out.raw(header.fingerprint);
}

void writeSeat(Writer &out, const SeatInfo &seat) {
  out.u8(static_cast<std::uint8_t>(seat.kind));
  out.u8(static_cast<std::uint8_t>(seat.level));
  out.u8(static_cast<std::uint8_t>(seat.colour));
  out.text(seat.name);
  out.u8(static_cast<std::uint8_t>(seat.presence));
  out.u8(static_cast<std::uint8_t>(seat.progress));
}

// A value of an enum that has `count` values, from a byte; any other value fails the reader.
template <typename E>
E enumBelow(Reader &in, std::uint8_t count) {
  const std::uint8_t value = in.u8();
  if (value >= count)
    in.fail();
  return static_cast<E>(value);
}

SeatInfo readSeat(Reader &in) {
  SeatInfo seat;
  seat.kind = enumBelow<game::PlayerKind>(in, 3);
  seat.level = enumBelow<game::ComputerLevel>(in, 5);
  seat.colour = enumBelow<game::PlayerColor>(in, 4);
  seat.name = in.text(0, 255);
  seat.presence = enumBelow<Presence>(in, 3);
  seat.progress = enumBelow<SeatProgress>(in, 4);
  return seat;
}

// The message of a type and its content; a reader that fails gives empty.
std::optional<Message> readMessage(MessageType type, Reader &in) {
  switch (type) {
  case MessageType::kHello: {
    Hello hello;
    hello.header = readHeader(in);
    if (hello.header.magic != kMagic || hello.header.protocol != kProtocol)
      in.fail();
    hello.code = in.text(0, 255);
    hello.name = in.text(1, 18);
    hello.token = in.raw<16>();
    return hello;
  }
  case MessageType::kCommand: {
    Command command;
    command.epoch = in.u32();
    command.number = in.u32();
    if (command.number == 0)
      in.fail();
    auto move = readMove(in);
    if (!move)
      return std::nullopt;
    command.move = std::move(*move);
    return command;
  }
  case MessageType::kEndQuarter: {
    EndQuarter end;
    end.epoch = in.u32();
    end.count = in.u32();
    end.crc = in.u32();
    return end;
  }
  case MessageType::kTakeBack: {
    TakeBack take;
    take.epoch = in.u32();
    return take;
  }
  case MessageType::kPing:
    return Ping{in.u32()};
  case MessageType::kPong:
    return Pong{in.u32()};
  case MessageType::kLeave:
    return Leave{};
  case MessageType::kRefused:
    return Refused{in.text(0, 255)};
  case MessageType::kWelcome: {
    Welcome welcome;
    welcome.seat = in.u8();
    if (welcome.seat >= 4)
      in.fail();
    welcome.token = in.raw<16>();
    welcome.gameId = in.raw<8>();
    return welcome;
  }
  case MessageType::kRoster: {
    Roster roster;
    roster.phase = enumBelow<RosterPhase>(in, 3);
    roster.quarter = in.u8();
    for (SeatInfo &seat : roster.seats)
      seat = readSeat(in);
    roster.secondsLeft = in.u16();
    roster.mission = in.u8();
    if (roster.mission >= 7)
      in.fail();
    roster.difficulty = enumBelow<state::MissionDifficulty>(in, 3);
    roster.rules = in.u8();
    return roster;
  }
  case MessageType::kTurnStart: {
    TurnStart turn;
    turn.epoch = in.u32();
    turn.why = enumBelow<TurnWhy>(in, 4);
    turn.state = in.blob(in.remaining());
    turn.ended = in.boolean();
    const std::size_t count = in.u16();
    // A seat has at most this many moves in a quarter, and a move takes at least one byte.
    if (count > limits::kMovesPerQuarter || count > in.remaining())
      in.fail();
    for (std::size_t i = 0; in.ok() && i < count; ++i) {
      auto move = readMove(in);
      if (!move)
        return std::nullopt;
      turn.moves.push_back(std::move(*move));
    }
    return turn;
  }
  case MessageType::kMoveRefused: {
    MoveRefused refused;
    refused.epoch = in.u32();
    refused.number = in.u32();
    refused.text = in.text(0, 255);
    return refused;
  }
  case MessageType::kBye:
    return Bye{in.text(0, 255)};
  }
  in.fail();
  return std::nullopt;
}

// Writes the content of one message.
struct Writing {
  Writer &out;

  void operator()(const Hello &m) const {
    writeHeader(out, m.header);
    out.text(m.code);
    out.text(m.name);
    out.raw(m.token);
  }
  void operator()(const Command &m) const {
    out.u32(m.epoch);
    out.u32(m.number);
    writeMove(out, m.move);
  }
  void operator()(const EndQuarter &m) const {
    out.u32(m.epoch);
    out.u32(m.count);
    out.u32(m.crc);
  }
  void operator()(const TakeBack &m) const {
    out.u32(m.epoch);
  }
  void operator()(const Ping &m) const {
    out.u32(m.value);
  }
  void operator()(const Pong &m) const {
    out.u32(m.value);
  }
  void operator()(const Leave &) const {}
  void operator()(const Refused &m) const {
    out.text(m.text);
  }
  void operator()(const Welcome &m) const {
    out.u8(m.seat);
    out.raw(m.token);
    out.raw(m.gameId);
  }
  void operator()(const Roster &m) const {
    out.u8(static_cast<std::uint8_t>(m.phase));
    out.u8(m.quarter);
    for (const SeatInfo &seat : m.seats)
      writeSeat(out, seat);
    out.u16(m.secondsLeft);
    out.u8(m.mission);
    out.u8(static_cast<std::uint8_t>(m.difficulty));
    out.u8(m.rules);
  }
  void operator()(const TurnStart &m) const {
    out.u32(m.epoch);
    out.u8(static_cast<std::uint8_t>(m.why));
    out.blob(m.state);
    out.boolean(m.ended);
    out.u16(static_cast<std::uint16_t>(m.moves.size()));
    for (const Move &move : m.moves)
      writeMove(out, move);
  }
  void operator()(const MoveRefused &m) const {
    out.u32(m.epoch);
    out.u32(m.number);
    out.text(m.text);
  }
  void operator()(const Bye &m) const {
    out.text(m.text);
  }
};

MessageType typeFor(const Message &message) {
  switch (message.index()) {
  case 0:
    return MessageType::kHello;
  case 1:
    return MessageType::kCommand;
  case 2:
    return MessageType::kEndQuarter;
  case 3:
    return MessageType::kTakeBack;
  case 4:
    return MessageType::kPing;
  case 5:
    return MessageType::kPong;
  case 6:
    return MessageType::kLeave;
  case 7:
    return MessageType::kRefused;
  case 8:
    return MessageType::kWelcome;
  case 9:
    return MessageType::kRoster;
  case 10:
    return MessageType::kTurnStart;
  case 11:
    return MessageType::kMoveRefused;
  default:
    return MessageType::kBye;
  }
}

} // namespace

MessageType typeOf(const Message &message) {
  return typeFor(message);
}

Bytes encode(const Message &message) {
  Writer out;
  std::visit(Writing{out}, message);
  return out.take();
}

std::optional<Message> decode(std::uint8_t type, const Bytes &content) {
  // Only the types of protocol 1 that the host or a client takes: 32 to 79 are reserved.
  const std::uint8_t known[] = {1, 2, 3, 4, 5, 6, 7, 16, 17, 18, 19, 20, 21};
  bool isKnown = false;
  for (std::uint8_t value : known)
    isKnown = isKnown || value == type;
  if (!isKnown)
    return std::nullopt;
  Reader in(content);
  std::optional<Message> message = readMessage(static_cast<MessageType>(type), in);
  if (!message || !in.complete())
    return std::nullopt;
  return message;
}

std::optional<HelloHeader> decodeHelloHeader(const Bytes &content) {
  Reader in(content);
  HelloHeader header = readHeader(in);
  if (!in.ok())
    return std::nullopt;
  return header;
}

} // namespace eos::net
