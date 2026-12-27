#include "RelayLink.hpp"

#include <utility>
#include <variant>

#include "wire/Frame.hpp"

namespace eos::net {

namespace {

// More guests at once than any host takes; above it a new one is closed at once.
constexpr std::size_t kGuests = 4 * limits::kConnectionsPerHost;

constexpr const char *kUnreadable = "The relay sent a message that could not be read.";
constexpr const char *kNoAnswer = "The relay does not answer.";
constexpr const char *kLostText = "The connection to the relay is lost.";

LinkEvent makeEvent(LinkEvent::Kind kind, ConnId id, std::string peer = {}, Bytes frame = {}) {
  LinkEvent event;
  event.kind = kind;
  event.id = id;
  event.peer = std::move(peer);
  event.frame = std::move(frame);
  return event;
}

std::optional<RelayMessage> readRelay(const Bytes &whole, std::uint32_t limit) {
  const auto frame = unframe(whole, limit);
  if (!frame)
    return std::nullopt;
  return decodeRelay(frame->type, frame->content);
}

} // namespace

RelayHostLink::RelayHostLink(OpenRelay open, std::string key, std::string code)
    : open_(std::move(open)), key_(std::move(key)), code_(std::move(code)) {
  // The relay takes no other key, and a longer one could not be sent.
  if (key_.size() < kRelayKeyMin || key_.size() > kRelayKeyMax) {
    state_ = State::kWrongKey;
    text_ = kRelayWrongKey;
  }
}

void RelayHostLink::poll(std::vector<LinkEvent> &events) {
  if (state_ == State::kStopped) {
    if (dial_.link) {
      std::vector<LinkEvent> ignored;
      dial_.link->poll(ignored);
    }
  } else if (state_ != State::kWrongKey && !code_.empty()) {
    if (!dial_.link && now_ >= retry_)
      open();
    if (dial_.link) {
      std::vector<LinkEvent> inner;
      dial_.link->poll(inner);
      for (const LinkEvent &event : inner) {
        if (!dial_.link)
          break; // given up: the rest belongs to the old connection
        handle(event);
      }
    }
    if (dial_.link) {
      if (state_ != State::kOpen) {
        if (now_ >= started_ + kRelayAnswerMs) {
          const std::string error = dial_.error ? dial_.error() : std::string{};
          lose(State::kLost, error.empty() ? kNoAnswer : error);
        }
      } else if (now_ >= heard_ + limits::kSilentMs) {
        lose(State::kLost, kNoAnswer);
      } else if (now_ >= pinged_ + limits::kPingMs) {
        pinged_ = now_;
        toRelay(RelayPing{static_cast<std::uint32_t>(now_)});
      }
    }
  }
  for (LinkEvent &event : pending_)
    events.push_back(std::move(event));
  pending_.clear();
}

void RelayHostLink::open() {
  state_ = State::kConnecting;
  text_ = "connecting";
  started_ = now_;
  connection_.reset();
  dial_ = open_();
  if (!dial_.link) {
    const std::string error = dial_.error ? dial_.error() : std::string{};
    lose(State::kLost, error.empty() ? kLostText : error);
  }
}

void RelayHostLink::handle(const LinkEvent &event) {
  switch (event.kind) {
  case LinkEvent::Kind::kOpened:
    connection_ = event.id;
    toRelay(RelayHost{kRelayProtocol, key_, code_});
    break;
  case LinkEvent::Kind::kFrame:
    heard_ = now_;
    frame(event.frame);
    break;
  case LinkEvent::Kind::kClosed: {
    const std::string error = dial_.error ? dial_.error() : std::string{};
    connection_.reset(); // already closed
    lose(State::kLost, error.empty() ? kLostText : error);
    break;
  }
  }
}

void RelayHostLink::frame(const Bytes &whole) {
  const auto message = readRelay(whole, kRelayToHostFrame);
  if (!message) {
    unreadable();
    return;
  }
  if (const auto *ping = std::get_if<RelayPing>(&*message)) {
    toRelay(RelayPong{ping->value});
  } else if (std::holds_alternative<RelayPong>(*message)) {
    // Heard: nothing more.
  } else if (const auto *no = std::get_if<RelayRefused>(&*message)) {
    refused(no->text);
  } else if (std::holds_alternative<RelayReady>(*message)) {
    if (state_ != State::kConnecting) {
      unreadable();
      return;
    }
    state_ = State::kOpen;
    text_ = "open";
    pinged_ = now_;
  } else if (state_ != State::kOpen) {
    unreadable();
  } else if (const auto *opened = std::get_if<GuestOpened>(&*message)) {
    if (!used_.insert(opened->guest).second) {
      unreadable(); // a number is not used twice
    } else if (guests_.size() >= kGuests) {
      toRelay(GuestClosed{opened->guest});
    } else {
      const ConnId id = next_++;
      guests_.emplace(opened->guest, id);
      numbers_.emplace(id, opened->guest);
      pending_.push_back(makeEvent(LinkEvent::Kind::kOpened, id, opened->address));
    }
  } else if (const auto *closed = std::get_if<GuestClosed>(&*message)) {
    // A number that is not open was closed by us while this was on the way.
    const auto found = guests_.find(closed->guest);
    if (found != guests_.end()) {
      pending_.push_back(makeEvent(LinkEvent::Kind::kClosed, found->second));
      numbers_.erase(found->second);
      guests_.erase(found);
    }
  } else if (const auto *data = std::get_if<GuestFrame>(&*message)) {
    const auto found = guests_.find(data->guest);
    if (!unframe(data->frame, limits::kClientFrame))
      unreadable();
    else if (found != guests_.end())
      pending_.push_back(makeEvent(LinkEvent::Kind::kFrame, found->second, {}, data->frame));
  } else {
    unreadable(); // what only a host or a guest sends
  }
}

void RelayHostLink::refused(const std::string &text) {
  if (text == kRelayWrongKey) {
    lose(State::kWrongKey, text);
  } else if (text == kRelayCodeInUse) {
    lose(State::kCodeInUse, text);
    code_in_use_ = true;
  } else {
    lose(State::kLost, text);
  }
}

void RelayHostLink::unreadable() {
  lose(State::kLost, kUnreadable);
}

void RelayHostLink::lose(State state, const std::string &text) {
  if (dial_.link && connection_)
    dial_.link->close(*connection_);
  dial_ = {};
  connection_.reset();
  for (const auto &[number, id] : guests_)
    pending_.push_back(makeEvent(LinkEvent::Kind::kClosed, id));
  guests_.clear();
  numbers_.clear();
  used_.clear();
  state_ = state;
  text_ = text;
  retry_ = now_ + kRelayRetryMs;
}

void RelayHostLink::toRelay(const RelayMessage &message) {
  if (dial_.link && connection_)
    dial_.link->send(*connection_, relayFrame(message));
}

void RelayHostLink::send(ConnId id, const Bytes &frame) {
  const auto found = numbers_.find(id);
  if (state_ == State::kOpen && found != numbers_.end())
    toRelay(GuestFrame{found->second, frame});
}

void RelayHostLink::close(ConnId id) {
  const auto found = numbers_.find(id);
  if (found == numbers_.end())
    return;
  toRelay(GuestClosed{found->second});
  guests_.erase(found->second);
  numbers_.erase(found);
}

bool RelayHostLink::takeCodeInUse() noexcept {
  const bool taken = code_in_use_ && new_codes_ < kRelayNewCodes;
  code_in_use_ = false;
  return taken;
}

void RelayHostLink::setCode(const std::string &code) {
  if (state_ == State::kStopped || state_ == State::kWrongKey)
    return;
  if (!code_.empty())
    ++new_codes_;
  code_ = code;
  code_in_use_ = false;
  lose(State::kConnecting, "connecting");
  retry_ = now_;
}

void RelayHostLink::stop() {
  if (dial_.link && connection_)
    dial_.link->close(*connection_);
  else
    dial_ = {}; // still connecting: nothing to send
  connection_.reset();
  guests_.clear();
  numbers_.clear();
  pending_.clear();
  state_ = State::kStopped;
  text_.clear();
}

RelayGuestLink::RelayGuestLink(OpenRelay open, std::string code)
    : open_(std::move(open)), code_(std::move(code)) {}

std::string RelayGuestLink::errorOr(const char *text) const {
  const std::string error = dial_.error ? dial_.error() : std::string{};
  return error.empty() ? std::string(text) : error;
}

void RelayGuestLink::poll(std::vector<LinkEvent> &events) {
  if (state_ == State::kClosed) {
    if (dial_.link) {
      std::vector<LinkEvent> ignored;
      dial_.link->poll(ignored);
    }
    return;
  }
  if (!dialed_) {
    dialed_ = true;
    started_ = now_;
    // No relay has a game under a code of another length, and it could not be sent.
    if (code_.size() != kRelayCodeLength) {
      fail(kRelayNoGame, events);
      return;
    }
    dial_ = open_();
    if (!dial_.link) {
      fail(errorOr(kLostText), events);
      return;
    }
  }
  std::vector<LinkEvent> inner;
  dial_.link->poll(inner);
  for (const LinkEvent &event : inner) {
    if (state_ == State::kClosed)
      break;
    handle(event, events);
  }
  if (state_ == State::kConnecting && now_ >= started_ + kRelayAnswerMs)
    fail(errorOr(kNoAnswer), events);
}

void RelayGuestLink::handle(const LinkEvent &event, std::vector<LinkEvent> &events) {
  switch (event.kind) {
  case LinkEvent::Kind::kOpened:
    connection_ = event.id;
    peer_ = event.peer;
    dial_.link->send(event.id, relayFrame(RelayJoin{kRelayProtocol, code_}));
    break;
  case LinkEvent::Kind::kFrame: {
    const auto frame = unframe(event.frame, limits::kHostFrame);
    if (!frame) {
      fail(kUnreadable, events);
      break;
    }
    const bool refusal = frame->type == static_cast<std::uint8_t>(RelayType::kRefused);
    if (state_ == State::kOpen && !refusal) {
      events.push_back(makeEvent(LinkEvent::Kind::kFrame, kConnection, peer_, event.frame));
      break;
    }
    const auto message = decodeRelay(frame->type, frame->content);
    if (const auto *no = message ? std::get_if<RelayRefused>(&*message) : nullptr) {
      fail(no->text, events);
    } else if (message && std::holds_alternative<RelayReady>(*message)) {
      state_ = State::kOpen;
      text_ = "open";
      events.push_back(makeEvent(LinkEvent::Kind::kOpened, kConnection, peer_));
    } else {
      fail(kUnreadable, events);
    }
    break;
  }
  case LinkEvent::Kind::kClosed:
    connection_.reset(); // already closed
    fail(errorOr(kLostText), events);
    break;
  }
}

void RelayGuestLink::fail(const std::string &text, std::vector<LinkEvent> &events) {
  text_ = text;
  if (dial_.link && connection_)
    dial_.link->close(*connection_);
  connection_.reset();
  state_ = State::kClosed;
  events.push_back(makeEvent(LinkEvent::Kind::kClosed, kConnection, peer_));
}

void RelayGuestLink::send(ConnId id, const Bytes &frame) {
  if (id == kConnection && state_ == State::kOpen && dial_.link && connection_)
    dial_.link->send(*connection_, frame);
}

void RelayGuestLink::close(ConnId id) {
  if (id != kConnection || state_ == State::kClosed)
    return;
  if (dial_.link && connection_)
    dial_.link->close(*connection_);
  else
    dial_ = {}; // still connecting: nothing to send
  connection_.reset();
  state_ = State::kClosed;
  dialed_ = true;
  text_.clear();
}

} // namespace eos::net
