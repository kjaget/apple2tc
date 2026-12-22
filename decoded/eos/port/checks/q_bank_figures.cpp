// Last quarter's figures against the original (P13 T6): every case of
// vectors/bank-figures.tsv (kb/analysis/bank_capture.py, finance.md 4.5), and the loan
// room as the limit of Make Loan.
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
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
using eos::game::LegalAction;
using eos::game::LegalActionKind;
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
  player.set_savings({});
  player.set_loans({});
  player.module_count_prev.fill(0);
  player.charges_2.fill({});
  player.pad_1cc.fill(0);
  for (std::size_t m = 0; m < 40; ++m)
    state.module_definitions[m].operating_cost_copy = {};
  for (std::size_t m = 9; m <= 28; ++m) {
    player.set_research_count(m, 0);
    player.set_research_count_prev(m, 0);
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
      player.set_savings(ticks(row.value));
    else if (row.name == "loans")
      player.set_loans(ticks(row.value));
    else if (row.name == "count_prev")
      player.module_count_prev[m] = count;
    else if (row.name == "research_prev")
      player.set_research_count_prev(m, count);
    else if (row.name == "research_now")
      player.set_research_count(m, count);
    else if (row.name == "charge_last")
      player.charges_2[m - 9] = ticks(row.value);
    else if (row.name == "use_percent")
      player.pad_1cc[m - 9] = static_cast<std::uint8_t>(row.value);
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

LegalAction borrow(std::uint32_t amount) {
  LegalAction action;
  action.kind = LegalActionKind::kBank;
  action.player = 0;
  action.bank_operation = eos::game::finance::BankOperation::kMakeLoan;
  action.amount_ticks = amount;
  return action;
}

} // namespace

int main() {
  const auto cases = readCases();
  EOS_REQUIRE(cases.size() == 11);
  std::size_t compared = 0;
  std::size_t differing = 0;
  for (const auto &test : cases) {
    auto controller = start(test);
    const auto &game = controller.game();
    for (const auto &row : test.rows) {
      if (row.kind != "out")
        continue;
      ++compared;
      const auto value = figure(game, row);
      if (value != row.value) {
        ++differing;
        std::cout << test.name << ' ' << row.name << ": port " << value << ", original "
                  << row.value << '\n';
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
  std::cout << cases.size() << " cases, " << compared << " figures, " << differing
            << " differing\n";
  EOS_REQUIRE(differing == 0);
  return 0;
}
