#pragma once

#include <array>
#include <cstdint>

namespace eos::model {

using RngState = std::array<std::uint8_t, 5>;
inline constexpr RngState kInitialRngState{{0x19, 0x82, 0x37, 0x64, 0x19}};

class Rng {
 public:
  static std::uint32_t step(RngState &state, std::uint32_t ceiling);
  [[nodiscard]] static std::uint8_t counter(const RngState &state) noexcept;
};

}  // namespace eos::model
