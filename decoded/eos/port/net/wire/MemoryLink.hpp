#pragma once

// Two joined ends in one process: the memory link of P17 3.3. A frame sent by one end is read
// by the other with the limit of the receiving end; a violation closes the connection.

#include <array>
#include <cstdint>
#include <memory>
#include <vector>

#include "Frame.hpp"
#include "Limits.hpp"
#include "Link.hpp"

namespace eos::net {

class MemoryLink final : public Link {
public:
  struct Pair {
    std::unique_ptr<MemoryLink> first;
    std::unique_ptr<MemoryLink> second;
  };
  // first receives with firstLimit, second with secondLimit. By default first is a host end
  // (frames from a client) and second a client end (frames from the host).
  static Pair pair(
      std::uint32_t firstLimit = limits::kClientFrame,
      std::uint32_t secondLimit = limits::kHostFrame);

  void poll(std::vector<LinkEvent> &events) override;
  void send(ConnId id, const Bytes &frame) override;
  void close(ConnId id) override;
  // The limits of this end: what it receives and what waits for its peer.
  void setLimits(ConnId id, std::uint32_t receiveFrame, std::size_t outbound) override;

  static constexpr ConnId kConnection = 1;

private:
  struct Shared;
  MemoryLink(std::shared_ptr<Shared> shared, int side) : shared_(std::move(shared)), side_(side) {}

  std::shared_ptr<Shared> shared_;
  int side_;
};

} // namespace eos::net
