#include "ClientSession.hpp"

#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "SeatView.hpp"
#include "wire/Limits.hpp"

namespace eos::net {

namespace {

template <typename C, typename = void>
struct HasPlayer : std::false_type {};
template <typename C>
struct HasPlayer<C, std::void_t<decltype(std::declval<C &>().player)>> : std::true_type {};

// Whether the command is for another player than `seat`.
bool forAnother(const game::Command &command, std::size_t seat) {
  return std::visit(
      [seat](const auto &value) {
        if constexpr (HasPlayer<std::decay_t<decltype(value)>>::value)
          return value.player != seat;
        else
          return false;
      },
      command);
}

} // namespace

ClientSession::ClientSession(
    Link &link,
    std::string code,
    std::string name,
    BuildInfo build,
    Token token)
    : link_(link),
      code_(std::move(code)),
      name_(std::move(name)),
      build_(std::move(build)),
      token_(token) {}

void ClientSession::tick(std::uint64_t nowMs) {
  now_ = nowMs;
  std::vector<LinkEvent> events;
  link_.poll(events);
  for (const LinkEvent &event : events) {
    if (status_ == Status::kClosed)
      return;
    switch (event.kind) {
    case LinkEvent::Kind::kOpened: {
      connection_ = event.id;
      heard_ = pinged_ = now_;
      Hello hello;
      hello.header = {kMagic, kProtocol, build_.version, build_.fingerprint};
      hello.code = wireText(code_);
      hello.name = wireText(name_);
      hello.token = token_;
      send(hello);
      break;
    }
    case LinkEvent::Kind::kFrame:
      heard_ = now_;
      received(event.frame);
      break;
    case LinkEvent::Kind::kClosed:
      status_ = Status::kClosed;
      closed_text_ = "The connection to the host is lost.";
      break;
    }
  }
  if (status_ == Status::kClosed || !connection_)
    return;
  if (now_ >= heard_ + limits::kSilentMs) {
    close("The host does not answer.");
  } else if (status_ == Status::kJoined && now_ >= pinged_ + limits::kPingMs) {
    pinged_ = now_;
    send(Ping{static_cast<std::uint32_t>(now_)});
  }
}

void ClientSession::received(const Bytes &whole) {
  const auto frame = unframe(whole, limits::kHostFrame);
  const auto message = frame ? decode(frame->type, frame->content) : std::nullopt;
  if (!message) {
    close("The host sent a message that could not be read.");
    return;
  }
  if (const auto *refused = std::get_if<Refused>(&*message)) {
    close(refused->text);
  } else if (const auto *bye = std::get_if<Bye>(&*message)) {
    close(bye->text);
  } else if (const auto *welcome = std::get_if<Welcome>(&*message)) {
    status_ = Status::kJoined;
    seat_ = welcome->seat;
    token_ = welcome->token;
    game_id_ = welcome->gameId;
  } else if (const auto *ping = std::get_if<Ping>(&*message)) {
    send(Pong{ping->value});
  } else if (std::holds_alternative<Pong>(*message)) {
    // Heard: nothing more.
  } else if (status_ != Status::kJoined) {
    close("The host sent a message that could not be read.");
  } else if (const auto *roster = std::get_if<Roster>(&*message)) {
    roster_ = *roster;
  } else if (const auto *turn = std::get_if<TurnStart>(&*message)) {
    startTurn(*turn);
  } else if (const auto *move = std::get_if<MoveRefused>(&*message)) {
    refusal_ = move->text;
  } else {
    close("The host sent a message that could not be read.");
  }
}

void ClientSession::startTurn(const TurnStart &turn) {
  app::GameSession next;
  if (!next.load(turn.state).accepted) {
    close("The host sent a state that could not be read.");
    return;
  }
  for (const Move &move : turn.moves) {
    const auto command = commandOf(move, next.game().state(), seat_);
    // The host accepted each of these on the same state.
    if (!command || !next.apply(app::Intent{*command}).accepted) {
      close("The host sent a move that could not be played.");
      return;
    }
  }
  copy_ = std::move(next);
  has_turn_ = true;
  ended_ = turn.ended;
  epoch_ = turn.epoch;
  number_ = 0;
  moves_ = static_cast<std::uint32_t>(turn.moves.size());
  new_turn_ = turn.why;
}

app::Outcome ClientSession::apply(const game::Command &command) {
  if (status_ != Status::kJoined || !has_turn_)
    return {false, "The game has not started.", app::IntentKind::kCommand};
  if (ended_)
    return {false, "You have ended the quarter.", app::IntentKind::kCommand};
  if (moves_ >= limits::kMovesPerQuarter)
    return {false, "Too many moves this quarter.", app::IntentKind::kCommand};
  if (forAnother(command, seat_))
    return {false, game::kNotYourTurnStatus, app::IntentKind::kCommand};
  const auto move = moveOf(command, copy_.game().state());
  const auto bound = move ? commandOf(*move, copy_.game().state(), seat_) : std::nullopt;
  if (!bound) {
    // Nothing to send; the game on a throwaway copy says why.
    auto trial = copy_.controller();
    const auto check = trial.process(command);
    return {false, check ? game::kRefusedText : check.reason, app::IntentKind::kCommand};
  }
  auto outcome = copy_.apply(app::Intent{*bound});
  if (outcome.accepted) {
    ++moves_;
    send(Command{epoch_, ++number_, *move});
  }
  return outcome;
}

bool ClientSession::endQuarter() {
  if (status_ != Status::kJoined || !has_turn_ || ended_ ||
      copy_.game().phase() != game::Phase::kPlayerTurn)
    return false;
  const auto saved = copy_.save();
  if (!saved)
    return false;
  ended_ = true;
  send(EndQuarter{epoch_, moves_, crc32(saved.blob)});
  return true;
}

bool ClientSession::takeBack() {
  if (status_ != Status::kJoined || !ended_)
    return false;
  ended_ = false;
  send(TakeBack{epoch_});
  return true;
}

void ClientSession::leave() {
  if (status_ == Status::kClosed)
    return;
  send(Leave{});
  close("");
}

std::optional<TurnWhy> ClientSession::takeTurnStart() {
  return std::exchange(new_turn_, std::nullopt);
}

std::optional<std::string> ClientSession::takeRefusal() {
  return std::exchange(refusal_, std::nullopt);
}

void ClientSession::send(const Message &message) {
  if (connection_)
    sendMessage(link_, *connection_, message);
}

void ClientSession::close(const std::string &text) {
  status_ = Status::kClosed;
  closed_text_ = text;
  if (connection_)
    link_.close(*connection_);
}

} // namespace eos::net
