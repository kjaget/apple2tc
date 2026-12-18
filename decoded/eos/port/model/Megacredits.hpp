#pragma once

#include <cstdint>
#include <limits>
#include <string>

namespace eos::model {

enum class MoneyError {
  kNone,
  kOverflow,
  kUnderflow,
  kDivisionByZero,
  kNotRepresentable,
};

class Megacredits;
class MegacreditDelta;
struct MoneyResult;
struct DeltaResult;

class Megacredits {
 public:
  constexpr Megacredits() = default;
  static constexpr Megacredits from_ticks_unchecked(std::uint32_t ticks) noexcept {
    return Megacredits(ticks);
  }
  [[nodiscard]] constexpr std::uint32_t ticks() const noexcept { return ticks_; }
  [[nodiscard]] std::string format() const;

  [[nodiscard]] constexpr MoneyResult checked_add(Megacredits other) const noexcept;
  [[nodiscard]] constexpr MoneyResult checked_subtract(Megacredits other) const noexcept;
  [[nodiscard]] constexpr MoneyResult multiply_rate(std::uint32_t numerator,
                                                     std::uint32_t denominator) const noexcept;
  [[nodiscard]] constexpr MoneyResult divide_rate(std::uint32_t numerator,
                                                  std::uint32_t denominator) const noexcept;

  friend constexpr bool operator==(Megacredits a, Megacredits b) noexcept {
    return a.ticks_ == b.ticks_;
  }
  friend constexpr bool operator!=(Megacredits a, Megacredits b) noexcept {
    return !(a == b);
  }
  friend constexpr bool operator<(Megacredits a, Megacredits b) noexcept {
    return a.ticks_ < b.ticks_;
  }
  friend constexpr bool operator<=(Megacredits a, Megacredits b) noexcept {
    return !(b < a);
  }
  friend constexpr bool operator>(Megacredits a, Megacredits b) noexcept {
    return b < a;
  }
  friend constexpr bool operator>=(Megacredits a, Megacredits b) noexcept {
    return !(a < b);
  }

 private:
  explicit constexpr Megacredits(std::uint32_t ticks) : ticks_(ticks) {}
  std::uint32_t ticks_{};
};

class MegacreditDelta {
 public:
  constexpr MegacreditDelta() = default;
  static constexpr MegacreditDelta from_ticks(std::int64_t ticks) noexcept {
    return MegacreditDelta(ticks);
  }
  [[nodiscard]] constexpr std::int64_t ticks() const noexcept { return ticks_; }
  [[nodiscard]] constexpr DeltaResult checked_add(MegacreditDelta other) const noexcept;
  [[nodiscard]] constexpr DeltaResult checked_subtract(MegacreditDelta other) const noexcept;
  [[nodiscard]] constexpr DeltaResult checked_negate() const noexcept;
  [[nodiscard]] constexpr MoneyResult positive_amount() const noexcept;
  [[nodiscard]] std::string format() const;

  friend constexpr MegacreditDelta operator-(Megacredits a, Megacredits b) noexcept;
  friend constexpr bool operator==(MegacreditDelta a,
                                   MegacreditDelta b) noexcept {
    return a.ticks_ == b.ticks_;
  }
  friend constexpr bool operator!=(MegacreditDelta a,
                                   MegacreditDelta b) noexcept {
    return !(a == b);
  }
  friend constexpr bool operator<(MegacreditDelta a,
                                  MegacreditDelta b) noexcept {
    return a.ticks_ < b.ticks_;
  }
  friend constexpr bool operator<=(MegacreditDelta a,
                                   MegacreditDelta b) noexcept {
    return !(b < a);
  }
  friend constexpr bool operator>(MegacreditDelta a,
                                  MegacreditDelta b) noexcept {
    return b < a;
  }
  friend constexpr bool operator>=(MegacreditDelta a,
                                   MegacreditDelta b) noexcept {
    return !(a < b);
  }

