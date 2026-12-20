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
      const MissionGoal &goal) const noexcept {
    std::uint32_t best = 0;
    std::uint8_t winners = 0;
    for (std::size_t player = 0; player < scores.size(); ++player) {
      if (scores[player].technology < goal.technology ||
          scores[player].mission < goal.mission) {
        continue;
      }
      if (scores[player].total() > best) {
        best = scores[player].total();
        winners = static_cast<std::uint8_t>(0x03U << (player * 2)); // unexplained: GAM-24
      } else if (scores[player].total() == best) {
        winners =
            static_cast<std::uint8_t>(winners | (0x03U << (player * 2))); // unexplained: GAM-24
      }
    }
    return {winners};
  }

  [[nodiscard]] MissionEnd mission_end(
      std::uint8_t quarter, const MissionGoal &goal,
      const WinnerResult &winner) const noexcept {
    if (winner.has_winner() &&
        (goal.quarter_limit == 0 || quarter >= goal.quarter_limit)) {
      return MissionEnd::kWinner;
    }
    return goal.quarter_limit != 0 && quarter >= goal.quarter_limit
               ? MissionEnd::kQuarterLimit
               : MissionEnd::kContinue;
  }
};

}  // namespace eos::game::scoring
