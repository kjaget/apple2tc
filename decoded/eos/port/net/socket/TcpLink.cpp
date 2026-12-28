#include "TcpLink.hpp"

#include <array>
#include <atomic>
#include <system_error>
#include <thread>
#include <utility>

#include "../wire/Frame.hpp"
#include "Socket.hpp"

namespace eos::net {

namespace {

using Clock = std::chrono::steady_clock;

// A closed connection gets this long to send what waits.
constexpr auto kDrainTime = std::chrono::seconds(10);
// Read at most this many buffers of one connection in one poll: a flood does not hold it.
constexpr int kReadsPerPoll = 8;
constexpr std::size_t kReadBuffer = 32 * 1024;

LinkEvent makeEvent(LinkEvent::Kind kind, ConnId id, const std::string &peer, Bytes frame = {}) {
  LinkEvent event;
  event.kind = kind;
  event.id = id;
  event.frame = std::move(frame);
  event.peer = peer;
  return event;
}

} // namespace

class TcpStream {
public:
  TcpStream(
      sock::Socket socket,
      std::uint32_t receiveLimit,
      std::string peer,
      std::size_t outbound = limits::kOutboundBytes)
      : socket_(std::move(socket)),
        splitter_(receiveLimit),
        peer_(std::move(peer)),
        outbound_(outbound) {}

  void setLimits(std::uint32_t receiveFrame, std::size_t outbound) {
    splitter_.setLimit(receiveFrame);
    outbound_ = outbound;
  }

  [[nodiscard]] const std::string &peer() const noexcept {
    return peer_;
  }
  [[nodiscard]] bool closing() const noexcept {
    return closing_;
  }
  // Only for a closing stream: the earlier close(), the earlier the deadline.
  [[nodiscard]] Clock::time_point drainDeadline() const noexcept {
    return drain_deadline_;
  }

  void queue(const Bytes &frame) {
    if (closing_ || broken_ || write_failed_)
      return;
    if (out_.size() - sent_ + frame.size() > outbound_) {
      // A full queue ends the connection; the next poll reports it.
      broken_ = true;
      socket_.close();
      out_.clear();
      sent_ = 0;
      return;
    }
    out_.insert(out_.end(), frame.begin(), frame.end());
    flush();
  }

  void close() {
    closing_ = true;
    drain_deadline_ = Clock::now() + kDrainTime;
    flush();
  }

  // False when the stream is finished and is to be removed.
  bool poll(ConnId id, std::vector<LinkEvent> &events) {
    if (closing_)
      return drain();
    if (broken_)
      return closed(id, events);
    std::array<std::uint8_t, kReadBuffer> buffer;
    bool idle = false;
    for (int i = 0; i < kReadsPerPoll && !idle; ++i) {
      std::size_t count = 0;
      switch (sock::receiveSome(socket_, buffer.data(), buffer.size(), count)) {
      case sock::Io::kOk: {
        std::vector<Frame> frames;
        const bool good = splitter_.add(buffer.data(), count, frames);
        for (const Frame &frame : frames) {
          events.push_back(makeEvent(
              LinkEvent::Kind::kFrame, id, peer_, encodeFrame(frame.type, frame.content)));
        }
        if (!good)
          return closed(id, events);
        break;
      }
      case sock::Io::kWouldBlock:
        idle = true;
        break;
      case sock::Io::kClosed:
        return closed(id, events);
      }
    }
    flush();
    // A send that failed ends the connection once what had arrived is read.
    if (write_failed_ && idle)
      return closed(id, events);
    return true;
  }

private:
  bool closed(ConnId id, std::vector<LinkEvent> &events) {
    events.push_back(makeEvent(LinkEvent::Kind::kClosed, id, peer_));
    socket_.close();
    return false;
  }

  void flush() {
    while (!write_failed_ && sent_ < out_.size()) {
      std::size_t count = 0;
      const sock::Io io = sock::sendSome(socket_, out_.data() + sent_, out_.size() - sent_, count);
      if (io == sock::Io::kClosed) {
        write_failed_ = true;
        break;
      }
      if (io == sock::Io::kWouldBlock || count == 0)
        break;
      sent_ += count;
    }
    if (write_failed_ || sent_ == out_.size()) {
      out_.clear();
      sent_ = 0;
    } else if (sent_ >= kReadBuffer && sent_ >= out_.size() / 2) {
      out_.erase(out_.begin(), out_.begin() + static_cast<std::ptrdiff_t>(sent_));
      sent_ = 0;
    }
  }

  // After close(): send what waits, end our direction, and read until the peer ends its own.
  // Closing with unread input would reset the connection and could lose what was sent.
  bool drain() {
    if (broken_ || Clock::now() >= drain_deadline_)
      return false;
    flush();
    if (write_failed_)
      return false;
    if (out_.empty() && !shut_) {
      sock::shutdownSend(socket_);
      shut_ = true;
    }
    std::array<std::uint8_t, kReadBuffer> buffer;
    for (int i = 0; i < kReadsPerPoll; ++i) {
      std::size_t count = 0;
      const sock::Io io = sock::receiveSome(socket_, buffer.data(), buffer.size(), count);
      if (io == sock::Io::kWouldBlock)
        break;
      if (io == sock::Io::kClosed)
        return !out_.empty();
    }
    return true;
  }

