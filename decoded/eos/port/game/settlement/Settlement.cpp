#include "Settlement.hpp"

#include <algorithm>

namespace eos::game::settlement {

SettlementReport SettlementService::settleQuarter(SettlementState &state,
                                                  eos::model::RandomSource &rng) {
  SettlementReport report;
  for (std::size_t i = 0; i < kSettlementStepCount; ++i) {
    report.status[i] = statusOf(static_cast<SettlementStep>(i));
  }
  report.error = accounts(state);
  if (report.error != eos::model::MoneyError::kNone)
    return report;
  report.steps_run = 1;
  stationBonuses(state);
  colonySupply(state);
  missionPoints(state);
  technologies(state, rng);
  chargeRanking(state);
  usePercent(state);
  income(state);
  researchRolls(state, rng);
  technologyLevels(state, rng);
  sponsors(state, rng);
  upkeep(state, rng);
  priceRises(state, rng);
  advanceAndDeliveries(state, rng);
  report.steps_run = kSettlementStepCount;
  return report;
}

eos::model::MoneyError SettlementService::accounts(SettlementState &state) {
  runMarker(SettlementStep::kAccounts);
  std::array<eos::model::Megacredits, 4> savings{};
  std::array<eos::model::Megacredits, 4> loans{};
  for (std::size_t i = 0; i < state.players.size(); ++i) {
    if (state.players[i].empty)
      continue;
    const auto &account = state.players[i].account;
    const auto grown_savings = interest(account.savings, constants::kSavingsInterest);
    if (!grown_savings)
      return grown_savings.error;
    const auto grown_loans = interest(account.loans, constants::kLoanInterest);
    if (!grown_loans)
      return grown_loans.error;
    savings[i] = grown_savings.value;
    loans[i] = grown_loans.value;
  }
  for (std::size_t i = 0; i < state.players.size(); ++i) {
    auto &player = state.players[i];
    if (player.empty)
      continue;
    player.last_quarter_cash = player.account.cash;
    player.account.savings = savings[i];
    player.account.loans = loans[i];
    if (player.player_type == eos::model::raw(eos::model::PlayerType::kHumanBeforeSettlement)) {
      player.player_type = eos::model::raw(eos::model::PlayerType::kHuman);
    }
  }
  state.research_tries.fill(0);
  state.advanced_research_tries.fill(0);
  state.station_quotas.fill(0);
  state.probe_quotas.fill(0);
  state.outer_planet_permission.fill(false);
  state.news.clear();
  return eos::model::MoneyError::kNone;
}

// Step 2 ($E1B0, turn.md 4.3 step 2), for every station of class >= $20: bit 0 one
// research try, bit 1 the scoring quotas (+3 stations, +7 probes) and the outer-planet
// permission from planet 4 on, bit 2 +2 on every technology level number of the owner
// (while < 199), bit 4 one research try for modules 24-26. Bit 3 (station permits) is
// applied by game/Turn.cpp, which owns $920C.
void SettlementService::stationBonuses(SettlementState &state) {
  runMarker(SettlementStep::kStationBonuses);
  for (const auto &station : state.stations) {
    const auto o = station.owner;
    if (o >= state.players.size() || station.station_class < 0x20)
      continue;
    const auto code = station.station_class;
    if ((code & 0x01) != 0)
      ++state.research_tries[o];
    if ((code & 0x02) != 0) {
      state.station_quotas[o] = static_cast<std::uint8_t>(state.station_quotas[o] + 3);
      state.probe_quotas[o] = static_cast<std::uint8_t>(state.probe_quotas[o] + 7);
      if (station.planet >= 4)
        state.outer_planet_permission[o] = true;
    }
    if ((code & 0x04) != 0) {
      for (auto &technology : state.technologies) {
        if (technology.level_number[o] < 199)
          technology.level_number[o] = static_cast<std::uint8_t>(technology.level_number[o] + 2);
      }
    }
    if ((code & 0x10) != 0)
      ++state.advanced_research_tries[o];
  }
}

namespace {

constexpr std::size_t kFirstCommerce = 9;
constexpr std::size_t kLastCommerce = 27;

std::int64_t commerceCount(const PlayerSettlementState &player, std::size_t m) {
  return player.module_count[m] > player.research_count[m]
      ? player.module_count[m] - player.research_count[m]
      : 0;
}

bool links(const TechnologySettlementState &technology, std::size_t m) {
  return std::find(technology.linked.begin(), technology.linked.end(),
                   static_cast<std::uint8_t>(m)) != technology.linked.end();
}

} // namespace

// Step 7 ($E794, turn.md 4.3 step 7), m = 9..27, each player. Port choices where the KB
// is silent: averages are integer divisions over the c linked technologies, all
// arithmetic is signed 64 bit, and a zero divisor (D, E48) gives slope 0, so the use
// percent is then 50 + L clamped.
void SettlementService::usePercent(SettlementState &state) {
  runMarker(SettlementStep::kUsePercent);
  for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
    std::int64_t c = 0, sumD = 0, sumNow = 0;
    for (const auto &technology : state.technologies) {
      if (!links(technology, m))
        continue;
      ++c;
      sumD += technology.value_d;
      sumNow += technology.value_now;
    }
    for (std::size_t p = 0; p < state.players.size(); ++p) {
      auto &player = state.players[p];
      if (player.empty)
        continue;
      auto &use = player.use_percent[m - kFirstCommerce];
      if (c == 0 || commerceCount(player, m) == 0) {
        use = 1;
        continue;
      }
      std::int64_t sumLevel = 0;
      for (const auto &technology : state.technologies) {
        if (links(technology, m))
          sumLevel += technology.level_number[p];
      }
      const std::int64_t level = sumLevel / c;
      const std::int64_t demandD = sumD / c * 100;
      const std::int64_t value = sumNow / c * 1000 / 2000;
      const std::int64_t fair = state.base_charge[m].ticks() * value / 1000;
      const std::int64_t e44 = demandD != 0 ? fair * 100 / demandD : 0;
      const std::int64_t e4c = e44 * value / 2000;
      const std::int64_t e48 = e44 * 1050 / 100 - e4c;
      const std::int64_t slope = e48 != 0 ? 100000 / e48 : 0;
      const std::int64_t charge = player.charge[m - kFirstCommerce].ticks();
      std::int64_t u = charge >= fair ? 50 + level - (charge - fair) * slope / 1000
                                      : 50 + level + (fair - charge) * slope / 1000;
      u = std::clamp<std::int64_t>(u, 0, 250);
      use = static_cast<std::uint8_t>(u + 1);
    }
  }
}

