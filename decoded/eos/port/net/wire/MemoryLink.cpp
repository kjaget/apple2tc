#include "MemoryLink.hpp"

#include <utility>

namespace eos::net {

namespace {
constexpr const char *kPeer = "memory";
}

struct MemoryLink::Shared {
  Shared(std::uint32_t firstLimit, std::uint32_t secondLimit)
      : splitters{FrameSplitter(firstLimit), FrameSplitter(secondLimit)} {}

  // Index 0 is the first end, 1 the second. A frame sent by side s is read by its peer.
  std::array<FrameSplitter, 2> splitters;
  std::array<std::vector<LinkEvent>, 2> inbox;
  std::array<std::size_t, 2> waiting{}; // bytes of frames in the inbox, not yet polled
  std::array<bool, 2> open{true, true};
  // Of what side s sends and its peer has not polled.
  std::array<std::size_t, 2> outbound{limits::kOutboundBytes, limits::kOutboundBytes};

  void push(int side, LinkEvent::Kind kind, Bytes frame) {
    LinkEvent event;
    event.kind = kind;
    event.id = kConnection;
    event.frame = std::move(frame);
    event.peer = kPeer;
    if (kind == LinkEvent::Kind::kFrame)
      waiting[side] += event.frame.size();
    inbox[side].push_back(std::move(event));
  }

  // The connection ends for both ends after what waits (a malformed frame, a full queue).
  void breakBoth() {
    for (int side = 0; side < 2; ++side) {
      if (open[side])
        push(side, LinkEvent::Kind::kClosed, {});
      open[side] = false;
    }
  }
};

MemoryLink::Pair MemoryLink::pair(std::uint32_t firstLimit, std::uint32_t secondLimit) {
  auto shared = std::make_shared<Shared>(firstLimit, secondLimit);
  shared->push(0, LinkEvent::Kind::kOpened, {});
  shared->push(1, LinkEvent::Kind::kOpened, {});
  // A pair starts with its opened events queued; they are the only events until a frame.
  Pair result;
  result.first.reset(new MemoryLink(shared, 0));
  result.second.reset(new MemoryLink(shared, 1));
  return result;
}

void MemoryLink::poll(std::vector<LinkEvent> &events) {
  auto &inbox = shared_->inbox[side_];
  for (LinkEvent &event : inbox)
    events.push_back(std::move(event));
  inbox.clear();
  shared_->waiting[side_] = 0;
}

void MemoryLink::send(ConnId id, const Bytes &frame) {
  Shared &s = *shared_;
  const int peer = 1 - side_;
  if (id != kConnection || !s.open[side_] || !s.open[peer])
    return;
  if (s.waiting[peer] + frame.size() > s.outbound[side_]) {
    s.breakBoth();
    return;
  }
  std::vector<Frame> frames;
  const bool ok = s.splitters[peer].add(frame, frames);
  for (Frame &f : frames)
    s.push(peer, LinkEvent::Kind::kFrame, encodeFrame(f.type, f.content));
  if (!ok)
    s.breakBoth();
}

void MemoryLink::close(ConnId id) {
  Shared &s = *shared_;
  const int peer = 1 - side_;
  if (id != kConnection || !s.open[side_])
    return;
  s.open[side_] = false;
  if (s.open[peer]) {
    // The peer reads what waits, then learns of the close.
    s.push(peer, LinkEvent::Kind::kClosed, {});
    s.open[peer] = false;
  }
}

void MemoryLink::setLimits(ConnId id, std::uint32_t receiveFrame, std::size_t outbound) {
  if (id != kConnection)
    return;
  shared_->splitters[side_].setLimit(receiveFrame);
  shared_->outbound[side_] = outbound;
}

} // namespace eos::net
