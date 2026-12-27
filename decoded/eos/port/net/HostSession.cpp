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

std::uint8_t ruleBits(const game::SetupGame &setup) {
  return static_cast<std::uint8_t>(
      (setup.shuttles ? 1U : 0U) | (setup.sponsors ? 2U : 0U) | (setup.ads ? 4U : 0U));
}

// Names that people type: capital and small letters are the same.
bool sameName(const std::string &a, const std::string &b) {
  return !a.empty() && a.size() == b.size() &&
      std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
        return std::toupper(static_cast<unsigned char>(x)) ==
            std::toupper(static_cast<unsigned char>(y));
      });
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

HostSession::HostSession(
    const NetSave &save,
    RandomBytes random,
    Link &hostLink,
    const std::vector<Link *> &others,
    BuildInfo build)
    : random_(std::move(random)), build_(std::move(build)) {
  links_.push_back(&hostLink);
  links_.insert(links_.end(), others.begin(), others.end());
  code_ = drawCode(random_);
  game_id_ = save.gameId;
  timer_minutes_ = save.timerMinutes;
  settled_ = save.quartersSettled;
  restart_ = save.restart;
  loaded_ = true;
  // readNetSave has checked that both states load and that every move is accepted.
  if (!controller_.load(save.start))
    return;
  const auto &play = controller_.game().state().play;
  setup_.mission = play.mission;
  setup_.shuttles = play.shuttles;
  setup_.sponsors = play.sponsors;
  setup_.ads = play.ads;
  setup_.difficulty = play.difficulty;
  setup_.rebalanced = true;
  setup_.ownTechnologySpread = true;
  for (std::size_t p = 0; p < seats_.size(); ++p) {
    auto &form = setup_.players[p];
    form.kind = static_cast<game::PlayerKind>(play.kinds[p]);
    form.level = static_cast<game::ComputerLevel>(play.levels[p]);
    form.color = static_cast<game::PlayerColor>(play.colors[p]);
    form.name = save.seats[p].name;
    Seat &seat = seats_[p];
    seat.name = form.name;
    if (!isHuman(p))
      continue;
    newQuarter(p);
    const NetSaveSeat &saved = save.seats[p];
    seat.token = saved.token;
    seat.taken = saved.token != Token{};
    seat.end = saved.ended ? SeatProgress::kEnded : SeatProgress::kPlaying;
    seat.standIn = saved.standIn;
    for (const Move &move : saved.moves) {
      const auto command = commandOf(move, seat.copy.game().state(), p);
      if (command && seat.copy.process(*command))
        seat.moves.push_back(move);
    }
  }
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
  if (!isHostLink(key) && (closed_ || connections_.size() >= limits::kConnectionsPerHost)) {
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
  if (header->magic != kMagic) {
    drop(key);
    return;
  }
  if (header->protocol < kProtocol) {
    refuse(
        key,
        "Your game is too old for this host. Update it to version " + build_.version + " to join.");
    return;
  }
  if (header->protocol > kProtocol) {
    refuse(
        key,
        "The host's game is too old for yours. The host needs to update it to version " +
            header->version.substr(0, 32) + ".");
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

  const auto open = seatFor(key, hello);
  if (!open) {
    refuse(key, "No open seat.");
    return;
  }
  Seat &seat = seats_[*open];
  const bool newLobby = phase_ == RosterPhase::kLobby && !loaded_;
  const bool back = seat.taken && hello.token != Token{} && seat.token == hello.token;
  if (seat.connection)
    dismiss(*open, "Another connection has taken your seat.");
  if (!back && !(seat.taken && isHostLink(key))) {
    do {
      random_(seat.token.data(), seat.token.size());
    } while (seat.token == Token{});
  }
  seat.taken = true;
  seat.connection = key;
  guest_joined_ = guest_joined_ || !isHostLink(key);
  seat.standIn = false; // the person is here
  if (newLobby)
    seat.name = hello.name; // in a saved or running game the name in the game stays
  connection.seat = *open;
  send(key, Welcome{static_cast<std::uint8_t>(*open), seat.token, game_id_});
  broadcastRoster();
  if (phase_ != RosterPhase::kLobby)
    sendTurn(*open, TurnWhy::kCatchingUp);
}

std::size_t HostSession::hostSeat() const {
  std::size_t p = 0;
  while (p < seats_.size() && !isHuman(p))
    ++p;
  return p;
}

std::optional<std::size_t> HostSession::seatFor(const Key &key, const Hello &hello) const {
  const Token &token = hello.token;
  // The host's player takes the first seat; nobody else does.
  const std::size_t host = hostSeat();
  if (isHostLink(key))
    return host < seats_.size() ? std::optional<std::size_t>(host) : std::nullopt;
  // Every seat and every byte is compared, so the time says nothing about a token.
  std::optional<std::size_t> own;
  std::optional<std::size_t> open;
  // A person who comes back with another program has no token there: the code and the name in the
  // game give a seat nobody is connected to, where only one such seat has the name.
  std::optional<std::size_t> named;
  std::size_t names = 0;
  for (std::size_t p = 0; p < seats_.size(); ++p) {
    if (p == host || !isHuman(p))
      continue;
    unsigned difference = 0;
    for (std::size_t i = 0; i < token.size(); ++i)
      difference |= static_cast<unsigned>(token[i] ^ seats_[p].token[i]);
    if (difference == 0 && seats_[p].taken && token != Token{})
      own = p;
    if (seats_[p].taken && !seats_[p].connection && sameName(seats_[p].name, hello.name)) {
      named = p;
      ++names;
    }
    if (!seats_[p].taken && !open)
      open = p;
  }
  return own ? own : names == 1 ? named : open;
}

void HostSession::dismiss(std::size_t p, const std::string &text) {
  const Key key = *seats_[p].connection;
  send(key, Bye{wireText(text)});
  // Detached first, so that closing it leaves the seat as it is.
  connections_.at(key).seat.reset();
  seats_[p].connection.reset();
  drop(key);
}

void HostSession::command(std::size_t p, const Command &message) {
  Seat &seat = seats_[p];
  if (phase_ == RosterPhase::kLobby || message.epoch != seat.epoch ||
      message.number <= seat.lastNumber)
    return; // sent before the client saw the new state, or sent twice
  seat.lastNumber = message.number;
  std::string refusal;
  if (seat.progress() != SeatProgress::kPlaying) {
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
      seat.progress() != SeatProgress::kPlaying)
    return;
  if (message.count != seat.moves.size()) {
    sendTurn(p, TurnWhy::kCatchingUp);
    return;
  }
  const auto saved = seat.copy.save();
  if (!saved || crc32(saved.blob) != message.crc)
    ++differences_; // the host's copy counts
  seat.end = SeatProgress::kEnded;
  if (!settleWhenAllEnded())
    broadcastRoster();
}

void HostSession::takeBack(std::size_t p, const TakeBack &message) {
  Seat &seat = seats_[p];
  if (phase_ != RosterPhase::kPlaying || message.epoch != seat.epoch ||
      seat.progress() == SeatProgress::kPlaying)
    return;
  seat.end = SeatProgress::kPlaying;
  seat.standIn = false;
  broadcastRoster();
}

bool HostSession::settleWhenAllEnded() {
  for (std::size_t q = 0; q < seats_.size(); ++q) {
    if (isHuman(q) && seats_[q].progress() == SeatProgress::kPlaying)
      return false;
  }
  settle();
  return true;
}

void HostSession::settle() {
  game::NextQuarter next;
  for (std::size_t p = 0; p < seats_.size(); ++p) {
    for (const Move &move : seats_[p].moves) {
      const auto command = commandOf(move, controller_.game().state(), p);
      if (!command || !controller_.process(*command))
        ++refused_at_settle_;
    }
    if (isHuman(p) && seats_[p].standIn)
      next.standIns = static_cast<std::uint8_t>(next.standIns | (1U << p));
  }
  if (!controller_.process(game::Command{next}))
    ++refused_at_settle_;
  ++settled_;
  newTurns(TurnWhy::kNextQuarter);
}

bool HostSession::isOther(std::size_t seat) const {
  return seat < seats_.size() && isHuman(seat) && seat != hostSeat();
}

void HostSession::decided(std::size_t p) {
  if (settleWhenAllEnded())
    return;
  // A new epoch: what was on the way is not counted, and the seat learns whether it has ended.
  sendTurn(p, TurnWhy::kCatchingUp);
  broadcastRoster();
}

bool HostSession::endFor(std::size_t seat) {
  if (phase_ != RosterPhase::kPlaying || !isOther(seat) ||
      seats_[seat].progress() != SeatProgress::kPlaying)
    return false;
  seats_[seat].end = SeatProgress::kEndedByHost;
  decided(seat);
  return true;
}

bool HostSession::standIn(std::size_t seat) {
  if (phase_ != RosterPhase::kPlaying || !isOther(seat) || seats_[seat].standIn)
    return false;
  seats_[seat].standIn = true;
  decided(seat);
  return true;
}

bool HostSession::waitFor(std::size_t p) {
  if (phase_ != RosterPhase::kPlaying || !isOther(p))
    return false;
  Seat &seat = seats_[p];
  if (!seat.standIn && seat.end != SeatProgress::kEndedByHost)
    return false;
  seat.standIn = false;
  if (seat.end == SeatProgress::kEndedByHost)
    seat.end = SeatProgress::kPlaying; // an end of the person's own stays
  decided(p);
  return true;
}

bool HostSession::release(std::size_t p) {
  if (!isOther(p) || !seats_[p].taken)
    return false;
  if (seats_[p].connection)
    dismiss(p, "The host has released your seat.");
  Seat &seat = seats_[p];
  seat.taken = false;
  seat.token = {};
  if (phase_ == RosterPhase::kLobby && !loaded_)
    seat.name = setup_.players[p].name;
  broadcastRoster();
  return true;
}

void HostSession::setTimer(std::uint8_t minutes) {
  timer_minutes_ = minutes;
  turn_is_new_ = true;
  broadcastRoster();
}

std::optional<NetSave> HostSession::save() const {
  if (phase_ == RosterPhase::kLobby && !loaded_)
    return std::nullopt;
  const auto start = controller_.save();
  if (!start)
    return std::nullopt;
  NetSave save;
  save.gameId = game_id_;
  save.timerMinutes = timer_minutes_;
  save.quartersSettled = settled_;
  save.start = start.blob;
  save.restart = restart_;
  for (std::size_t p = 0; p < seats_.size(); ++p) {
    if (!isHuman(p))
      continue;
    const Seat &seat = seats_[p];
    save.seats[p] = {
        seat.token,
        wireText(seat.name),
        seat.end != SeatProgress::kPlaying,
        seat.standIn,
        seat.moves};
  }
  return save;
}

void HostSession::close(const std::string &text) {
  closed_ = true;
  for (auto it = connections_.begin(); it != connections_.end();) {
    const Key key = it->first;
    if (isHostLink(key)) {
      ++it;
      continue;
    }
    send(key, Bye{wireText(text)});
    links_[key.first]->close(key.second);
    if (it->second.seat)
      seats_[*it->second.seat].connection.reset();
    it = connections_.erase(it);
  }
  broadcastRoster(); // to the host's player
}

bool HostSession::start() {
  if (phase_ != RosterPhase::kLobby)
    return false;
  if (loaded_) {
    loaded_ = false;
    phase_ = controller_.game().phase() == game::Phase::kMissionEnd ? RosterPhase::kMissionOver
                                                                    : RosterPhase::kPlaying;
    turn_is_new_ = true;
    if (phase_ == RosterPhase::kPlaying && settleWhenAllEnded())
      return true;
    broadcastRoster();
    for (std::size_t p = 0; p < seats_.size(); ++p) {
      if (isHuman(p))
        sendTurn(p, TurnWhy::kCatchingUp);
    }
    return true;
  }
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
  settled_ = 0;
  newTurns(TurnWhy::kNewGame);
  return true;
}

bool HostSession::newCode() {
  if (phase_ != RosterPhase::kLobby || guest_joined_ || closed_)
    return false;
  const std::string old = code_;
  do {
    code_ = drawCode(random_);
  } while (code_ == old);
  return true;
}

bool HostSession::restart() {
  if (phase_ == RosterPhase::kLobby || !controller_.load(restart_))
    return false;
  settled_ = 0;
  newTurns(TurnWhy::kRestart);
  return true;
}

bool HostSession::playOn() {
  if (phase_ != RosterPhase::kMissionOver || !controller_.playOn())
    return false;
  newTurns(TurnWhy::kCatchingUp); // clients of every version know it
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
  seat.end = SeatProgress::kPlaying; // a stand-in stays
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
  turn_is_new_ = true;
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
      TurnStart{seat.epoch, why, seat.view, seat.progress() != SeatProgress::kPlaying, seat.moves});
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
    info.progress = seat.progress();
  }
  roster.secondsLeft = secondsLeft();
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
  if (phase_ == RosterPhase::kLobby && !loaded_) {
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
  checkTimer();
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

std::uint16_t HostSession::secondsLeft() const {
  if (timer_minutes_ == 0 || phase_ != RosterPhase::kPlaying)
    return kNoTimer;
  if (turn_is_new_)
    return static_cast<std::uint16_t>(timer_minutes_ * 60U);
  const std::uint64_t left = now_ < deadline_ ? deadline_ - now_ : 0;
  return static_cast<std::uint16_t>((left + 999) / 1000);
}

void HostSession::checkTimer() {
  if (timer_minutes_ == 0 || phase_ != RosterPhase::kPlaying)
    return;
  if (turn_is_new_) {
    turn_is_new_ = false;
    deadline_ = now_ + timer_minutes_ * std::uint64_t{60000};
    shown_seconds_ = secondsLeft();
  } else if (now_ >= deadline_) {
    for (std::size_t p = 0; p < seats_.size(); ++p) {
      if (isHuman(p) && seats_[p].progress() == SeatProgress::kPlaying)
        seats_[p].end = SeatProgress::kEndedByHost;
    }
    settle();
  } else if (secondsLeft() != shown_seconds_) {
    shown_seconds_ = secondsLeft();
    broadcastRoster();
  }
}

} // namespace eos::net
