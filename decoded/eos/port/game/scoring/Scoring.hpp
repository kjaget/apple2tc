#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace eos::game::scoring {

enum class MissionEnd {
  kContinue,
  kQuarterLimit,
  kWinner,
};

struct Score {
  std::uint16_t technology{};
  std::uint16_t mission{};
  [[nodiscard]] std::uint32_t total() const noexcept {
    return static_cast<std::uint32_t>(technology) + mission;
  }
};

struct MissionGoal {
  std::uint16_t technology{};
  std::uint16_t mission{};
  std::uint8_t quarter_limit{};
};

struct WinnerResult {
  std::uint8_t bits{};
  bool has_winner() const noexcept { return bits != 0; }
};

class ScoringService {
 public:
  [[nodiscard]] WinnerResult find_winner(
      const std::array<Score, 4> &scores,
      const MissionGoal &goal) const noexcept;

  [[nodiscard]] MissionEnd mission_end(
      std::uint8_t quarter, const MissionGoal &goal,
      const WinnerResult &winner) const noexcept;
};

}  // namespace eos::game::scoring
