#pragma once

// Frames (P17 3.2): a u32 length n, a u8 type and n - 1 bytes of content. n is 1 to the limit
// of the direction (1024 from a client, 262144 from the host).

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

#include "Bytes.hpp"

namespace eos::net {

struct Frame {
  std::uint8_t type{};
  Bytes content;
};

// The whole frame: length, type and content.
[[nodiscard]] Bytes encodeFrame(std::uint8_t type, const Bytes &content);

// The frame that the whole bytes hold, when they are exactly one frame within the limit.
[[nodiscard]] std::optional<Frame> unframe(const Bytes &whole, std::uint32_t limit);

// Splits a byte stream into frames. Once a frame is malformed (n 0, or above the limit when its
// length arrives) the splitter fails for good: the connection closes.
class FrameSplitter {
public:
  explicit FrameSplitter(std::uint32_t limit) : limit_(limit) {}

  // Adds bytes and appends the frames they complete. False when the stream is malformed.
  bool add(const std::uint8_t *data, std::size_t size, std::vector<Frame> &frames);
  bool add(const Bytes &data, std::vector<Frame> &frames) {
    return add(data.data(), data.size(), frames);
  }
  // The limit of the frames split from now on.
  void setLimit(std::uint32_t limit) noexcept {
    limit_ = limit;
  }
  [[nodiscard]] bool failed() const noexcept {
    return failed_;
  }

private:
  std::uint32_t limit_;
  Bytes pending_;
  std::size_t start_{}; // pending_[start_..] is not yet split
  bool failed_{};
};

} // namespace eos::net
