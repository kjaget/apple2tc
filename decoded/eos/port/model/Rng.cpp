#include "Rng.hpp"

namespace eos::model {
namespace {

struct RotateResult {
  std::uint8_t value;
  bool carry;
};

constexpr RotateResult rotate_left(std::uint8_t value, bool carry) {
  return RotateResult{
      static_cast<std::uint8_t>((static_cast<unsigned>(value) << 1U) | carry),
      (value & 0x80U) != 0};
}

struct ArithmeticResult {
  std::uint8_t value;
  bool carry;
};

constexpr ArithmeticResult subtract_with_carry(std::uint8_t value,
                                               std::uint8_t subtrahend,
                                               bool carry_in) {
  const int intermediate =
      static_cast<int>(value) - static_cast<int>(subtrahend) -
      (carry_in ? 0 : 1);
  return ArithmeticResult{static_cast<std::uint8_t>(intermediate),
                          intermediate >= 0};
}

constexpr ArithmeticResult add_with_carry(std::uint8_t value,
                                          std::uint8_t addend,
                                          bool carry_in) {
  const unsigned intermediate =
      static_cast<unsigned>(value) + static_cast<unsigned>(addend) +
      static_cast<unsigned>(carry_in);
  return ArithmeticResult{static_cast<std::uint8_t>(intermediate),
                          intermediate > 0xFFU};
}

}  // namespace

std::uint32_t Rng::step(RngState &state, std::uint32_t ceiling) {
  const std::uint8_t s9 = state[0];
  const std::uint8_t sa = state[1];
  const std::uint8_t sb = state[2];
  const std::uint8_t sc = state[3];
  state[4] = static_cast<std::uint8_t>(state[4] + 1U);

  const auto next_sc = rotate_left(sc, false);
  state[3] = static_cast<std::uint8_t>(next_sc.value ^ state[4]);
  const auto next_sb_rotated = rotate_left(sb, next_sc.carry);
  const auto next_sb =
      subtract_with_carry(next_sb_rotated.value, sc, next_sb_rotated.carry);
  state[2] = next_sb.value;
  const auto next_sa_rotated = rotate_left(sa, next_sb.carry);
  state[1] = static_cast<std::uint8_t>(next_sa_rotated.value ^ sb);
  const auto next_s9_rotated = rotate_left(s9, next_sa_rotated.carry);
  state[0] = add_with_carry(next_s9_rotated.value, sa,
                            next_s9_rotated.carry).value;

  const std::uint32_t value =
      (static_cast<std::uint32_t>(state[0]) << 24U) |
      (static_cast<std::uint32_t>(state[1]) << 16U) |
      (static_cast<std::uint32_t>(state[2]) << 8U) |
      static_cast<std::uint32_t>(state[3]);
  return static_cast<std::uint32_t>(
      (static_cast<std::uint64_t>(value % 10000U) * ceiling) / 10000U);
}

std::uint8_t Rng::counter(const RngState &state) noexcept {
  return state[4];
}

}  // namespace eos::model
