// Hostile input (P17 T3). Deterministic: for one sample of each message and of each move code,
// every shortened form, every form with one byte more (each value), every byte replaced by 0, 1,
// 0x7F, 0x80 and 0xFF; then 300000 samples with 1 to 8 random changes (std::mt19937, fixed seed).
// No fault, and whatever is accepted encodes to exactly the same bytes. Then frames and the links
// that carry them, and the token bucket.
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "../net/Messages.hpp"
#include "../net/Move.hpp"
#include "../net/wire/Frame.hpp"
#include "../net/wire/Limits.hpp"
#include "../net/wire/MemoryLink.hpp"
#include "../net/wire/RelayMessages.hpp"
#include "NetSamples.hpp"
#include "Require.hpp"

namespace {

using eos::net::Bytes;
using eos::net::Message;
using eos::net::Move;

struct Sample {
  std::uint8_t type; // for a message; for a move, the move code is not a frame type
  bool isMove;
  Bytes content;
  bool isRelay{}; // a message of the relay
};

struct Tally {
  std::size_t accepted{};
  std::size_t rejected{};
  std::uint64_t digest{1469598103934665603ULL}; // FNV-1a over the accepted contents
};

void mix(Tally &tally, const Bytes &content) {
  for (std::uint8_t byte : content) {
    tally.digest ^= byte;
    tally.digest *= 1099511628211ULL;
  }
}

// A message, a relay message or a move, given its bytes: accepted only when it encodes back to the
// same bytes.
void check(const Sample &sample, Tally &tally) {
  if (sample.isMove) {
    eos::net::Reader in(sample.content);
    const auto move = eos::net::readMove(in);
    if (!move || !in.complete()) {
      ++tally.rejected;
      return;
    }
    eos::net::Writer out;
    eos::net::writeMove(out, *move);
    EOS_REQUIRE(out.bytes() == sample.content);
  } else if (sample.isRelay) {
    const auto message = eos::net::decodeRelay(sample.type, sample.content);
    if (!message) {
      ++tally.rejected;
      return;
    }
    EOS_REQUIRE(static_cast<std::uint8_t>(eos::net::typeOf(*message)) == sample.type);
    EOS_REQUIRE(eos::net::encodeRelay(*message) == sample.content);
  } else {
    const auto message = eos::net::decode(sample.type, sample.content);
    if (!message) {
      ++tally.rejected;
      return;
    }
    EOS_REQUIRE(static_cast<std::uint8_t>(eos::net::typeOf(*message)) == sample.type);
    EOS_REQUIRE(eos::net::encode(*message) == sample.content);
  }
  ++tally.accepted;
  mix(tally, sample.content);
}

std::vector<Sample> samples() {
  const std::vector<Move> allMoves = eos::checks::net_samples::sampleMoves();
  const std::vector<Message> allMessages = eos::checks::net_samples::sampleMessages(allMoves);
  std::vector<Sample> out;
  for (const Message &message : allMessages) {
    out.push_back(
        {static_cast<std::uint8_t>(eos::net::typeOf(message)), false, eos::net::encode(message)});
  }
  for (const Move &move : allMoves) {
    eos::net::Writer writer;
    eos::net::writeMove(writer, move);
    out.push_back({0, true, writer.take()});
  }
  const std::string key = "0123456789abcdef";
  const eos::net::RelayMessage relayed[] = {
      eos::net::RelayHost{eos::net::kRelayProtocol, key, "ABCDEF"},
      eos::net::RelayJoin{eos::net::kRelayProtocol, "ABCDEF"},
      eos::net::RelayReady{},
      eos::net::RelayPing{12345},
      eos::net::RelayPong{12345},
      eos::net::RelayRefused{"No game with this code."},
      eos::net::GuestOpened{3, "192.0.2.7"},
      eos::net::GuestClosed{3},
      eos::net::GuestFrame{3, eos::net::encodeFrame(2, Bytes{1, 2, 3, 4})},
  };
  for (const eos::net::RelayMessage &message : relayed) {
    out.push_back(
        {static_cast<std::uint8_t>(eos::net::typeOf(message)),
         false,
         eos::net::encodeRelay(message),
         true});
  }
  return out;
}

// Every deterministic form of one sample.
void sweep(const Sample &sample, Tally &tally) {
  const Bytes &c = sample.content;
  for (std::size_t length = 0; length < c.size(); ++length) {
    Sample s = sample;
    s.content.assign(c.begin(), c.begin() + static_cast<std::ptrdiff_t>(length));
    check(s, tally);
  }
  for (unsigned value = 0; value < 256; ++value) {
    Sample s = sample;
    s.content.push_back(static_cast<std::uint8_t>(value));
    check(s, tally);
  }
  constexpr std::uint8_t kValues[] = {0x00, 0x01, 0x7F, 0x80, 0xFF};
  for (std::size_t i = 0; i < c.size(); ++i) {
    for (std::uint8_t value : kValues) {
      if (c[i] == value)
        continue;
      Sample s = sample;
      s.content[i] = value;
      check(s, tally);
    }
  }
  check(sample, tally); // the sample itself is accepted
  EOS_REQUIRE(tally.accepted > 0);
}

// The random pass: 300000 samples with 1 to 8 changes each, from one fixed seed.
Tally randomPass(const std::vector<Sample> &all) {
  std::mt19937 rng(20261224U);
  Tally tally;
  for (std::size_t n = 0; n < 300000; ++n) {
    Sample s = all[rng() % all.size()];
    const std::size_t changes = 1 + rng() % 8;
    for (std::size_t k = 0; k < changes; ++k) {
      const std::uint32_t kind = rng() % 8;
      if (kind == 0 && !s.content.empty()) {
        s.content.erase(s.content.begin() + static_cast<std::ptrdiff_t>(rng() % s.content.size()));
      } else if (kind == 1) {
        s.content.insert(
            s.content.begin() + static_cast<std::ptrdiff_t>(rng() % (s.content.size() + 1)),
            static_cast<std::uint8_t>(rng()));
      } else if (!s.content.empty()) {
        s.content[rng() % s.content.size()] = static_cast<std::uint8_t>(rng());
      }
    }
    check(s, tally);
  }
  return tally;
}

// Frames: n of 0, of the limit, of the limit + 1 and of 0xFFFFFFFF; and one byte at a time.
void checkFrames() {
  using eos::net::Frame;
  using eos::net::FrameSplitter;
  for (std::uint32_t limit : {eos::net::limits::kClientFrame, eos::net::limits::kHostFrame}) {
    const Bytes atLimit(limit - 1, 0x5A);
    const Bytes overLimit(limit, 0x5A);
    const Bytes whole = eos::net::encodeFrame(7, atLimit);
    std::vector<Frame> frames;
    FrameSplitter ok(limit);
    EOS_REQUIRE(ok.add(whole, frames));
    EOS_REQUIRE(frames.size() == 1 && frames[0].type == 7 && frames[0].content == atLimit);
    EOS_REQUIRE(eos::net::unframe(whole, limit).has_value());

    FrameSplitter over(limit);
    frames.clear();
    EOS_REQUIRE(!over.add(eos::net::encodeFrame(7, overLimit), frames));
    EOS_REQUIRE(frames.empty() && over.failed());

    // A bad length is refused on its four bytes, before any content comes.
    const Bytes zero = {0, 0, 0, 0};
    const Bytes big = {0xFF, 0xFF, 0xFF, 0xFF};
    FrameSplitter z(limit);
    EOS_REQUIRE(!z.add(zero, frames));
    FrameSplitter b(limit);
    EOS_REQUIRE(!b.add(big, frames));
    EOS_REQUIRE(!eos::net::unframe(overLimit, limit).has_value());
  }

  // Byte by byte, two frames and a third that is cut: the first two come out, in order.
  Bytes stream;
  for (std::uint8_t t : {1, 2}) {
    const Bytes f = eos::net::encodeFrame(t, Bytes(t * 3, t));
    stream.insert(stream.end(), f.begin(), f.end());
  }
  stream.insert(stream.end(), {5, 0, 0, 0, 9});
  FrameSplitter splitter(eos::net::limits::kClientFrame);
  std::vector<Frame> frames;
  for (std::uint8_t byte : stream) {
    EOS_REQUIRE(splitter.add(&byte, 1, frames));
  }
  EOS_REQUIRE(frames.size() == 2);
  EOS_REQUIRE(frames[0].type == 1 && frames[0].content == Bytes(3, 1));
  EOS_REQUIRE(frames[1].type == 2 && frames[1].content == Bytes(6, 2));
}

// Links: a frame reaches the other end; an oversize frame closes both ends; a close lets the
// peer read what waits, and gives the closing end no kClosed.
void checkLinks() {
  using eos::net::LinkEvent;
  auto ends = eos::net::MemoryLink::pair();
  std::vector<LinkEvent> host, client;
  ends.first->poll(host);
  ends.second->poll(client);
  EOS_REQUIRE(host.size() == 1 && host[0].kind == LinkEvent::Kind::kOpened);
  EOS_REQUIRE(client.size() == 1 && client[0].kind == LinkEvent::Kind::kOpened);

  const Bytes hello = eos::net::encodeFrame(1, Bytes(10, 3));
  ends.second->send(eos::net::MemoryLink::kConnection, hello);
  host.clear();
  ends.first->poll(host);
  EOS_REQUIRE(
      host.size() == 1 && host[0].kind == LinkEvent::Kind::kFrame && host[0].frame == hello);

  // A frame of 1025 from the client closes both ends.
  auto bad = eos::net::MemoryLink::pair();
  std::vector<LinkEvent> ev;
  bad.first->poll(ev);
  bad.second->poll(ev);
  ev.clear();
  bad.second->send(eos::net::MemoryLink::kConnection, eos::net::encodeFrame(1, Bytes(1025, 0)));
  bad.first->poll(ev);
  EOS_REQUIRE(ev.size() == 1 && ev[0].kind == LinkEvent::Kind::kClosed);
  ev.clear();
  bad.second->poll(ev);
  EOS_REQUIRE(ev.size() == 1 && ev[0].kind == LinkEvent::Kind::kClosed);

  // A close: the peer reads the frame sent before it, then kClosed; the closer gets no kClosed.
  auto closing = eos::net::MemoryLink::pair();
  ev.clear();
  closing.first->poll(ev);
  closing.second->poll(ev);
  closing.second->send(eos::net::MemoryLink::kConnection, hello);
  closing.second->close(eos::net::MemoryLink::kConnection);
  ev.clear();
  closing.first->poll(ev);
  EOS_REQUIRE(
      ev.size() == 2 && ev[0].kind == LinkEvent::Kind::kFrame &&
      ev[1].kind == LinkEvent::Kind::kClosed);
  ev.clear();
  closing.second->poll(ev);
  EOS_REQUIRE(ev.empty());
}

// The token bucket: 50 a second, 200 saved up. Full at the start, empty after the 200, one more
// token after 20 ms, and a clock that goes back gives nothing.
void checkBucket() {
  eos::net::TokenBucket bucket(
      eos::net::limits::kFramesPerSecond, eos::net::limits::kFrameBurst, 0);
  std::size_t taken = 0;
  while (bucket.take(0))
    ++taken;
  EOS_REQUIRE(taken == 200);
  EOS_REQUIRE(!bucket.take(0));
  EOS_REQUIRE(bucket.take(20));
  EOS_REQUIRE(!bucket.take(20));
  EOS_REQUIRE(!bucket.take(5));
  EOS_REQUIRE(bucket.take(40));
}

} // namespace

int main() {
  const std::vector<Sample> all = samples();
  Tally deterministic;
  for (const Sample &sample : all)
    sweep(sample, deterministic);

  // The random pass runs twice with the same seed: the same accepted set both times.
  const Tally first = randomPass(all);
  const Tally second = randomPass(all);
  EOS_REQUIRE(first.accepted == second.accepted && first.digest == second.digest);

  checkFrames();
  checkLinks();
  checkBucket();

  std::printf(
      "malformed sweep: %zu forms accepted, %zu refused, no fault\n",
      deterministic.accepted,
      deterministic.rejected);
  std::printf(
      "random pass: 300000 samples, %zu accepted, %zu refused, accepted set digest %016llx\n",
      first.accepted,
      first.rejected,
      static_cast<unsigned long long>(first.digest));
  std::printf("frames, links and the token bucket as stated\n");
  return 0;
}
