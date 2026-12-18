#include "vector_codec.h"

#include <stdexcept>

namespace eos::checks {
namespace {

std::uint64_t fnv1a64(const Bytes &bytes) {
  std::uint64_t hash = 0xcbf29ce484222325ULL;
  for (const auto byte : bytes) {
    hash ^= byte;
    hash *= 0x100000001b3ULL;
  }
  return hash;
}

std::uint8_t digit(char c) {
  if (c >= '0' && c <= '9') {
    return static_cast<std::uint8_t>(c - '0');
  }
  if (c >= 'a' && c <= 'f') {
    return static_cast<std::uint8_t>(c - 'a' + 10);
  }
  if (c >= 'A' && c <= 'F') {
    return static_cast<std::uint8_t>(c - 'A' + 10);
  }
  throw std::runtime_error("invalid hex digit");
}

void require(const Bytes &bytes, std::size_t offset,
             std::size_t count) {
  if (offset > bytes.size() || count > bytes.size() - offset) {
    throw std::runtime_error("truncated canonical value");
  }
}

}  // namespace

void Encoder::u8(std::uint8_t value) { bytes_.push_back(value); }

void Encoder::u16(std::uint16_t value) {
  u8(static_cast<std::uint8_t>(value));
  u8(static_cast<std::uint8_t>(value >> 8));
}

void Encoder::u32(std::uint32_t value) {
  u16(static_cast<std::uint16_t>(value));
  u16(static_cast<std::uint16_t>(value >> 16));
}

void Encoder::boolean(bool value) { u8(value ? 1 : 0); }

void Encoder::byte_range(const std::uint8_t *data, std::size_t size) {
  if (size > 0xffffffffU) {
    throw std::runtime_error("canonical byte string is too large");
  }
  u32(static_cast<std::uint32_t>(size));
  bytes_.insert(bytes_.end(), data, data + size);
}

void Encoder::bytes(const Bytes &value) { byte_range(value.data(), value.size()); }

void Encoder::string(std::string_view value) {
  byte_range(reinterpret_cast<const std::uint8_t *>(value.data()),
             value.size());
}

Bytes Encoder::take() { return std::move(bytes_); }

std::uint8_t read_u8(const Bytes &bytes,
                     std::size_t &offset) {
  require(bytes, offset, 1);
  return bytes[offset++];
}

std::uint16_t read_u16(const Bytes &bytes,
                       std::size_t &offset) {
  const auto lo = read_u8(bytes, offset);
  const auto hi = read_u8(bytes, offset);
  return static_cast<std::uint16_t>(lo | (static_cast<std::uint16_t>(hi) << 8));
}

std::uint32_t read_u32(const Bytes &bytes,
                       std::size_t &offset) {
  const auto lo = read_u16(bytes, offset);
  const auto hi = read_u16(bytes, offset);
  return static_cast<std::uint32_t>(lo) |
         (static_cast<std::uint32_t>(hi) << 16);
}

bool read_boolean(const Bytes &bytes, std::size_t &offset) {
  const auto value = read_u8(bytes, offset);
  if (value > 1) {
    throw std::runtime_error("invalid canonical boolean");
  }
  return value != 0;
}

Bytes read_bytes(const Bytes &bytes, std::size_t &offset) {
  const auto size = read_u32(bytes, offset);
  require(bytes, offset, size);
  Bytes result(bytes.begin() + static_cast<std::ptrdiff_t>(offset),
               bytes.begin() + static_cast<std::ptrdiff_t>(offset + size));
  offset += size;
  return result;
}

Bytes canonical_checkpoint(const CheckpointState &state) {
  Encoder encoder;
  encoder.u32(0x454f5343);  // EOSC
  encoder.u8(1);
  encoder.bytes(state.rng);
  encoder.bytes(state.opaque);
  // Screen, animation, UI-wait and scratch are deliberately absent. RNG and
  // opaque bytes survive because they are semantic rule state.
  return encoder.take();
}

std::uint64_t canonical_checkpoint_hash(const CheckpointState &state) {
  return fnv1a64(canonical_checkpoint(state));
}

std::string hex(const Bytes &bytes) {
  constexpr char digits[] = "0123456789abcdef";
  std::string result;
  result.reserve(bytes.size() * 2);
  for (const auto byte : bytes) {
    result.push_back(digits[byte >> 4]);
    result.push_back(digits[byte & 15]);
  }
  return result;
}

Bytes parse_hex(std::string_view text) {
  if (text.size() % 2 != 0) {
    throw std::runtime_error("hex blob has odd length");
  }
  Bytes result;
  result.reserve(text.size() / 2);
  for (std::size_t i = 0; i < text.size(); i += 2) {
    result.push_back(static_cast<std::uint8_t>((digit(text[i]) << 4) |
                                               digit(text[i + 1])));
  }
  return result;
}

}  // namespace eos::checks