// Step 8 ($E939, turn.md 4.3 step 8), m = 9..27. The demand is shared out by lowering
// every nonzero use percent by 1 until the modules in use fit it; the cash is then
// commerce_count * min(use, 100) * charge / 100. A type no technology links to has no
// demand figure and pays nothing (port choice).
void SettlementService::income(SettlementState &state) {
  runMarker(SettlementStep::kIncome);
  for (std::size_t m = kFirstCommerce; m <= kLastCommerce; ++m) {
    std::int64_t c = 0, sumC = 0, sumNow = 0;
    for (const auto &technology : state.technologies) {
      if (!links(technology, m))
        continue;
      ++c;
      sumC += technology.value_c;
      sumNow += technology.value_now;
    }
    if (c == 0)
      continue;
    const std::int64_t demand = sumC * 220 / c + sumNow / c / 20;
    const auto total = [&] {
      std::int64_t sum = 0;
      for (const auto &player : state.players) {
        if (!player.empty)
          sum += commerceCount(player, m) * player.use_percent[m - kFirstCommerce];
      }
      return sum;
    };
    while (total() > demand) {
      for (auto &player : state.players) {
        auto &use = player.use_percent[m - kFirstCommerce];
        if (use > 0)
          --use;
      }
    }
    for (auto &player : state.players) {
      if (player.empty)
        continue;
      auto &use = player.use_percent[m - kFirstCommerce];
      use = std::min<std::uint8_t>(use, 100);
      const std::int64_t earned =
          commerceCount(player, m) * use * player.charge[m - kFirstCommerce].ticks() / 100;
      const std::int64_t cash = static_cast<std::int64_t>(player.account.cash.ticks()) + earned;
      player.account.cash = eos::model::Megacredits::from_ticks_unchecked(
          static_cast<std::uint32_t>(std::min<std::int64_t>(cash, 0xFFFFFFFFLL)));
    }
  }
}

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

