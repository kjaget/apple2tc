#include "Frame.hpp"

namespace eos::net {

namespace {

std::uint32_t lengthAt(const Bytes &bytes, std::size_t offset) {
  return static_cast<std::uint32_t>(bytes[offset]) |
      (static_cast<std::uint32_t>(bytes[offset + 1]) << 8U) |
      (static_cast<std::uint32_t>(bytes[offset + 2]) << 16U) |
      (static_cast<std::uint32_t>(bytes[offset + 3]) << 24U);
}

} // namespace

Bytes encodeFrame(std::uint8_t type, const Bytes &content) {
  Writer writer;
  writer.u32(static_cast<std::uint32_t>(content.size() + 1));
  writer.u8(type);
  Bytes out = writer.take();
  out.insert(out.end(), content.begin(), content.end());
  return out;
}

std::optional<Frame> unframe(const Bytes &whole, std::uint32_t limit) {
  if (whole.size() < 5)
    return std::nullopt;
  const std::uint32_t n = lengthAt(whole, 0);
  if (n == 0 || n > limit || whole.size() != 4 + static_cast<std::size_t>(n))
    return std::nullopt;
  Frame frame;
  frame.type = whole[4];
  frame.content.assign(whole.begin() + 5, whole.end());
  return frame;
}

bool FrameSplitter::add(const std::uint8_t *data, std::size_t size, std::vector<Frame> &frames) {
  if (failed_)
    return false;
  pending_.insert(pending_.end(), data, data + size);
  while (pending_.size() - start_ >= 4) {
    const std::uint32_t n = lengthAt(pending_, start_);
    if (n == 0 || n > limit_) {
      failed_ = true;
      pending_.clear();
      start_ = 0;
      return false;
    }
    if (pending_.size() - start_ < 4 + static_cast<std::size_t>(n))
      break;
    Frame frame;
    frame.type = pending_[start_ + 4];
    frame.content.assign(
        pending_.begin() + static_cast<std::ptrdiff_t>(start_ + 5),
        pending_.begin() + static_cast<std::ptrdiff_t>(start_ + 4 + n));
    frames.push_back(std::move(frame));
    start_ += 4 + n;
  }
  // Keep only what is not yet split.
  pending_.erase(pending_.begin(), pending_.begin() + static_cast<std::ptrdiff_t>(start_));
  start_ = 0;
  return true;
}

} // namespace eos::net