  sock::Socket socket_;
  FrameSplitter splitter_;
  std::string peer_;
  std::size_t outbound_; // at most this many bytes wait
  Bytes out_; // out_[sent_..] waits to be sent
  std::size_t sent_{};
  Clock::time_point drain_deadline_{};
  bool closing_{};
  bool shut_{};
  bool broken_{};
  bool write_failed_{};
};

std::optional<Target> parseTarget(const std::string &text, std::uint16_t defaultPort) {
  Target target;
  target.port = defaultPort;
  std::string port;
  bool hasPort = false;
  if (!text.empty() && text.front() == '[') {
    const std::size_t end = text.find(']');
    if (end == std::string::npos)
      return std::nullopt;
    target.host = text.substr(1, end - 1);
    if (end + 1 < text.size()) {
      if (text[end + 1] != ':')
        return std::nullopt;
      port = text.substr(end + 2);
      hasPort = true;
    }
  } else {
    const std::size_t colon = text.find(':');
    // Two or more colons: an IPv6 address without a port.
    if (colon != std::string::npos && text.find(':', colon + 1) == std::string::npos) {
      target.host = text.substr(0, colon);
      port = text.substr(colon + 1);
      hasPort = true;
    } else {
      target.host = text;
    }
  }
  if (target.host.empty() || target.host.size() > 253)
    return std::nullopt;
  for (const char c : target.host) {
    if (c <= 0x20 || c > 0x7E || c == '[' || c == ']')
      return std::nullopt;
  }
  if (hasPort) {
    if (port.empty() || port.size() > 5)
      return std::nullopt;
    std::uint32_t value = 0;
    for (const char c : port) {
      if (c < '0' || c > '9')
        return std::nullopt;
      value = value * 10 + static_cast<std::uint32_t>(c - '0');
    }
    if (value == 0 || value > 65535)
      return std::nullopt;
    target.port = static_cast<std::uint16_t>(value);
  }
  return target;
}

struct TcpListener::Listening {
  sock::Socket socket;
};

TcpListener::TcpListener(std::uint16_t port, std::uint32_t receiveLimit)
    : TcpListener(ListenOptions{{}, port, receiveLimit}) {}

TcpListener::TcpListener(const ListenOptions &options)
    : listening_(std::make_unique<Listening>()),
      receive_limit_(options.receiveLimit),
      connections_(options.connections),
      outbound_(options.outbound) {
  listening_->socket = sock::listenTcp(options.address, options.port, error_);
  port_ = sock::localPort(listening_->socket);
}

TcpListener::~TcpListener() = default;

bool TcpListener::ok() const noexcept {
  return listening_->socket.valid();
}

void TcpListener::poll(std::vector<LinkEvent> &events) {
  for (auto it = streams_.begin(); it != streams_.end();) {
    if (it->second->poll(it->first, events))
      ++it;
    else
      it = streams_.erase(it);
  }
  if (!ok())
    return;
  std::size_t open = 0;
  for (const auto &entry : streams_)
    open += entry.second->closing() ? 0 : 1;
  // Bounded, so that a stream of connections does not hold the poll.
  for (std::size_t i = 0; i < kStreamsPerConnection * connections_; ++i) {
    sock::Address peer;
    sock::Socket socket = sock::acceptTcp(listening_->socket, peer);
    if (!socket.valid())
      break;
    if (open >= connections_)
      continue; // the socket closes here
    if (streams_.size() >= kStreamsPerConnection * connections_ && !dropLongestClosing())
      continue;
    const ConnId id = next_++;
    auto stream = std::make_unique<TcpStream>(
        std::move(socket), receive_limit_, sock::hostText(peer), outbound_);
    events.push_back(makeEvent(LinkEvent::Kind::kOpened, id, stream->peer()));
    streams_.emplace(id, std::move(stream));
    ++open;
  }
}

bool TcpListener::dropLongestClosing() {
  auto longest = streams_.end();
  // In the order of the ids, so of two closed at the same instant the smaller id goes.
  for (auto it = streams_.begin(); it != streams_.end(); ++it) {
    if (it->second->closing() &&
        (longest == streams_.end() ||
         it->second->drainDeadline() < longest->second->drainDeadline()))
      longest = it;
  }
  if (longest == streams_.end())
    return false;
  streams_.erase(longest);
  return true;
}

void TcpListener::send(ConnId id, const Bytes &frame) {
  const auto it = streams_.find(id);
  if (it != streams_.end())
    it->second->queue(frame);
}

void TcpListener::close(ConnId id) {
  const auto it = streams_.find(id);
  if (it != streams_.end() && !it->second->closing())
    it->second->close();
}

void TcpListener::setLimits(ConnId id, std::uint32_t receiveFrame, std::size_t outbound) {
  const auto it = streams_.find(id);
  if (it != streams_.end())
    it->second->setLimits(receiveFrame, outbound);
}

namespace {

// Shared with the lookup thread, which may outlive the connection.
struct Lookup {
  std::atomic<bool> done{false};
  std::vector<sock::Address> addresses; // written before done
  std::vector<sock::Address> from; // written before done
};

} // namespace

struct TcpConnection::Attempt {
  std::shared_ptr<Lookup> lookup;
  std::size_t next{}; // the next address to try
  sock::Socket socket;
  std::string peer;
  Clock::time_point deadline{}; // for the address being tried
  sock::Connect last{sock::Connect::kFailed};
};

TcpConnection::TcpConnection(
    const std::string &target,
    std::uint32_t receiveLimit,
    std::uint64_t timeoutMs,
    const std::string &from)
    : attempt_(std::make_unique<Attempt>()),
      receive_limit_(receiveLimit),
      deadline_(Clock::now() + std::chrono::milliseconds(timeoutMs)),
      name_(target) {
  const std::optional<Target> parsed = parseTarget(target);
  if (!parsed) {
    fail("\"" + name_ + "\" is not an address. Use name, name:port or [address]:port.");
    return;
  }
  sock::startup();
  attempt_->lookup = std::make_shared<Lookup>();
  try {
    std::thread([lookup = attempt_->lookup, host = parsed->host, port = parsed->port, from] {
      lookup->addresses = sock::lookup(host, port);
      if (!from.empty()) {
        lookup->from = sock::lookup(from, 0);
        // An address that cannot be connected from must not be replaced by another.
        if (lookup->from.empty())
          lookup->addresses.clear();
      }
      lookup->done.store(true, std::memory_order_release);
    }).detach();
  } catch (const std::system_error &) {
    fail("Could not connect to " + name_ + ".");
  }
}

TcpConnection::~TcpConnection() = default;

void TcpConnection::fail(const std::string &text) {
  error_ = text;
  state_ = State::kFailed; // the next poll reports kClosed
  attempt_->socket.close();
}

// Tries the next address; with none left, fails with the reason of the last one.
void TcpConnection::connectNext() {
  Attempt &a = *attempt_;
  const std::vector<sock::Address> &addresses = a.lookup->addresses;
  while (a.next < addresses.size()) {
    const sock::Address &to = addresses[a.next++];
    a.peer = sock::hostText(to);
    // Each address left gets an equal share of the time left.
    const auto left = deadline_ - Clock::now();
    a.deadline = Clock::now() + left / static_cast<int>(addresses.size() - a.next + 1);
    const sock::Connect result = sock::connectTcp(to, a.socket, a.lookup->from);
    if (result == sock::Connect::kPending || result == sock::Connect::kDone) {
      state_ = State::kConnecting;
      return;
    }
    // A refusal says the most: the machine is there.
    if (a.last != sock::Connect::kRefused)
      a.last = result;
  }
  switch (a.last) {
  case sock::Connect::kRefused:
    fail(name_ + " refused the connection. Is the game open there?");
    break;
  case sock::Connect::kUnreachable:
    fail(name_ + " cannot be reached.");
    break;
  case sock::Connect::kTimedOut:
    fail("No answer from " + name_ + ".");
    break;
  default:
    fail("Could not connect to " + name_ + ".");
    break;
  }
}

void TcpConnection::poll(std::vector<LinkEvent> &events) {
  if (state_ == State::kLookup) {
    if (Clock::now() >= deadline_) {
      fail("No answer from " + name_ + ".");
    } else if (attempt_->lookup->done.load(std::memory_order_acquire)) {
      if (attempt_->lookup->addresses.empty())
        fail("The name \"" + name_ + "\" was not found.");
      else
        connectNext();
    }
  }
  if (state_ == State::kConnecting) {
    Attempt &a = *attempt_;
    sock::Connect result = sock::connectResult(a.socket);
    if (result == sock::Connect::kPending && Clock::now() >= a.deadline)
      result = sock::Connect::kTimedOut;
    if (result == sock::Connect::kDone) {
      stream_ = std::make_unique<TcpStream>(std::move(a.socket), receive_limit_, a.peer);
      state_ = State::kOpen;
      events.push_back(makeEvent(LinkEvent::Kind::kOpened, kConnection, a.peer));
    } else if (result != sock::Connect::kPending) {
      a.socket.close();
      if (a.last != sock::Connect::kRefused)
        a.last = result;
      connectNext();
    }
  }
  if (state_ == State::kFailed) {
    events.push_back(makeEvent(LinkEvent::Kind::kClosed, kConnection, attempt_->peer));
    state_ = State::kDone;
    return;
  }
  if (stream_) {
    const bool closing = stream_->closing();
    if (!stream_->poll(kConnection, events)) {
      if (!closing)
        error_ = "The connection to " + name_ + " was lost.";
      stream_.reset();
      state_ = State::kDone;
    }
  }
}

void TcpConnection::send(ConnId id, const Bytes &frame) {
  if (id == kConnection && stream_)
    stream_->queue(frame);
}

void TcpConnection::close(ConnId id) {
  if (id != kConnection)
    return;
  if (stream_) {
    if (!stream_->closing())
      stream_->close();
    return;
  }
  attempt_->socket.close();
  state_ = State::kDone;
}

} // namespace eos::net
