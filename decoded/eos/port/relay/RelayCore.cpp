#include "RelayCore.hpp"

#include <algorithm>
#include <array>
#include <optional>
#include <utility>

#include "../net/wire/Frame.hpp"

namespace eos::relay {

namespace {

using net::ConnId;

constexpr const char *kWrongKey = "Wrong relay key.";
constexpr const char *kNoGame = "No game with this code.";
constexpr const char *kCodeInUse = "This code is in use.";
constexpr const char *kFull = "The relay is full.";
constexpr const char *kTooMany = "Too many attempts. Try again later.";
constexpr const char *kVersion = "This relay has another version.";

// Addresses remembered for wrong codes or keys; with more, one is forgotten.
constexpr std::size_t kWrongAddresses = 65536;

// Compares a secret in a time that does not depend on where the two differ. Neither is longer
// than a key.
bool sameSecret(const std::string &a, const std::string &b) {
  unsigned difference = a.size() == b.size() ? 0U : 1U;
  for (std::size_t i = 0; i < net::kRelayKeyMax; ++i) {
    const unsigned x = i < a.size() ? static_cast<unsigned char>(a[i]) : 0U;
    const unsigned y = i < b.size() ? static_cast<unsigned char>(b[i]) : 0U;
    difference |= x ^ y;
  }
  return difference == 0;
}

// A code as it is compared: players type it in either case.
std::string capitals(std::string code) {
  for (char &c : code) {
    if (c >= 'a' && c <= 'z')
      c = static_cast<char>(c - 'a' + 'A');
  }
  return code;
}

// The 16-bit groups of one side of "::" appended to groups; false when it is not well formed.
bool readGroups(const std::string &text, std::vector<unsigned> &groups) {
  if (text.empty())
    return true;
  std::size_t start = 0;
  while (true) {
    const std::size_t colon = text.find(':', start);
    const std::string part =
        text.substr(start, colon == std::string::npos ? std::string::npos : colon - start);
    if (part.find('.') != std::string::npos) {
      // An IPv4 tail stands for the last two groups; they are never among the first four.
      groups.push_back(0);
      groups.push_back(0);
    } else {
      if (part.empty() || part.size() > 4)
        return false;
      unsigned value = 0;
      for (const char c : part) {
        unsigned digit = 0;
        if (c >= '0' && c <= '9')
          digit = static_cast<unsigned>(c - '0');
        else if (c >= 'a' && c <= 'f')
          digit = static_cast<unsigned>(c - 'a') + 10U;
        else if (c >= 'A' && c <= 'F')
          digit = static_cast<unsigned>(c - 'A') + 10U;
        else
          return false;
        value = value * 16U + digit;
      }
      groups.push_back(value);
    }
    if (colon == std::string::npos || groups.size() > 8)
      return true;
    start = colon + 1;
  }
}

} // namespace

std::string countedAddress(const std::string &address) {
  if (address.find(':') == std::string::npos)
    return address;
  const std::string bare = address.substr(0, address.find('%'));
  const std::size_t gap = bare.find("::");
  std::vector<unsigned> head;
  std::vector<unsigned> tail;
  if (!readGroups(bare.substr(0, gap), head) ||
      (gap != std::string::npos && !readGroups(bare.substr(gap + 2), tail)))
    return address;
  if (head.size() + tail.size() > 8)
    return address;
  head.resize(8 - tail.size(), 0);
  head.insert(head.end(), tail.begin(), tail.end());
  std::string out = "v6";
  for (std::size_t i = 0; i < 4; ++i)
    out += ":" + std::to_string(head[i]);
  return out;
}

RelayCore::RelayCore(net::Link &link, std::vector<std::string> keys, const RelayLimits &limits)
    : link_(link), keys_(std::move(keys)), limits_(limits) {}

void RelayCore::setKeys(std::vector<std::string> keys) {
  keys_ = std::move(keys);
}

std::vector<RelayEvent> RelayCore::takeEvents() {
  std::vector<RelayEvent> events;
  events.swap(events_);
  return events;
}

void RelayCore::tick(std::uint64_t nowMs) {
  now_ = std::max(now_, nowMs);
  std::vector<net::LinkEvent> events;
  link_.poll(events);
  for (const net::LinkEvent &event : events) {
    switch (event.kind) {
    case net::LinkEvent::Kind::kOpened:
      opened(event);
      break;
    case net::LinkEvent::Kind::kFrame:
      received(event.id, event.frame);
      break;
    case net::LinkEvent::Kind::kClosed:
      drop(event.id, "The connection ended.");
      break;
    }
  }
  timers();
}

void RelayCore::closeAll(const std::string &text) {
  for (const auto &entry : connections_) {
    send(entry.first, net::RelayRefused{text});
    link_.close(entry.first);
    log(RelayEvent::Kind::kClosed, entry.first, entry.second, text);
  }
  for (const auto &entry : games_) {
    RelayEvent event;
    event.kind = RelayEvent::Kind::kGameClosed;
    event.connection = entry.second.host;
    event.address = connections_[entry.second.host].address;
    event.game = entry.first;
    event.bytes = entry.second.bytes;
    event.text = text;
    events_.push_back(std::move(event));
  }
  connections_.clear();
  games_.clear();
}

void RelayCore::log(
    RelayEvent::Kind kind,
    ConnId id,
    const Connection &connection,
    const std::string &text) {
  RelayEvent event;
  event.kind = kind;
  event.connection = id;
  event.address = connection.address;
  event.game = connection.game;
  event.guest = connection.guest;
  event.text = text;
  events_.push_back(std::move(event));
}

void RelayCore::send(ConnId id, const net::RelayMessage &message) {
  link_.send(id, net::relayFrame(message));
}

void RelayCore::refuse(ConnId id, const std::string &text) {
  const auto it = connections_.find(id);
  if (it == connections_.end())
    return;
  send(id, net::RelayRefused{text});
  log(RelayEvent::Kind::kRefused, id, it->second, text);
  connections_.erase(it); // only a connection without a role is refused
  link_.close(id);
}

void RelayCore::drop(ConnId id, const std::string &why, bool tellHost) {
  const auto it = connections_.find(id);
  if (it == connections_.end())
    return; // closed by the relay before this event of it was handled
  const Connection connection = it->second;
  log(RelayEvent::Kind::kClosed, id, connection, why);
  connections_.erase(it);
  link_.close(id);

  const auto game = games_.find(connection.game);
  if (game == games_.end())
    return;
  if (connection.role == Role::kGuest) {
    game->second.guests.erase(connection.guest);
    if (tellHost)
      send(game->second.host, net::GuestClosed{connection.guest});
    return;
  }
  const std::map<std::uint16_t, ConnId> guests = std::move(game->second.guests);
  log(RelayEvent::Kind::kGameClosed, id, connection, why);
  events_.back().bytes = game->second.bytes;
  games_.erase(game); // first, so that no guest's end writes to the host
  for (const auto &guest : guests)
    drop(guest.second, "The host left.");
}

void RelayCore::opened(const net::LinkEvent &event) {
  Connection connection;
  connection.address = event.peer.substr(0, net::kRelayAddressMax);
  for (char &c : connection.address) {
    if (c < 0x20 || c > 0x7E)
      c = '?';
  }
  connection.from = countedAddress(connection.address);
  connection.opened = now_;
  connection.heard = now_;
  link_.setLimits(event.id, limits_.guestFrame, limits_.guestOutbound);

  std::size_t same = 0;
  for (const auto &entry : connections_)
    same += entry.second.from == connection.from ? 1 : 0;
  bool full = same >= limits_.connectionsPerAddress;
  // With every place taken, the oldest connection that has not yet sent its first message makes
  // room, so that strangers who say nothing do not keep players out.
  if (!full && connections_.size() >= limits_.connections) {
    auto oldest = connections_.end();
    for (auto it = connections_.begin(); it != connections_.end(); ++it) {
      // The map is in the order of the ids: of two as old, the smaller id stays the oldest.
      if (it->second.role == Role::kNew &&
          (oldest == connections_.end() || it->second.opened < oldest->second.opened))
        oldest = it;
    }
    if (oldest == connections_.end())
      full = true; // every connection belongs to a game
    else
      refuse(oldest->first, kFull);
  }
  const auto added = connections_.emplace(event.id, std::move(connection)).first;
  if (full) {
    refuse(event.id, kFull);
    return;
  }
  log(RelayEvent::Kind::kConnected, event.id, added->second, {});
}

void RelayCore::received(ConnId id, const net::Bytes &frame) {
  const auto it = connections_.find(id);
  if (it == connections_.end())
    return;
  Connection &connection = it->second;
  const std::uint32_t limit =
      connection.role == Role::kHost ? limits_.hostFrame : limits_.guestFrame;
  // The link splits by the same limit; a link that does not is not believed.
  const std::optional<net::Frame> parsed = net::unframe(frame, limit);
  if (!parsed) {
    drop(id, "A malformed frame.");
    return;
  }
  connection.heard = now_;
  if (connection.role == Role::kNew) {
    first(id, parsed->type, parsed->content);
    return;
  }
  if (!connection.frames.take(now_) || !connection.bytes.take(now_, frame.size())) {
    drop(id, "Sent too much.");
    return;
  }
  Game &game = games_.at(connection.game);
  game.bytes += frame.size();
  if (connection.role == Role::kHost) {
    fromHost(id, parsed->type, parsed->content);
    return;
  }
  send(game.host, net::GuestFrame{connection.guest, frame});
}

void RelayCore::first(ConnId id, std::uint8_t type, const net::Bytes &content) {
  if (type == static_cast<std::uint8_t>(net::RelayType::kHost) ||
      type == static_cast<std::uint8_t>(net::RelayType::kJoin)) {
    const auto protocol = net::relayProtocolOf(content);
    if (protocol && *protocol != net::kRelayProtocol) {
      refuse(id, kVersion);
      return;
    }
    const auto message = net::decodeRelay(type, content);
    if (message) {
      if (const auto *asHost = std::get_if<net::RelayHost>(&*message))
        host(id, *asHost);
      else if (const auto *asGuest = std::get_if<net::RelayJoin>(&*message))
        join(id, *asGuest);
      return;
    }
  }
  drop(id, "Not a message of the relay.");
}

void RelayCore::host(ConnId id, const net::RelayHost &message) {
  Connection &connection = connections_.at(id);
  if (refusedNow(wrong_keys_, connection.from)) {
    refuse(id, kTooMany);
    return;
  }
  bool known = false;
  std::size_t keyIndex = 0;
  for (std::size_t i = 0; i < keys_.size(); ++i) {
    const bool same = sameSecret(keys_[i], message.key); // every key is compared
    if (same && !known)
      keyIndex = i;
    known = same || known;
  }
  if (!known) {
    countWrong(
        wrong_keys_,
        connection.from,
        limits_.wrongKeys,
        limits_.wrongKeysWindowMs,
        limits_.wrongKeysRefusedMs);
    refuse(id, kWrongKey);
    return;
  }
  const std::string code = capitals(message.code);
  bool used = false;
  for (const auto &entry : games_)
    used = sameSecret(entry.second.code, code) || used;
  if (used) {
    refuse(id, kCodeInUse);
    return;
  }
  if (games_.size() >= limits_.games) {
    refuse(id, kFull);
    return;
  }
  const std::uint32_t number = next_game_++;
  Game &game = games_[number];
  game.host = id;
  game.code = code;
  game.opened = now_;
  game.pinged = now_;
  connection.role = Role::kHost;
  connection.game = number;
  connection.frames = net::TokenBucket(limits_.hostFramesPerSecond, limits_.hostFrameBurst, now_);
  connection.bytes = net::TokenBucket(limits_.hostBytesPerSecond, limits_.hostByteBurst, now_);
  link_.setLimits(id, limits_.hostFrame, limits_.hostOutbound);
  log(RelayEvent::Kind::kGameOpened, id, connection, {});
  events_.back().key = keyIndex;
  send(id, net::RelayReady{});
}

void RelayCore::join(ConnId id, const net::RelayJoin &message) {
  Connection &connection = connections_.at(id);
  if (refusedNow(wrong_codes_, connection.from)) {
    refuse(id, kTooMany);
    return;
  }
  const std::string code = capitals(message.code);
  std::uint32_t number = 0;
  for (const auto &entry : games_) {
    if (sameSecret(entry.second.code, code))
      number = entry.first;
  }
  if (number == 0) {
    countWrong(
        wrong_codes_,
        connection.from,
        limits_.wrongCodes,
        limits_.wrongCodesWindowMs,
        limits_.wrongCodesRefusedMs);
    refuse(id, kNoGame);
    return;
  }
  Game &game = games_.at(number);
  // The second: the numbers of this game are used up.
  if (game.guests.size() >= limits_.guestsPerGame || game.nextGuest > 0xFFFF) {
    refuse(id, kFull);
    return;
  }
  const auto guest = static_cast<std::uint16_t>(game.nextGuest++);
  game.guests[guest] = id;
  connection.role = Role::kGuest;
  connection.game = number;
  connection.guest = guest;
  connection.frames = net::TokenBucket(limits_.guestFramesPerSecond, limits_.guestFrameBurst, now_);
  connection.bytes = net::TokenBucket(limits_.guestBytesPerSecond, limits_.guestByteBurst, now_);
  log(RelayEvent::Kind::kGuestJoined, id, connection, {});
  send(game.host, net::GuestOpened{guest, connection.address});
  send(id, net::RelayReady{});
}

void RelayCore::fromHost(ConnId id, std::uint8_t type, const net::Bytes &content) {
  const auto message = net::decodeRelay(type, content);
  if (message) {
    const Game &game = games_.at(connections_.at(id).game);
    // A guest number that is not there is no fault: the guest may just have gone.
    if (const auto *frame = std::get_if<net::GuestFrame>(&*message)) {
      const auto guest = game.guests.find(frame->guest);
      if (guest != game.guests.end())
        link_.send(guest->second, frame->frame);
      return;
    }
    if (const auto *closed = std::get_if<net::GuestClosed>(&*message)) {
      const auto guest = game.guests.find(closed->guest);
      if (guest != game.guests.end())
        drop(guest->second, "Closed by the host.", false);
      return;
    }
    if (const auto *ping = std::get_if<net::RelayPing>(&*message)) {
      send(id, net::RelayPong{ping->value});
      return;
    }
    if (std::holds_alternative<net::RelayPong>(*message))
      return;
  }
  drop(id, "Not a message of a host.");
}

void RelayCore::timers() {
  std::vector<std::pair<ConnId, const char *>> ending;
  for (const auto &entry : connections_) {
    const Connection &c = entry.second;
    if (c.role == Role::kNew && now_ - c.opened > limits_.firstMessageMs)
      ending.emplace_back(entry.first, "No first message.");
    else if (now_ - c.heard > limits_.silentMs)
      ending.emplace_back(entry.first, "Silent too long.");
  }
  for (auto &entry : games_) {
    Game &game = entry.second;
    if (now_ - game.opened > limits_.gameLifeMs) {
      ending.emplace_back(game.host, "The game is too old.");
    } else if (now_ - game.pinged >= limits_.pingMs) {
      game.pinged = now_;
      send(game.host, net::RelayPing{static_cast<std::uint32_t>(now_)});
    }
  }
  for (const auto &end : ending)
    drop(end.first, end.second);
  forget(wrong_codes_, now_, limits_.wrongCodesWindowMs);
  forget(wrong_keys_, now_, limits_.wrongKeysWindowMs);
}

bool RelayCore::refusedNow(const WrongMap &map, const std::string &from) const {
  const auto found = map.find(from);
  return found != map.end() && now_ < found->second.refusedUntil;
}

void RelayCore::countWrong(
    WrongMap &map,
    const std::string &from,
    std::uint32_t most,
    std::uint64_t windowMs,
    std::uint64_t refusedMs) {
  if (map.size() >= kWrongAddresses && map.find(from) == map.end())
    map.erase(map.begin());
  Wrong &wrong = map[from];
  const std::uint64_t now = now_;
  wrong.times.erase(
      std::remove_if(
          wrong.times.begin(),
          wrong.times.end(),
          [now, windowMs](std::uint64_t at) { return now - at >= windowMs; }),
      wrong.times.end());
  wrong.times.push_back(now);
  if (wrong.times.size() >= most) {
    wrong.refusedUntil = now + refusedMs;
    wrong.times.clear();
  }
}

// Removes the addresses that are neither refused nor have a wrong attempt in the window.
void RelayCore::forget(WrongMap &map, std::uint64_t nowMs, std::uint64_t windowMs) {
  for (auto it = map.begin(); it != map.end();) {
    const Wrong &wrong = it->second;
    const bool recent = !wrong.times.empty() && nowMs - wrong.times.back() < windowMs;
    if (!recent && nowMs >= wrong.refusedUntil)
      it = map.erase(it);
    else
      ++it;
  }
}

} // namespace eos::relay
