#include "Settlement.hpp"

namespace eos::game::settlement {

// Step 9 ($EA84, turn.md 4.3 step 9), m = 9..27, each player, each module of type m in
// research: tries = $E05C[p] (+ $E060[p] for m 24-26). Goal 2 (Breakthroughs): up to
// tries + 1 rolls at 20 % for one Breakthrough, else one roll at 10 % for an
// Enhancement. Goal 1 (Enhancements): 80 % one Enhancement, else up to tries + 1 rolls
// at 10 % for one Breakthrough. Then research_count_prev = research_count.
// The loop is players 3..0 outer, m inner, which fixes the order of the draws
// ($EA84-$EB62, static). The tallies of each m are cleared before its rolls, and a goal
// byte other than 2 is goal 1 ($EA92-$EADB, static).
// With BalanceRules::equalGoals (a deliberate difference of the port) a module whose goal byte
// is not 2 has four chances of up to tries + 1 rolls at 20 % for one Enhancement each, then
// one roll at 2 % for one Breakthrough.
// Port choice where the KB is silent: a roll "at n %" is rand(100) < n.
void SettlementService::researchRolls(
    eos::state::GameState &state,
    SettlementScratch &scratch,
    eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kResearchRolls);
  constexpr std::size_t kFirst = 9;
  constexpr std::size_t kLast = 27;
  for (std::size_t p = state.players.size(); p-- > 0;) {
    auto &player = state.players[p];
    for (std::size_t m = kFirst; m <= kLast; ++m) {
      const std::size_t c = m - eos::model::Player::kFirstCommerceType;
      player.enhancements[c] = 0;
      player.breakthroughs[c] = 0;
      unsigned tries = scratch.research_tries[p];
      if (m >= 24 && m <= 26)
        tries += scratch.advanced_research_tries[p];
      const bool breakthroughGoal = player.research_goal[c] == 2;
      for (std::uint16_t module = 0; module < player.research_count[c]; ++module) {
        if (breakthroughGoal) {
          bool found = false;
          for (unsigned roll = 0; roll <= tries && !found; ++roll)
            found = rng.next(100, "research:breakthrough") < 20;
          if (found)
            ++player.breakthroughs[c];
          else if (rng.next(100, "research:enhancement") < 10)
            ++player.enhancements[c];
        } else if (state.play.rules.equalGoals) {
          for (unsigned chance = 0; chance < 4; ++chance) {
            for (unsigned roll = 0; roll <= tries; ++roll) {
              if (rng.next(100, "research:enhancement") < 20) {
                ++player.enhancements[c];
                break;
              }
            }
          }
          if (rng.next(100, "research:breakthrough") < 2)
            ++player.breakthroughs[c];
        } else if (rng.next(100, "research:enhancement") < 80) {
          ++player.enhancements[c];
        } else {
          for (unsigned roll = 0; roll <= tries; ++roll) {
            if (rng.next(100, "research:breakthrough") < 10) {
              ++player.breakthroughs[c];
              break;
            }
          }
        }
      }
    }
  }
  for (auto &player : state.players) {
    for (std::size_t m = kFirst; m <= kLast; ++m) {
      const std::size_t c = m - eos::model::Player::kFirstCommerceType;
      player.research_count_prev[c] = player.research_count[c];
    }
  }
}

} // namespace eos::game::settlement
