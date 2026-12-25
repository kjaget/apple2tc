#pragma once

// A link: one listener or one connection (P17 3.3). It never blocks.

#include <cstdint>
#include <string>
#include <vector>

#include "Bytes.hpp"

namespace eos::net {

using ConnId = std::uint32_t;

struct LinkEvent {
  enum class Kind { kOpened, kFrame, kClosed } kind{};
  ConnId id{};
  Bytes frame; // kFrame: the whole frame (length, type, content)
  std::string peer; // the address without the port
};

class Link {
public:
  virtual ~Link() = default;
  virtual void poll(std::vector<LinkEvent> &events) = 0;
  virtual void send(ConnId id, const Bytes &frame) = 0; // a whole frame
  virtual void close(ConnId id) = 0; // sends what waits, then closes; no kClosed for it
};

} // namespace eos::net
