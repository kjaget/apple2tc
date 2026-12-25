#include "LanList.hpp"

#include <algorithm>
#include <random>

namespace eos::net {

namespace {

constexpr std::array<std::uint8_t, 4> kLanMagic = {'E', 'O', 'S', 'L'};
constexpr std::uint8_t kQuestion = 1;
constexpr std::uint8_t kAnswer = 2;
constexpr std::uint32_t kLoopback = 0x7F000001U;
// Longer than any question or answer: what fills it is too long.
constexpr std::size_t kDatagram = 512;
constexpr int kDatagramsPerPoll = 64;

// Reads the waiting datagrams and gives each to use.
template <typename Use>
void receiveAll(const sock::Socket &socket, Use use) {
  if (!socket.valid())
    return;
  std::array<std::uint8_t, kDatagram> buffer;
  for (int i = 0; i < kDatagramsPerPoll; ++i) {
    std::size_t count = 0;
    sock::Address from;
    const sock::Io io = sock::receiveFrom(socket, buffer.data(), buffer.size(), count, from);
    if (io == sock::Io::kWouldBlock)
      break;
    // kClosed concerns one datagram (Windows: too long, or a port was unreachable).
    if (io == sock::Io::kOk)
      use(Bytes(buffer.begin(), buffer.begin() + static_cast<std::ptrdiff_t>(count)), from);
  }
}

} // namespace

Bytes encodeLanQuestion(std::uint32_t nonce, std::size_t filling) {
  Writer out;
  out.raw(kLanMagic);
  out.u8(kQuestion);
  out.u32(nonce);
  Bytes data = out.take();
  data.resize(data.size() + filling, 0);
  return data;
}

std::optional<std::uint32_t> readLanQuestion(const Bytes &data) {
  if (data.size() < kLanQuestionHeader || data.size() > kLanQuestionHeader + kLanFilling)
    return std::nullopt;
  Reader in(data);
  const auto magic = in.raw<4>();
  const std::uint8_t kind = in.u8();
  const std::uint32_t nonce = in.u32();
  if (!in.ok() || magic != kLanMagic || kind != kQuestion)
    return std::nullopt;
  return nonce;
}

Bytes encodeLanAnswer(std::uint32_t nonce, const LanInfo &info) {
  Writer out;
  out.raw(kLanMagic);
  out.u8(kAnswer);
  out.u32(nonce);
  out.u16(info.protocol);
  out.raw(info.fingerprint);
  out.u16(info.tcpPort);
  out.u8(info.mission);
  out.u8(info.openSeats);
  out.u8(info.phase);
  out.text(info.name);
  return out.take();
}

std::optional<LanInfo> readLanAnswer(const Bytes &data, std::uint32_t nonce) {
  Reader in(data);
  const auto magic = in.raw<4>();
  const std::uint8_t kind = in.u8();
  const std::uint32_t got = in.u32();
  LanInfo info;
  info.protocol = in.u16();
  info.fingerprint = in.raw<8>();
  info.tcpPort = in.u16();
  info.mission = in.u8();
  info.openSeats = in.u8();
  info.phase = in.u8();
  info.name = in.text(0, kLanNameMax);
  if (!in.complete() || magic != kLanMagic || kind != kAnswer || got != nonce ||
      info.tcpPort == 0 || info.mission >= 7 || info.openSeats > 4 || info.phase > 2)
    return std::nullopt;
  return info;
}

LanHost::LanHost(std::uint16_t port) {
  socket_ = sock::openUdp(port, error_);
  port_ = sock::localPort(socket_);
}

void LanHost::setInfo(const LanInfo &info) {
  info_ = info;
  if (info_->name.size() > kLanNameMax)
    info_->name.resize(kLanNameMax);
  for (char &c : info_->name) {
    if (c < 0x20 || c > 0x7E)
      c = '?';
  }
}

void LanHost::poll(std::uint64_t nowMs) {
  if (!answers_)
    answers_.emplace(kLanAnswersPerSecond, kLanAnswersPerSecond, nowMs);
  receiveAll(socket_, [this, nowMs](const Bytes &data, const sock::Address &from) {
    const std::optional<std::uint32_t> nonce = readLanQuestion(data);
    if (!nonce || !info_)
      return;
    const Bytes answer = encodeLanAnswer(*nonce, *info_);
    if (answer.size() <= data.size() && answers_->take(nowMs))
      sock::sendTo(socket_, from, answer);
  });
}

LanSearch::LanSearch(std::uint16_t port, bool loopbackOnly)
    : port_(port), loopback_only_(loopbackOnly) {
  socket_ = sock::openUdp(0, error_);
  std::random_device random;
  nonce_ = static_cast<std::uint32_t>(random());
}

void LanSearch::ask() {
  const Bytes question = encodeLanQuestion(nonce_);
  std::vector<std::uint32_t> targets{kLoopback};
  own_.clear();
  if (!loopback_only_) {
    targets.push_back(0xFFFFFFFFU);
    for (const sock::Interface &entry : sock::ipv4Interfaces()) {
      own_.push_back(entry.address);
      if (entry.broadcast != 0 &&
          std::find(targets.begin(), targets.end(), entry.broadcast) == targets.end())
        targets.push_back(entry.broadcast);
    }
  }
  // A target that cannot be sent to (no network) is left out without a word.
  for (const std::uint32_t target : targets)
    sock::sendTo(socket_, sock::ipv4Address(target, port_), question);
}

void LanSearch::poll(std::uint64_t nowMs) {
  if (!socket_.valid())
    return;
  if (!next_ask_ms_ || nowMs >= *next_ask_ms_) {
    ask();
    next_ask_ms_ = nowMs + kLanAskMs;
  }
  receiveAll(socket_, [this, nowMs](const Bytes &data, const sock::Address &from) {
    const std::optional<LanInfo> info = readLanAnswer(data, nonce_);
    if (!info)
      return;
    std::string address = sock::hostText(from);
    // This machine answers on several of its addresses: list it once.
    for (const std::uint32_t own : own_) {
      if (address == sock::hostText(sock::ipv4Address(own, 0)))
        address = sock::hostText(sock::ipv4Address(kLoopback, 0));
    }
    for (LanGame &game : games_) {
      if (game.address == address && game.info.tcpPort == info->tcpPort) {
        game.info = *info;
        game.seenMs = nowMs;
        return;
      }
    }
    if (games_.size() < kLanGamesMax)
      games_.push_back(LanGame{address, *info, nowMs});
  });
  games_.erase(
      std::remove_if(
          games_.begin(),
          games_.end(),
          [nowMs](const LanGame &game) { return nowMs >= game.seenMs + kLanDropMs; }),
      games_.end());
}

} // namespace eos::net
