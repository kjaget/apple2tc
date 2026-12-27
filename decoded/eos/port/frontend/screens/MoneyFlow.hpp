#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../game/queries/Commerce.hpp"
#include "../../game/queries/Finance.hpp"
#include "../skin/Flow.hpp"
#include "../skin/Scene.hpp"
#include "imgui.h"

// The view of the Balance page: where the money of the last quarter went. It runs in streams from
// the modules that earned it to what they cost and into the tank of cash, and pipes join the tank
// with the bank and the other players.
namespace eos::frontend {

// All figures of the page; in ticks what lengths and widths are made of.
struct Books {
  std::array<std::int64_t, game::queries::kIncomeRows> income{}; // the rows of the income statement
  game::queries::Expenses costs;
  game::queries::Bank bank;
  std::vector<game::queries::CommerceRow>
      earners; // what was in commerce last quarter, the best first
  bool atWork = false; // a module is in commerce now

  std::int64_t before() const {
    return income[0];
  }
  std::int64_t atFullUse() const {
    return income[1];
  }
  std::int64_t earned() const {
    return income[2];
  }
  std::int64_t spent() const {
    return income[3];
  }
  std::int64_t profit() const {
    return income[4];
  }
  std::int64_t began() const {
    return income[5];
  }
  std::int64_t cash() const {
    return income[6];
  }
  std::int64_t savings() const {
    return income[7];
  }
  std::int64_t room() const {
    return income[8];
  }
  std::int64_t all() const {
    return income[9];
  }
};

[[nodiscard]] Books booksOf(const game::Game &game, std::size_t player);
[[nodiscard]] std::string ticksText(std::int64_t ticks);

// The rows of the list of earners: how high each is when `count` of them share a list `list` high,
// and what is between two.
[[nodiscard]] float earnerRowHigh(std::size_t count, float list);
[[nodiscard]] float earnerRowGap();

// Where the stream of an earner leaves the console, how high its row is, and whether the row is
// seen there.
struct Spring {
  float y;
  float high;
  bool seen;
};
// Of the row from `top` in a list that is seen from `listTop` to `listBottom`.
[[nodiscard]] Spring springOf(float top, float high, float listTop, float listBottom);

// The width of the trunk, and with it of all streams, in a view `view` wide when the largest of the
// sums in the books is `most` ticks: small sums give narrow streams.
[[nodiscard]] float trunkWidth(std::int64_t most, float view);
[[nodiscard]] std::int64_t largestSum(const Books &books);

// The band of an earner, measured straight up and down: from `top` to `bottom` at the console and
// from `inTop` to `inBottom` in the trunk.
struct Band {
  std::size_t row;
  float top, bottom, inTop, inBottom;
  bool seen;
};
// The bands of the earners that received something, in the order of the rows. In the trunk, which
// begins at `trunkTop`, they lie side by side; `perTick` is its px for each tick.
[[nodiscard]] std::vector<Band>
earnerBands(const Books &books, const std::vector<Spring> &springs, float perTick, float trunkTop);
// One edge of a band: a soft S from the console at `from` to the trunk at `meet`, and level on to
// `end`. All edges have their points at the same places from left to right, so that one which is
// above another at both ends is above it all the way.
[[nodiscard]] skin::Line
bandEdge(float from, float meet, float end, float atConsole, float inTrunk);

// What is about to be moved by the amounts in the fields: into the tank, or out of it.
struct Moves {
  std::int64_t savings = 0, loans = 0, gift = 0;
  float savingsAt = 0, loansAt = 0, giftAt = 0; // where the pipes meet the console
};

// `hover`: the earner the mouse is on.
void drawMoneyFlow(
    ImDrawList *draw,
    const Books &books,
    const std::vector<Spring> &springs,
    const Moves &moves,
    const std::optional<std::size_t> &hover,
    const skin::Scene &scene);

} // namespace eos::frontend
