#include "Settlement.hpp"

namespace eos::game::settlement {

// Step 9 ($EA84, turn.md 4.3 step 9), m = 9..27, each player, each module of type m in
// research: tries = $E05C[p] (+ $E060[p] for m 24-26). Goal 2 (Breakthroughs): up to
// tries + 1 rolls at 20 % for one Breakthrough, else one roll at 10 % for an
// Enhancement. Goal 1 (Enhancements): 80 % one Enhancement, else up to tries + 1 rolls
// at 10 % for one Breakthrough. Then research_count_prev = research_count.
// Port choices where the KB is silent: a roll "at n %" is rand(100) < n; the loop order
// is m outer, players inner (as steps 6-8 read); a goal byte other than 2 is treated
// as goal 1; the tallies of m = 9..27 are cleared before the rolls.
void SettlementService::researchRolls(SettlementState &state, eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kResearchRolls);
  constexpr std::size_t kFirst = 9;
  constexpr std::size_t kLast = 27;
  for (std::size_t m = kFirst; m <= kLast; ++m) {
    for (std::size_t p = 0; p < state.players.size(); ++p) {
      auto &player = state.players[p];
      player.enhancements[m] = 0;
      player.breakthroughs[m] = 0;
      if (player.empty)
        continue;
      unsigned tries = state.research_tries[p];
      if (m >= 24 && m <= 26)
        tries += state.advanced_research_tries[p];
      const bool breakthroughGoal = player.research_goal[m - kFirst] == 2;
      for (std::uint16_t module = 0; module < player.research_count[m]; ++module) {
        if (breakthroughGoal) {
          bool found = false;
          for (unsigned roll = 0; roll <= tries && !found; ++roll)
            found = rng.next(100, "research:breakthrough") < 20;
          if (found)
            ++player.breakthroughs[m];
          else if (rng.next(100, "research:enhancement") < 10)
            ++player.enhancements[m];
        } else if (rng.next(100, "research:enhancement") < 80) {
          ++player.enhancements[m];
        } else {
          for (unsigned roll = 0; roll <= tries; ++roll) {
            if (rng.next(100, "research:breakthrough") < 10) {
              ++player.breakthroughs[m];
              break;
            }
          }
        }
      }
    }
  }
  for (auto &player : state.players) {
    for (std::size_t m = kFirst; m <= 28; ++m)
      player.research_count_prev[m] = player.research_count[m];
  }
}

} // namespace eos::game::settlement
