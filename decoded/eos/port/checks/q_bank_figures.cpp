// Last quarter's figures against the original (P13 T6): every case of
// vectors/bank-figures.tsv (kb/analysis/bank_capture.py, finance.md 4.5), and the loan
// room as the limit of Make Loan. The port differs on purpose in the sponsor part of the
// expenses (game/finance/LastQuarter.hpp); those figures have their own values here.
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "../game/Controller.hpp"
#include "../game/queries/Commerce.hpp"
#include "../game/queries/Finance.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::PlayerKind;
using eos::game::SetupGame;
using eos::model::Megacredits;
namespace q = eos::game::queries;

struct Row {
  std::string kind;
  std::string name;
  std::size_t module{}; // 0 for a player value
  std::int64_t value{};
};

struct Case {
  std::string name;
  std::vector<Row> rows;
};

std::vector<Case> readCases() {
  const std::string source = __FILE__;
  const auto path = source.substr(0, source.find_last_of('/')) + "/vectors/bank-figures.tsv";
  std::ifstream in(path);
  EOS_REQUIRE(in.good());
  std::string line;
  std::getline(in, line);
  EOS_REQUIRE(line == "case\tkind\tname\tmodule\tvalue");
  std::vector<Case> cases;
  while (std::getline(in, line)) {
    std::istringstream fields(line);
    std::string name, module;
    Row row;
    EOS_REQUIRE(static_cast<bool>(fields >> name >> row.kind >> row.name >> module >> row.value));
    row.module = module == "-" ? 0 : std::stoul(module);
    if (cases.empty() || cases.back().name != name)
      cases.push_back({name, {}});
    cases.back().rows.push_back(row);
  }
  return cases;
}

Megacredits ticks(std::int64_t value) {
  return Megacredits::from_ticks_unchecked(static_cast<std::uint32_t>(value));
}

// Player 0 and the modules' costs hold the `in` rows of the case, 0 where there is none.
void apply(eos::state::GameState &state, const Case &test) {
  auto &player = state.players[0];
  player.cash = player.last_quarter_cash = Megacredits{};
  player.savings = {};
  player.loans = {};
  player.module_count_prev.fill(0);
  player.charge_last_quarter.fill({});
  player.use_percent.fill(0);
  for (std::size_t m = 0; m < 40; ++m)
    state.module_definitions[m].operating_cost_copy = {};
  for (std::size_t m = 9; m <= 28; ++m) {
    player.research_count[m - eos::model::Player::kFirstCommerceType] = 0;
    player.research_count_prev[m - eos::model::Player::kFirstCommerceType] = 0;
  }
  // Every module type open, so that Commerce lists each of 9..27.
  for (auto &technology : state.technologies) {
    technology.level_letter_opaque[0] = 'Z';
    technology.pad_34[0] = 255;
    technology.const_64 = 100;
  }
  // The sponsored types as the linked types of one technology of player 0.
  auto &sponsored = state.technologies[0];
  std::size_t linked = 0;

  for (const auto &row : test.rows) {
    if (row.kind != "in")
      continue;
    const auto m = row.module;
    const auto count = static_cast<std::uint16_t>(row.value);
    if (row.name == "cash")
      player.cash = ticks(row.value);
    else if (row.name == "last_quarter_cash")
      player.last_quarter_cash = ticks(row.value);
    else if (row.name == "savings")
      player.savings = ticks(row.value);
    else if (row.name == "loans")
      player.loans = ticks(row.value);
    else if (row.name == "count_prev")
      player.module_count_prev[m] = count;
    else if (row.name == "research_prev")
      player.research_count_prev[m - eos::model::Player::kFirstCommerceType] = count;
    else if (row.name == "research_now")
      player.research_count[m - eos::model::Player::kFirstCommerceType] = count;
    else if (row.name == "charge_last")
      player.charge_last_quarter[m - 9] = ticks(row.value);
    else if (row.name == "use_percent")
      player.use_percent[m - 9] = static_cast<std::uint8_t>(row.value);
    else if (row.name == "op_last")
      state.module_definitions[m].operating_cost_copy = ticks(row.value);
    else if (row.name == "sponsored") {
      if (linked == 0) {
        sponsored.const_64 = 0;
        sponsored.ids_opaque.fill(eos::model::Technology::kNoLinkedModule);
      }
      EOS_REQUIRE(linked < sponsored.ids_opaque.size());
      sponsored.ids_opaque[linked++] = static_cast<std::uint8_t>(m);
    } else
      EOS_REQUIRE(!"unknown in row");
  }
}