GrowthDraw drawGrowth(std::uint8_t spread, std::uint16_t base, std::uint8_t random,
                      eos::model::RandomSource &rng) {
  const std::int32_t drawn = spread == 0
      ? 0
      : static_cast<std::int32_t>(rng.next(spread, "technologies:factor")) + spread / 3;
  std::int32_t v = drawn;
  std::int32_t q = spread == 0 ? 0 : 2 * drawn / spread;
  if ((v & 1) != 0) {
    v = -v;
    q = -q;
  }
  const std::int32_t factor = v + base + random;
  GrowthDraw result;
  result.factor = static_cast<std::uint32_t>(std::max<std::int32_t>(factor, 0));
  result.trend = static_cast<std::uint8_t>(q & 0xFF);
  return result;
}

std::uint32_t drawGrowthFactor(std::uint8_t spread, std::uint16_t base, std::uint8_t random,
                               eos::model::RandomSource &rng) {
  return drawGrowth(spread, base, random, rng).factor;
}

// Step 5 ($E5CE, turn.md 4.3 step 5): value_prev = value_now; then 13 passes, each
// growing every technology by value_now = value_now * f / 10000 + 1 and lowering f by
// 20 while byte 2 of value_now (bits 8-15) is >= $2B. In each of the first 4 passes
// r = rand(96) re-draws the factor of technology r AND 15 (op 55) and queues news
// `62 08 t (q+2) $64 $64` (news.md 2.3 row 3); r >= 89 also re-draws $6F = rand(90).
// Port choices where the KB is silent: in a pass the growth comes before the event; a
// factor is not lowered below 0; op 55's spread
// is the re-drawn technology's own +$2E (the observed state pair of turn.md section 1,
// 2624 -> 3440 and 1418 -> 1007 in one quarter, needs a spread of about 200, which only
// the +$2E = 250 records give).
void SettlementService::technologies(SettlementState &state,
                                     eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kTechnologies);
  for (auto &technology : state.technologies)
    technology.value_prev = technology.value_now;
  constexpr int kPasses = 13;
  constexpr int kEventPasses = 4;
  for (int pass = 0; pass < kPasses; ++pass) {
    for (auto &technology : state.technologies) {
      const auto grown = static_cast<std::uint64_t>(technology.value_now) * technology.factor /
              10000U + 1U;
      technology.value_now = static_cast<std::uint32_t>(std::min<std::uint64_t>(grown, 0xFFFFFFFFU));
      if (((technology.value_now >> 8U) & 0xFFU) >= 0x2BU && technology.factor >= 20)
        technology.factor -= 20;
    }
    if (pass >= kEventPasses)
      continue;
    const auto r = rng.next(96, "technologies:event"); // unexplained: GAM-24
    auto &chosen = state.technologies[r & 15U];
    const auto draw = drawGrowth(chosen.spread, state.growth_base, state.growth_random, rng);
    chosen.factor = draw.factor;
    (void)events::EventService::queue_news(
        state.news, events::kNewsMarkets, static_cast<std::uint8_t>(r & 15U),
        static_cast<std::uint8_t>(draw.trend + 2), events::kNewsRandomField,
        events::kNewsRandomField, rng);
    if (r >= 89)
      state.growth_random = static_cast<std::uint8_t>(rng.next(90, "technologies:base"));
  }
}