 private:
  explicit constexpr MegacreditDelta(std::int64_t ticks) : ticks_(ticks) {}
  std::int64_t ticks_{};
};

struct MoneyResult {
  Megacredits value;
  MoneyError error{MoneyError::kNone};
  [[nodiscard]] constexpr explicit operator bool() const noexcept;
};

struct DeltaResult {
  MegacreditDelta value;
  MoneyError error{MoneyError::kNone};
  [[nodiscard]] constexpr explicit operator bool() const noexcept;
};

inline constexpr MoneyResult Megacredits::checked_add(Megacredits other) const noexcept {
  const std::uint64_t sum = static_cast<std::uint64_t>(ticks_) + other.ticks_;
  if (sum > std::numeric_limits<std::uint32_t>::max()) {
    return {{}, MoneyError::kOverflow};
  }
  return {Megacredits(static_cast<std::uint32_t>(sum)), MoneyError::kNone};
}

inline constexpr MoneyResult Megacredits::checked_subtract(
    Megacredits other) const noexcept {
  if (ticks_ < other.ticks_) {
    return {{}, MoneyError::kUnderflow};
  }
  return {Megacredits(ticks_ - other.ticks_), MoneyError::kNone};
}

inline constexpr MoneyResult Megacredits::multiply_rate(
    std::uint32_t numerator, std::uint32_t denominator) const noexcept {
  if (denominator == 0) {
    return {{}, MoneyError::kDivisionByZero};
  }
  const std::uint64_t product =
      static_cast<std::uint64_t>(ticks_) * static_cast<std::uint64_t>(numerator);
  const std::uint64_t result = product / denominator;
  if (result > std::numeric_limits<std::uint32_t>::max()) {
    return {{}, MoneyError::kOverflow};
  }
  return {Megacredits(static_cast<std::uint32_t>(result)), MoneyError::kNone};
}

inline constexpr MoneyResult Megacredits::divide_rate(
    std::uint32_t numerator, std::uint32_t denominator) const noexcept {
  if (numerator == 0) {
    return {{}, MoneyError::kDivisionByZero};
  }
  const std::uint64_t product =
      static_cast<std::uint64_t>(ticks_) * static_cast<std::uint64_t>(denominator);
  const std::uint64_t result = product / numerator;
  if (product % numerator != 0) {
    // A rate division is floor-division, matching the original integer rules.
  }
  if (result > std::numeric_limits<std::uint32_t>::max()) {
    return {{}, MoneyError::kOverflow};
  }
  return {Megacredits(static_cast<std::uint32_t>(result)), MoneyError::kNone};
}

inline constexpr DeltaResult MegacreditDelta::checked_add(
    MegacreditDelta other) const noexcept {
  if ((other.ticks_ > 0 &&
       ticks_ > std::numeric_limits<std::int64_t>::max() - other.ticks_) ||
      (other.ticks_ < 0 &&
       ticks_ < std::numeric_limits<std::int64_t>::min() - other.ticks_)) {
    return {{}, MoneyError::kOverflow};
  }
  return {MegacreditDelta(ticks_ + other.ticks_), MoneyError::kNone};
}

inline constexpr DeltaResult MegacreditDelta::checked_subtract(
    MegacreditDelta other) const noexcept {
  const auto negated = other.checked_negate();
  if (!negated) {
    return negated;
  }
  return checked_add(negated.value);
}

inline constexpr DeltaResult MegacreditDelta::checked_negate() const noexcept {
  if (ticks_ == std::numeric_limits<std::int64_t>::min()) {
    return {{}, MoneyError::kOverflow};
  }
  return {MegacreditDelta(-ticks_), MoneyError::kNone};
}

inline constexpr MoneyResult MegacreditDelta::positive_amount() const noexcept {
  if (ticks_ < 0 ||
      static_cast<std::uint64_t>(ticks_) >
          std::numeric_limits<std::uint32_t>::max()) {
    return {{}, MoneyError::kNotRepresentable};
  }
  return {Megacredits::from_ticks_unchecked(static_cast<std::uint32_t>(ticks_)),
          MoneyError::kNone};
}

inline constexpr MegacreditDelta operator-(Megacredits a,
                                           Megacredits b) noexcept {
  return MegacreditDelta::from_ticks(
      static_cast<std::int64_t>(a.ticks()) -
      static_cast<std::int64_t>(b.ticks()));
}

inline constexpr MoneyResult::operator bool() const noexcept {
  return error == MoneyError::kNone;
}

inline constexpr DeltaResult::operator bool() const noexcept {
  return error == MoneyError::kNone;
}

}  // namespace eos::model
