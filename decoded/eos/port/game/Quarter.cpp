#include <algorithm>
#include <array>
#include <cstdint>
#include <limits>
#include <utility>

#include "Game.hpp"
#include "activities/ShuttleSchedule.hpp"
#include "events/Events.hpp"
#include "opponents/Opponents.hpp"
#include "scoring/Scoring.hpp"
#include "settlement/Settlement.hpp"

namespace eos::game {

using eos::state::GameState;

namespace {

// The gifts of the quarter arrive (BalanceRules::sameTime; none are noted without it). Cash and
// stock stop at their largest values; a technology level never falls.
void deliverGifts(GameState &state) {
  for (const auto &gift : state.gifts) {
    auto &player = state.players[gift.recipient];
    switch (gift.kind) {
    case eos::state::Gift::Kind::kCash:
      player.cash = player.cash.add_held(gift.amount);
      break;
    case eos::state::Gift::Kind::kModule: {
      auto &stock = player.ready_stock[gift.item];
      if (stock != std::numeric_limits<std::uint16_t>::max())
        ++stock;
      break;
    }
    case eos::state::Gift::Kind::kTechnology: {
      auto &tech = state.technologies[gift.item];
      const finance::TechnologyLevel before{
          tech.level_letter[gift.recipient], tech.level_progress[gift.recipient]};
      if (before.lower_than({gift.letter, gift.progress})) {
        tech.level_letter[gift.recipient] = gift.letter;
        tech.level_progress[gift.recipient] = gift.progress;
        tech.level_part[gift.recipient] = 0;
      }
      break;
    }
    }
  }
  state.gifts.clear();
}

} // namespace

bool Game::runInitialSettlement() {
  phase_ = Phase::kSettlement;
  return runSettlement();
}

bool Game::runSettlement() {
  auto &rng = state_.random;
  settlement::SettlementScratch scratch;
  if (!settlement::SettlementService{}.settleQuarter(state_, scratch, rng).ok()) {
    return false;
  }
  events::quarterEndTopic(state_, rng);
  deliverGifts(state_); // after the settlement, before the flights of the new quarter
  return true;
}

Game Game::turnOf(std::size_t player, GameState state) {
  Game game;
  game.state_ = std::move(state);
  game.state_.play.kinds[player] = static_cast<std::uint8_t>(PlayerKind::kHuman);
  game.state_.players[player].type = eos::model::PlayerType::kHuman;
  game.phase_ = Phase::kPlayerTurn;
  return game;
}

CommandCheck Game::nextQuarter() {
  const CommandCheck unavailable{false, "Next Quarter is not available now."};
  if (phase_ != Phase::kPlayerTurn || state_.quarter == 255)
    return unavailable;
  Game candidate = *this;
  candidate.phase_ = Phase::kComputerTurn;
  auto &rng = candidate.state_.random;
  for (std::size_t p = 0; p < 4; ++p)
    opponents::playComputerLevel( // computer players only
        candidate.state_,
        p,
        static_cast<ComputerLevel>(candidate.state_.play.levels[p]),
        rng);
  settlement::settleAds(candidate.state_); // of all players, computers too
  candidate.phase_ = Phase::kSettlement;
  if (!candidate.runSettlement())
    return unavailable;
  activities::startShuttleQuarter(candidate.state_);
  std::array<scoring::Score, 4> scores{};
  std::uint32_t best = 0;
  for (std::size_t p = 0; p < 4; ++p) {
    if (candidate.state_.play.kinds[p] == static_cast<std::uint8_t>(PlayerKind::kEmpty))
      continue; // score stays 0
    scores[p] = {
        candidate.state_.players[p].tech_points, candidate.state_.players[p].mission_points};
    best = std::max(best, scores[p].total());
  }
  const auto &mission = candidate.state_.mission;
  const scoring::MissionGoal goal{mission.goal_a, mission.goal_b, mission.quarter_limit};
  scoring::ScoringService scoring;
  auto winner = scoring.find_winner(scores, goal);
  if (best == 0)
    winner.bits = 0;
  candidate.state_.play.winners = winner.bits;
  candidate.state_.score = static_cast<std::int32_t>(best);
  const auto result =
      scoring.mission_end(static_cast<std::uint8_t>(candidate.state_.quarter - 1), goal, winner);
  candidate.state_.play.ended = result != scoring::MissionEnd::kContinue;
  candidate.phase_ = candidate.state_.play.ended ? Phase::kMissionEnd : Phase::kPlayerTurn;
  if (eos::state::validate(candidate.state_) != eos::state::StateError::kNone)
    return unavailable;
  *this = std::move(candidate);
  return {};
}

} // namespace eos::game