// Step 10 ($EB64, turn.md 4.3 step 10): per player, each technology's points are 5 per
// Enhancement and 20 per Breakthrough of its linked module types (up to the first
// kNoLinkedModule); P = ceil(points / linked) + progress; the letter rises by P / 100
// and progress = P mod 100; tech points are the sum of ((letter - 'A') * 100 +
// progress) * weight / 100. Then one news `62 01 t i $64 $64` with t = rand(16) and i =
// rand(4), the index of the technology's sentence (news.md 2.3 row 4).
void SettlementService::technologyLevels(SettlementState &state,
                                         eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kTechnologyLevels);
  for (std::size_t p = 0; p < state.players.size(); ++p) {
    auto &player = state.players[p];
    if (player.empty)
      continue;
    std::uint32_t tech = 0;
    for (auto &technology : state.technologies) {
      std::uint32_t points = 0;
      std::uint32_t linked = 0;
      for (const auto m : technology.linked) {
        if (m == TechnologySettlementState::kNoLinkedModule)
          break;
        ++linked;
        if (m < player.enhancements.size())
          points += 5U * player.enhancements[m] + 20U * player.breakthroughs[m];
      }
      std::uint32_t total = technology.progress[p];
      if (linked != 0)
        total += (points + linked - 1) / linked;
      technology.letter[p] = static_cast<std::uint8_t>(technology.letter[p] + total / 100);
      technology.progress[p] = static_cast<std::uint8_t>(total % 100);
      const std::int32_t level =
          (static_cast<std::int32_t>(technology.letter[p]) - 'A') * 100 + technology.progress[p];
      if (level > 0)
        tech += static_cast<std::uint32_t>(level) * technology.weight / 100;
    }
    player.tech_points = static_cast<std::uint16_t>(std::min<std::uint32_t>(tech, 0xFFFF));
  }
  const auto technology = rng.next(16, "technology-levels:news-technology"); // unexplained: GAM-24
  const auto sentence = rng.next(4, "technology-levels:news-sentence");
  (void)events::EventService::queue_news(
      state.news, events::kNewsTechnology, static_cast<std::uint8_t>(technology),
      static_cast<std::uint8_t>(sentence), events::kNewsRandomField, events::kNewsRandomField,
      rng);
}

// Step 11 ($EC95, turn.md 4.3 step 11; news.md 2.3 row 5), only when Sponsors ($0019) is
// on, players p = 3..0: t = rand(16); S = ((sum of t's 4 letters - 260) * 100 + sum of its
// 4 progress + 20) / 2; when (letter[p] - 'A') * 100 + progress[p] >= S, t's sponsor (+$2D)
// = p and news `62 02 (16p + t) (t AND 3) $64 $64`. An empty slot is skipped (port choice,
// as in the other steps).
void SettlementService::sponsors(SettlementState &state,
                                 eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kSponsors);
  if (!state.sponsors_enabled)
    return;
  for (std::size_t p = state.players.size(); p-- > 0;) {
    if (state.players[p].empty)
      continue;
    const auto t = rng.next(16, "sponsors:technology") & 15U; // unexplained: GAM-24
    auto &technology = state.technologies[t];
    std::int32_t letters = 0;
    std::int32_t progress = 0;
    for (std::size_t i = 0; i < 4; ++i) {
      letters += technology.letter[i];
      progress += technology.progress[i];
    }
    const std::int32_t threshold = ((letters - 260) * 100 + progress + 20) / 2;
    const std::int32_t level =
        (static_cast<std::int32_t>(technology.letter[p]) - 'A') * 100 + technology.progress[p];
    if (level < threshold)
      continue;
    technology.sponsor = static_cast<std::uint8_t>(p);
    (void)events::EventService::queue_news(
        state.news, events::kNewsSponsor, static_cast<std::uint8_t>(16U * p + t),
        static_cast<std::uint8_t>(t & 3U), events::kNewsRandomField, events::kNewsRandomField,
        rng);
  }
}

// Step 12 ($ED46, turn.md 4.3 step 12, HT8; news.md 2.3 row 6). Only the tail is ported:
// players p = 3..0, when the 32-bit cash is negative, loan -= cash, news `62 09 p i $64 $64`
// with i = rand(4), cash = 0. The upkeep before it (op_cost per module, op 59's sponsor
// refunds, module_count_prev) is not ported (kb/notes/port-gaps.md), so the cash only goes
// negative when it already was.
void SettlementService::upkeep(SettlementState &state, eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kUpkeep);
  for (std::size_t p = state.players.size(); p-- > 0;) {
    auto &account = state.players[p].account;
    if (state.players[p].empty || static_cast<std::int32_t>(account.cash.ticks()) >= 0)
      continue;
    const std::uint32_t owed = 0U - account.cash.ticks();
    account.loans = eos::model::Megacredits::from_ticks_unchecked(account.loans.ticks() + owed);
    const auto sentence = rng.next(4, "upkeep:news-sentence");
    (void)events::EventService::queue_news(
        state.news, events::kNewsLoan, static_cast<std::uint8_t>(p),
        static_cast<std::uint8_t>(sentence), events::kNewsRandomField, events::kNewsRandomField,
        rng);
    account.cash = eos::model::Megacredits{};
  }
}

