#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../../game/queries/Commerce.hpp"
#include "../../game/queries/Finance.hpp"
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

// Where the stream of an earner leaves the console, and whether its row is seen there.
struct Spring {
  float y;
  bool seen;
};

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
