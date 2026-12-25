#include "Trading.hpp"

#include "Calendar.hpp"

namespace eos::game::queries {
namespace {

bool present(const Game &game, std::size_t player) {
  return player < game.state().players.size() &&
      game.playerSetups()[player].kind != PlayerKind::kEmpty;
}

// A level as a number: letter x 100 + number, A 00 = 0.
int levelValue(finance::TechnologyLevel level) {
  return (level.letter - 'A') * 100 + level.number;
}

} // namespace

TechnologyGift technologyGift(
    const eos::state::GameState &state,
    std::size_t player,
    std::size_t partner,
    std::size_t technology) {
  using Refusal = TechnologyGift::Refusal;
  const auto &tech = state.technologies[technology];
  const auto &rules = state.play.rules;
  finance::TechnologyLevel offered{tech.level_letter[player], tech.level_progress[player]};
  const finance::TechnologyLevel theirs{tech.level_letter[partner], tech.level_progress[partner]};
  const int cap = rules.giftLevelCap;
  if (cap != 0 && levelValue(offered) > cap) {
    offered = {static_cast<std::uint8_t>('A' + cap / 100), static_cast<std::uint8_t>(cap % 100)};
  }
  if (rules.oneTechnologyGift) {
    // Only the player's own gifts: another giver's is not told.
    for (const auto &gift : state.gifts) {
      if (gift.kind == eos::state::Gift::Kind::kTechnology && gift.giver == player &&
          gift.recipient == partner)
        return {Refusal::kAlreadyThisQuarter, offered};
    }
  }
  if (theirs.lower_than(offered))
    return {Refusal::kNone, offered};
  if (!rules.oneTechnologyGift)
    return {Refusal::kNothingNew, offered};
  return {cap != 0 && levelValue(theirs) >= cap ? Refusal::kAtCap : Refusal::kHasLevel, offered};
}

std::vector<std::size_t> tradePartners(const Game &game, std::size_t player) {
  std::vector<std::size_t> result;
  if (!present(game, player))
    return result;
  for (std::size_t p = 0; p < game.state().players.size(); ++p) {
    if (p != player && present(game, p))
      result.push_back(p);
  }
  return result;
}

bool giftsArriveNextQuarter(const Game &game) {
  return game.state().play.rules.sameTime;
}

std::vector<std::size_t> tradableModules(const Game &game, std::size_t player) {
  std::vector<std::size_t> result;
  if (!present(game, player))
    return result;
  const auto &record = game.state().players[player];
  for (std::size_t m = 0; m < game.state().module_definitions.size(); ++m) {
    if (record.ready_stock[m] > 0)
      result.push_back(m);
  }
  return result;
}

std::vector<TradableTechnology>
tradableTechnologies(const Game &game, std::size_t player, std::size_t partner) {
  std::vector<TradableTechnology> result;
  if (!present(game, player) || !present(game, partner) || player == partner)
    return result;
  const auto &technologies = game.state().technologies;
  for (std::size_t t = 0; t < technologies.size(); ++t) {
    const auto &tech = technologies[t];
    const auto gift = technologyGift(game.state(), player, partner, t);
    const finance::TechnologyLevel theirs{tech.level_letter[partner], tech.level_progress[partner]};
    if (gift.refusal == TechnologyGift::Refusal::kNone)
      result.push_back({t, nameText(tech.name.bytes), gift.level, theirs});
  }
  return result;
}

std::vector<LastGift> lastGifts(const Game &game, std::size_t player) {
  std::vector<LastGift> result;
  if (!present(game, player))
    return result;
  const auto &state = game.state();
  for (const auto &gift : state.gift_results) {
    const bool given = gift.giver == player;
    if (!given && (gift.recipient != player || !gift.arrived))
      continue;
    LastGift last;
    last.given = given;
    last.other = given ? gift.recipient : gift.giver;
    last.kind = gift.kind;
    last.item = gift.item;
    last.amount = gift.amount;
    last.level = {gift.letter, gift.progress};
    if (!gift.arrived) {
      // Only a technology does not arrive. Another one that did helped more, unless the
      // receiver has this level by now.
      last.outcome = LastGift::Outcome::kNoLongerHelped;
      for (const auto &other : state.gift_results) {
        if (!other.arrived || other.kind != gift.kind || other.recipient != gift.recipient)
          continue;
        const auto &tech = state.technologies[gift.item];
        const finance::TechnologyLevel now{
            tech.level_letter[gift.recipient], tech.level_progress[gift.recipient]};
        if (other.item == gift.item || now.lower_than(last.level))
          last.outcome = LastGift::Outcome::kOtherHelpedMore;
      }
    }
    result.push_back(last);
  }
  return result;
}

} // namespace eos::game::queries
