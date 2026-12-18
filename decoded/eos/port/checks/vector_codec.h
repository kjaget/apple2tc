#pragma once

#include <array>
#include <cstdint>
#include <cstddef>
#include <string_view>
#include <string>
#include <vector>

namespace eos::checks {

using Bytes = std::vector<std::uint8_t>;
using RngState = std::array<std::uint8_t, 5>;

struct CheckpointState {
  RngState rng{};
  Bytes opaque;
  Bytes screen;
  Bytes animation;
  Bytes ui_wait;
  Bytes scratch;
};

class Encoder {
 public:
  void u8(std::uint8_t value);
  void u16(std::uint16_t value);
  void u32(std::uint32_t value);
  void boolean(bool value);
  void bytes(const Bytes &value);
  template <std::size_t N>
  void bytes(const std::array<std::uint8_t, N> &value) {
    byte_range(value.data(), value.size());
  }
  void string(std::string_view value);
  [[nodiscard]] Bytes take();

 private:
  void byte_range(const std::uint8_t *data, std::size_t size);
  Bytes bytes_;
};

std::uint8_t read_u8(const Bytes &bytes, std::size_t &offset);
std::uint16_t read_u16(const Bytes &bytes,
                        std::size_t &offset);
std::uint32_t read_u32(const Bytes &bytes,
                        std::size_t &offset);
bool read_boolean(const Bytes &bytes, std::size_t &offset);
Bytes read_bytes(const Bytes &bytes, std::size_t &offset);

Bytes canonical_checkpoint(const CheckpointState &state);
std::uint64_t canonical_checkpoint_hash(const CheckpointState &state);

std::string hex(const Bytes &bytes);
Bytes parse_hex(std::string_view text);

}  // namespace eos::checks