namespace {

// price * (base + rand(1000)) / 10000. The product is taken in 64 bits and the result
// kept to 32 (port choice: the width of the original's product is not in the KB).
eos::model::Megacredits raised(eos::model::Megacredits price, std::uint32_t base,
                               eos::model::RandomSource &rng, const char *label) {
  const std::uint64_t factor = base + rng.next(1000, label);
  return eos::model::Megacredits::from_ticks_unchecked(
      static_cast<std::uint32_t>(price.ticks() * factor / 10000U));
}

} // namespace

// Step 13 ($EDE7, turn.md 4.3 step 13; news.md 2.3 row 7), modules m = 38..0: op_cost of
// last quarter = op_cost; rand(100) < 5: op_cost = op_cost * (12000 + rand(1000)) / 10000,
// i = rand(4), news `62 05 m i $64 $64`; then rand(100) < 5: cost = cost * (11000 +
// rand(1000)) / 10000, i = rand(4), news `62 06 m i $64 $64`. Prices only rise.
void SettlementService::priceRises(SettlementState &state, eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kPriceRises);
  constexpr std::size_t kLastModule = 38;
  constexpr std::uint32_t kChance = 5;
  for (std::size_t m = kLastModule + 1; m-- > 0;) {
    auto &prices = state.module_prices[m];
    prices.op_cost_last = prices.op_cost;
    if (rng.next(100, "price-rises:op-cost") < kChance) {
      prices.op_cost = raised(prices.op_cost, 12000, rng, "price-rises:op-cost-factor");
      const auto sentence = rng.next(4, "price-rises:op-cost-sentence");
      (void)events::EventService::queue_news(
          state.news, events::kNewsOpCostRise, static_cast<std::uint8_t>(m),
          static_cast<std::uint8_t>(sentence), events::kNewsRandomField,
          events::kNewsRandomField, rng);
    }
    if (rng.next(100, "price-rises:cost") < kChance) {
      prices.cost = raised(prices.cost, 11000, rng, "price-rises:cost-factor");
      const auto sentence = rng.next(4, "price-rises:cost-sentence");
      (void)events::EventService::queue_news(
          state.news, events::kNewsCostRise, static_cast<std::uint8_t>(m),
          static_cast<std::uint8_t>(sentence), events::kNewsRandomField,
          events::kNewsRandomField, rng);
    }
  }
}

void SettlementService::advanceAndDeliveries(SettlementState &state,
                                             eos::model::RandomSource &rng) {
  runMarker(SettlementStep::kAdvanceAndDeliveries);
  ++state.quarter;
  // Step 15's shuttle news (turn.md 4.3 step 15; news.md 2.3 row 8): up to 100 tries of
  // r = rand(20); the first kind-4 record r with its flag (+$0F) set queues `62 00 r i $64
  // $64` with i = rand(10). The deliveries themselves are done by game/Turn.cpp.
  constexpr int kTries = 100;
  for (int i = 0; i < kTries; ++i) {
    const auto r = rng.next(20, "deliveries:news-record"); // unexplained: GAM-24
    if (r < state.shuttle_flags.size() && state.shuttle_flags[r] != 0) {
      const auto topic = rng.next(10, "deliveries:news-topic"); // unexplained: GAM-24
      (void)events::EventService::queue_news(
          state.news, events::kNewsShuttle, static_cast<std::uint8_t>(r),
          static_cast<std::uint8_t>(topic), events::kNewsRandomField, events::kNewsRandomField,
          rng);
      break;
    }
  }
}

}  // namespace eos::game::settlement