std::int64_t figure(const eos::game::Game &game, const Row &row) {
  const auto rows = q::incomeStatement(game, 0);
  const auto income = [&](std::size_t i) {
    EOS_REQUIRE(rows[i].value);
    return rows[i].value->ticks();
  };
  if (row.name == "expected")
    return income(1);
  if (row.name == "actual")
    return income(2);
  if (row.name == "expenses")
    return income(3);
  if (row.name == "profit")
    return income(4);
  if (row.name == "this_quarter_cash")
    return income(5);
  if (row.name == "loan_limit")
    return q::bank(game, 0).loanLimit.ticks();
  if (row.name == "loan_room") {
    EOS_REQUIRE(income(8) == q::bank(game, 0).loanRoom.ticks());
    return income(8);
  }
  if (row.name == "total_cash")
    return income(9);
  for (const auto &commerce : q::commerceRows(game, 0)) {
    if (commerce.id != row.module)
      continue;
    EOS_REQUIRE(commerce.expect && commerce.receive && commerce.profit);
    if (row.name == "expect")
      return commerce.expect->ticks();
    if (row.name == "receive")
      return commerce.receive->ticks();
    if (row.name == "total_op")
      return commerce.totalOp.ticks();
    if (row.name == "module_profit")
      return commerce.profit->ticks();
  }
  EOS_REQUIRE(!"unknown out row");
  return 0;
}

// A figure where the port differs on purpose from the original: it takes the sponsor part of
// the expenses from the modules in research last quarter, not now (kb/notes/finance.md 4.5).
struct Difference {
  const char *test;
  const char *name;
  std::int64_t value; // the port's
};

constexpr Difference kDifferences[] = {
    // First: 3 in research now, 2 last quarter.
    {"sponsored", "expenses", 160},
    {"sponsored", "profit", 19040},
    {"sponsored", "this_quarter_cash", 21040},
    {"sponsored", "loan_limit", 3808},
    {"sponsored", "loan_room", 3608},
    {"sponsored", "total_cash", 9608},
    // Second: 5 in research now, none last quarter; the original's expenses are below 0.
    {"refund-over", "expenses", 40},
    {"refund-over", "profit", -40},
    {"refund-over", "this_quarter_cash", 1960},
};

Controller start(const Case &test) {
  SetupGame setup;
  setup.mission = 0;
  setup.players[0].name = "Ann";
  setup.players[0].kind = PlayerKind::kHuman;
  setup.players[1].name = "Bob";
  setup.players[1].kind = PlayerKind::kComputer;
  setup.players[2].name = "Cy";
  setup.players[2].kind = PlayerKind::kEmpty;
  setup.players[3].name = "Di";
  setup.players[3].kind = PlayerKind::kEmpty;
  setup.sponsors = true;
  Controller controller;
  EOS_REQUIRE(controller.process(Command{setup}));
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, controller.save().blob)));
  apply(state, test);
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  EOS_REQUIRE(static_cast<bool>(controller.load(saved.blob)));
  return controller;
}

eos::game::Bank borrow(std::uint32_t amount) {
  return {
      0, eos::game::finance::BankOperation::kMakeLoan, Megacredits::from_ticks_unchecked(amount)};
}

} // namespace

int main() {
  const auto cases = readCases();
  EOS_REQUIRE(cases.size() == 12);
  std::size_t compared = 0;
  std::size_t differing = 0;
  std::size_t onPurpose = 0;
  for (const auto &test : cases) {
    auto controller = start(test);
    const auto &game = controller.game();
    for (const auto &row : test.rows) {
      if (row.kind != "out")
        continue;
      ++compared;
      const auto value = figure(game, row);
      auto wanted = row.value;
      for (const auto &difference : kDifferences) {
        if (test.name == difference.test && row.name == difference.name) {
          EOS_REQUIRE(difference.value != row.value);
          wanted = difference.value;
          ++onPurpose;
        }
      }
      if (value != wanted) {
        ++differing;
        std::cout << test.name << ' ' << row.name << ": port " << value << ", expected " << wanted
                  << ", original " << row.value << '\n';
      }
    }
    const auto before = q::bank(game, 0);
    const auto room = before.loanRoom.ticks();
    EOS_REQUIRE(!controller.process(Command{borrow(room + 1)}));
    if (room > 0) {
      EOS_REQUIRE(controller.process(Command{borrow(room)}));
      EOS_REQUIRE(q::bank(game, 0).loans.ticks() == before.loans.ticks() + room);
    }
  }
  std::cout << cases.size() << " cases, " << compared << " figures, " << onPurpose
            << " different on purpose, " << differing << " differing\n";
  EOS_REQUIRE(onPurpose == std::size(kDifferences));
  EOS_REQUIRE(differing == 0);

  // The port's own case: 2 sponsored modules owned last quarter, none of them in research
  // then, 5 in research now. The expenses stay at the cost of the 2.
  const Case own{
      "own-refund-over",
      {{"in", "cash", 0, 5000},
       {"in", "last_quarter_cash", 0, 2000},
       {"in", "savings", 0, 1000},
       {"in", "loans", 0, 200},
       {"in", "count_prev", 9, 2},
       {"in", "research_now", 9, 5},
       {"in", "op_last", 9, 20},
       {"in", "sponsored", 9, 1}}};
  const auto controller = start(own);
  EOS_REQUIRE(figure(controller.game(), {"out", "expenses", 0, 0}) == 40);
  EOS_REQUIRE(figure(controller.game(), {"out", "loan_limit", 0, 0}) == 500);
  return 0;
}
