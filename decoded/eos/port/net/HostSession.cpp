#include "HostSession.hpp"

#include <algorithm>
#include <cctype>
#include <utility>
#include <variant>

#include "SeatView.hpp"

namespace eos::net {

namespace {

constexpr char kAlphabet[] = "ABCDEFGHJKMNPQRSTUVWXYZ23456789";
constexpr std::size_t kAlphabetSize = sizeof(kAlphabet) - 1;
constexpr std::size_t kCodeLength = 6;
constexpr std::uint16_t kNoTimer = 0xFFFF;

std::string drawCode(const RandomBytes &random) {
  // Bytes from the last, incomplete run of the alphabet are drawn again, so no letter is likelier.
  constexpr unsigned kBound = 256 - 256 % kAlphabetSize;
  std::string code;
  while (code.size() < kCodeLength) {
    std::uint8_t byte{};
    random(&byte, 1);
    if (byte < kBound)
      code.push_back(kAlphabet[byte % kAlphabetSize]);
  }
  return code;
}

std::string buildName(const BuildInfo &build) {
  constexpr char kHex[] = "0123456789abcdef";
  std::string version = build.version.substr(0, 32);
  std::string hex;
  for (std::size_t i = 0; i < 4; ++i) {
    hex.push_back(kHex[build.fingerprint[i] >> 4U]);
    hex.push_back(kHex[build.fingerprint[i] & 0x0FU]);
  }
  return "version " + version + " (build " + hex + ")";
}

std::uint8_t ruleBits(const game::SetupGame &setup) {
  return static_cast<std::uint8_t>(
      (setup.shuttles ? 1U : 0U) | (setup.sponsors ? 2U : 0U) | (setup.ads ? 4U : 0U));
}

} // namespace

HostSession::HostSession(
    const game::SetupGame &setup,
    RandomBytes random,
    Link &hostLink,
    const std::vector<Link *> &others,
    BuildInfo build)
    : setup_(setup), random_(std::move(random)), build_(std::move(build)) {
  setup_.rebalanced = true;
  setup_.ownTechnologySpread = true;
  links_.push_back(&hostLink);
  links_.insert(links_.end(), others.begin(), others.end());
  code_ = drawCode(random_);
  random_(game_id_.data(), game_id_.size());
  for (std::size_t p = 0; p < seats_.size(); ++p)
    seats_[p].name = setup_.players[p].name;
}

bool HostSession::isHuman(std::size_t seat) const {
  return setup_.players[seat].kind == game::PlayerKind::kHuman;
}

void HostSession::tick(std::uint64_t nowMs) {
  now_ = nowMs;
  std::vector<LinkEvent> events;
  for (std::size_t i = 0; i < links_.size(); ++i) {
    events.clear();
    links_[i]->poll(events);
    for (const LinkEvent &event : events)
      handle({i, event.id}, event);
  }
  checkTimes();
}

void HostSession::handle(const Key &key, const LinkEvent &event) {
  switch (event.kind) {
  case LinkEvent::Kind::kOpened:
    opened(key, event.peer);
    break;
  case LinkEvent::Kind::kFrame:
    received(key, event.frame);
    break;
  case LinkEvent::Kind::kClosed:
    forget(key);
    break;
  }
}

void HostSession::opened(const Key &key, const std::string &peer) {
  forget(key);
  if (!isHostLink(key) && connections_.size() >= limits::kConnectionsPerHost) {
    links_[key.first]->close(key.second);
    return;
  }
  connections_.emplace(
      key,
      Connection{
          peer,
          std::nullopt,
          now_,
          now_,
          now_,
          TokenBucket(limits::kFramesPerSecond, limits::kFrameBurst, now_)});
}

void HostSession::received(const Key &key, const Bytes &whole) {
  const auto found = connections_.find(key);
  if (found == connections_.end())
    return; // closed by us: what was still on the way
  Connection &connection = found->second;
  if (!isHostLink(key) && !connection.frames.take(now_)) {
    drop(key);
    return;
  }
  connection.heard = now_;
  const auto frame = unframe(whole, limits::kClientFrame);
  if (!frame) {
    drop(key);
    return;
  }
  const bool isHello = frame->type == static_cast<std::uint8_t>(MessageType::kHello);
  if (!connection.seat) {
    if (isHello)
      hello(key, frame->content);
    else
      drop(key);
    return;
  }
  const std::size_t seat = *connection.seat;
  const auto message = decode(frame->type, frame->content);
  if (!message) {
    drop(key);
    return;
  }
  if (const auto *move = std::get_if<Command>(&*message)) {
    command(seat, *move);
  } else if (const auto *end = std::get_if<EndQuarter>(&*message)) {
    endQuarter(seat, *end);
  } else if (const auto *back = std::get_if<TakeBack>(&*message)) {
    takeBack(seat, *back);
  } else if (const auto *ping = std::get_if<Ping>(&*message)) {
    send(key, Pong{ping->value});
  } else if (std::holds_alternative<Pong>(*message)) {
    // Heard: nothing more.
  } else {
    drop(key); // Leave, or a message that only a host sends
  }
}

void HostSession::hello(const Key &key, const Bytes &content) {
  const auto header = decodeHelloHeader(content);
  if (!header) {
    drop(key);
    return;
  }
  if (header->magic != kMagic || header->protocol != kProtocol ||
      header->version != build_.version || header->fingerprint != build_.fingerprint) {
    refuse(
        key,
        "This game runs " + buildName(build_) + ", you have " +
            buildName({header->version, header->fingerprint}) +
            ". Everybody needs the same build.");
    return;
  }
  const auto message = decode(static_cast<std::uint8_t>(MessageType::kHello), content);
  if (!message) {
    drop(key);
    return;
  }
  const auto &hello = std::get<Hello>(*message);
  Connection &connection = connections_.at(key);

  std::string code = hello.code;
  for (char &c : code)
    c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
  if (!isHostLink(key)) {
    const auto found = wrong_codes_.find(connection.peer);
    if (found != wrong_codes_.end() && now_ < found->second.refusedUntil) {
      refuse(key, "Too many wrong codes. Wait a minute.");
      return;
    }
  }
  if (code != code_) {
    if (!isHostLink(key)) {
      WrongCodes &wrong = wrong_codes_[connection.peer];
      // checkTimes removes what is older than the window.
      wrong.times.push_back(now_);
      if (wrong.times.size() >= limits::kWrongCodes) {
        wrong.refusedUntil = now_ + limits::kRefusedMs;
        wrong.times.clear();
      }
    }
    refuse(key, "Wrong code.");
    return;
  }

  // The host's player takes the first seat; nobody else does.
  std::optional<std::size_t> open;
  bool first = true;
  for (std::size_t p = 0; p < seats_.size() && !open; ++p) {
    if (!isHuman(p))
      continue;
    if (first == isHostLink(key) && !seats_[p].taken)
      open = p;
    first = false;
  }
  if (!open || phase_ != RosterPhase::kLobby) {
    refuse(key, "No open seat.");
    return;
  }
  Seat &seat = seats_[*open];
  seat.taken = true;
  seat.connection = key;
  seat.name = hello.name;
  do {
    random_(seat.token.data(), seat.token.size());
  } while (seat.token == Token{});
  connection.seat = *open;
  send(key, Welcome{static_cast<std::uint8_t>(*open), seat.token, game_id_});
  broadcastRoster();
}

void HostSession::command(std::size_t p, const Command &message) {
  Seat &seat = seats_[p];
  if (phase_ == RosterPhase::kLobby || message.epoch != seat.epoch ||
      message.number <= seat.lastNumber)
    return; // sent before the client saw the new state, or sent twice
  seat.lastNumber = message.number;
  std::string refusal;
  if (seat.progress != SeatProgress::kPlaying) {
    refusal = "You have ended the quarter.";
  } else if (seat.moves.size() >= limits::kMovesPerQuarter) {
    refusal = "Too many moves this quarter.";
  } else {
    const auto command = commandOf(message.move, seat.copy.game().state(), p);
    if (!command) {
      refusal = game::kRefusedText;
    } else if (const auto check = seat.copy.process(*command); !check) {
      refusal = check.reason;
    }
  }
  if (refusal.empty()) {
    seat.moves.push_back(message.move);
    return;
  }
  send(*seat.connection, MoveRefused{seat.epoch, message.number, wireText(refusal)});
  sendTurn(p, TurnWhy::kCatchingUp);
}

void HostSession::endQuarter(std::size_t p, const EndQuarter &message) {
  Seat &seat = seats_[p];
  if (phase_ != RosterPhase::kPlaying || message.epoch != seat.epoch ||
      seat.progress != SeatProgress::kPlaying)
    return;
  if (message.count != seat.moves.size()) {
    sendTurn(p, TurnWhy::kCatchingUp);
    return;
  }
  const auto saved = seat.copy.save();
  if (!saved || crc32(saved.blob) != message.crc)
    ++differences_; // the host's copy counts
  seat.progress = SeatProgress::kEnded;
  for (std::size_t q = 0; q < seats_.size(); ++q) {
    if (isHuman(q) && seats_[q].progress == SeatProgress::kPlaying) {
      broadcastRoster();
      return;
    }
  }
  settle();
}

void HostSession::takeBack(std::size_t p, const TakeBack &message) {
  Seat &seat = seats_[p];
  if (phase_ != RosterPhase::kPlaying || message.epoch != seat.epoch ||
      seat.progress == SeatProgress::kPlaying)
    return;
  seat.progress = SeatProgress::kPlaying;
  broadcastRoster();
}

void HostSession::settle() {
  for (std::size_t p = 0; p < seats_.size(); ++p) {
    for (const Move &move : seats_[p].moves) {
      const auto command = commandOf(move, controller_.game().state(), p);
      if (!command || !controller_.process(*command))
        ++refused_at_settle_;
    }
  }
  if (!controller_.process(game::Command{game::NextQuarter{}}))
    ++refused_at_settle_;
  newTurns(TurnWhy::kNextQuarter);
}

bool HostSession::start() {
  if (phase_ != RosterPhase::kLobby)
    return false;
  game::SetupGame setup = setup_;
  for (std::size_t p = 0; p < seats_.size(); ++p) {
    if (!isHuman(p))
      continue;
    if (!seats_[p].taken)
      return false;
    setup.players[p].name = seats_[p].name;
  }
  game::Controller controller;
  if (!controller.process(game::Command{setup}))
    return false;
  const auto saved = controller.save();
  if (!saved)
    return false;
  controller_ = std::move(controller);
  restart_ = saved.blob;
  newTurns(TurnWhy::kNewGame);
  return true;
}

bool HostSession::restart() {
  if (phase_ == RosterPhase::kLobby || !controller_.load(restart_))
    return false;
  newTurns(TurnWhy::kRestart);
  return true;
}

bool HostSession::replaceStart(const state::Blob &start) {
  if (phase_ == RosterPhase::kLobby || !controller_.load(start))
    return false;
  newTurns(TurnWhy::kCatchingUp);
  return true;
}

void HostSession::newQuarter(std::size_t p) {
  Seat &seat = seats_[p];
  seat.progress = SeatProgress::kPlaying;
  seat.moves.clear();
  const auto saved = state::save(seatView(controller_.game().state(), p));
  seat.view = saved.blob;
  // A view of a valid state is valid; were it not, the client could not load it either.
  if (!saved || !seat.copy.load(seat.view))
    seat.copy = game::Controller{};
}

void HostSession::newTurns(TurnWhy why) {
  phase_ = controller_.game().phase() == game::Phase::kMissionEnd ? RosterPhase::kMissionOver
                                                                  : RosterPhase::kPlaying;
  for (std::size_t p = 0; p < seats_.size(); ++p) {
    if (isHuman(p))
      newQuarter(p);
  }
  broadcastRoster();
  for (std::size_t p = 0; p < seats_.size(); ++p) {
    if (isHuman(p))
      sendTurn(p, why);
  }
}

void HostSession::sendTurn(std::size_t p, TurnWhy why) {
  Seat &seat = seats_[p];
  ++seat.epoch;
  seat.lastNumber = 0;
  if (!seat.connection)
    return;
  send(
      *seat.connection,
      TurnStart{seat.epoch, why, seat.view, seat.progress != SeatProgress::kPlaying, seat.moves});
}

Roster HostSession::roster() const {
  Roster roster;
  roster.phase = phase_;
  roster.quarter = phase_ == RosterPhase::kLobby ? 0 : controller_.game().state().quarter;
  for (std::size_t p = 0; p < seats_.size(); ++p) {
    const auto &form = setup_.players[p];
    const Seat &seat = seats_[p];
    SeatInfo &info = roster.seats[p];
    info.kind = form.kind;
    info.level = form.level;
    info.colour = form.color;
    info.name = wireText(form.kind == game::PlayerKind::kEmpty ? std::string{} : seat.name);
    info.presence = form.kind == game::PlayerKind::kComputer ? Presence::kHere
        : seat.connection                                    ? Presence::kHere
        : seat.taken                                         ? Presence::kAway
                                                             : Presence::kOpen;
    info.progress = seat.progress;
  }
  roster.secondsLeft = kNoTimer;
  roster.mission = static_cast<std::uint8_t>(setup_.mission);
  roster.difficulty = setup_.difficulty;
  roster.rules = ruleBits(setup_);
  return roster;
}

void HostSession::send(const Key &key, const Message &message) {
  sendMessage(*links_[key.first], key.second, message);
}

void HostSession::broadcastRoster() {
  const Message message = roster();
  for (const auto &[key, connection] : connections_) {
    if (connection.seat)
      send(key, message);
  }
}

void HostSession::refuse(const Key &key, const std::string &text) {
  send(key, Refused{wireText(text)});
  drop(key);
}

void HostSession::drop(const Key &key) {
  links_[key.first]->close(key.second);
  forget(key);
}

void HostSession::forget(const Key &key) {
  const auto found = connections_.find(key);
  if (found == connections_.end())
    return;
  const auto taken = found->second.seat;
  connections_.erase(found);
  if (!taken)
    return;
  Seat &seat = seats_[*taken];
  seat.connection.reset();
  if (phase_ == RosterPhase::kLobby) {
    seat.taken = false;
    seat.token = {};
    seat.name = setup_.players[*taken].name;
  }
  broadcastRoster();
}

void HostSession::checkTimes() {
  std::vector<Key> late;
  for (auto &[key, connection] : connections_) {
    if (!isHostLink(key)) {
      const bool noHello = !connection.seat && now_ >= connection.opened + limits::kHelloMs;
      if (noHello || now_ >= connection.heard + limits::kSilentMs) {
        late.push_back(key);
        continue;
      }
    }
    if (connection.seat && now_ >= connection.pinged + limits::kPingMs) {
      connection.pinged = now_;
      send(key, Ping{static_cast<std::uint32_t>(now_)});
    }
  }
  for (const Key &key : late)
    drop(key);
  for (auto it = wrong_codes_.begin(); it != wrong_codes_.end();) {
    auto &times = it->second.times;
    times.erase(
        std::remove_if(
            times.begin(),
            times.end(),
            [this](std::uint64_t at) { return now_ >= at + limits::kWrongCodesWindowMs; }),
        times.end());
    if (times.empty() && now_ >= it->second.refusedUntil)
      it = wrong_codes_.erase(it);
    else
      ++it;
  }
}

} // namespace eos::net
