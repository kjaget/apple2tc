// The Balance page (P11 T10): the figures of last quarter, the bank, what is given to other
// players, and what is told of the gifts (P17 T2).
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <optional>
#include <random>
#include <string>
#include <variant>
#include <vector>

#include "../frontend/Format.hpp"
#include "../frontend/screens/MoneyFlow.hpp"
#include "../game/queries/Calendar.hpp"
#include "../game/queries/Finance.hpp"
#include "../game/queries/Trading.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;
using Op = eos::game::finance::BankOperation;

const std::string kForm = "Use one decimal place, like 12.5";
const std::string kNextQuarter = "A gift arrives at the start of next quarter.";

// The ten figures of the original's income statement, and which modules earned them.
void checkFigures(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  EOS_REQUIRE(f.click("Balance") && f.ui.tab == fe::Tab::Balance);
  EOS_REQUIRE(f.drawn("FIRST QUARTER") && f.drawn("NOTHING EARNED YET") && f.drawn(kNextQuarter));
  EOS_REQUIRE(f.drawn("No module was in commerce last quarter."));

  f.start(Demo::kYear);
  EOS_REQUIRE(f.click("Balance") && !f.drawn("NOTHING EARNED YET"));
  std::vector<std::int64_t> ticks;
  for (const auto &row : q::incomeStatement(f.game(), 0)) {
    EOS_REQUIRE(row.value.has_value());
    ticks.push_back(row.value->ticks());
  }
  const auto shown = [&](std::size_t row) { return f.drawn(fe::ticksText(ticks[row])); };
  for (const char *caption :
       {"LAST QUARTER",
        "AT FULL USE",
        "EARNED",
        "USED",
        "QUARTER BEGAN",
        "CASH NOW",
        "Cash",
        "Savings",
        "Can be borrowed",
        "Within reach"})
    EOS_REQUIRE(f.drawn(caption));
  EOS_REQUIRE(
      shown(0) && shown(1) && shown(2) && shown(5) && shown(6) && shown(7) && shown(8) && shown(9));
  EOS_REQUIRE(ticks[4] != 0 && f.drawn(ticks[4] < 0 ? "LOSS" : "PROFIT"));
  EOS_REQUIRE(f.drawn(fe::delta(eos::model::MegacreditDelta::from_ticks(ticks[4]))));
  EOS_REQUIRE(
      f.drawn(fe::ticksText(ticks[2]) + " earned, " + fe::ticksText(ticks[3]) + " to operate"));

  // The first of the modules that earned; the others scroll.
  const auto books = fe::booksOf(f.game(), 0);
  EOS_REQUIRE(!books.earners.empty() && f.drawn(books.earners.front().name + "##earner"));
}

// The bands of the earners, in a list `list` high whose first row stands `scrolled` above its top:
// no two of those in view meet at any point, and none is higher than its row at the console. A band
// of a row that is scrolled away does not cover one in view.
void requireClearBands(const fe::Books &books, float list, float view, float scrolled) {
  const float listTop = 200, listBottom = listTop + list,
              high = fe::earnerRowHigh(books.earners.size(), list), gap = fe::earnerRowGap();
  std::vector<fe::Spring> springs;
  for (std::size_t i = 0; i < books.earners.size(); ++i)
    springs.push_back(fe::springOf(
        std::round(listTop - scrolled + static_cast<float>(i) * (high + gap)),
        high,
        listTop,
        listBottom));
  const auto most = fe::largestSum(books);
  const float broad = fe::trunkWidth(most, view);
  const auto bands =
      fe::earnerBands(books, springs, broad / static_cast<float>(most), listTop + list * 0.6f);

  std::size_t earned = 0;
  for (const auto &row : books.earners)
    earned += row.receive && row.receive->ticks() > 0 ? 1U : 0U;
  EOS_REQUIRE(bands.size() == earned);

  std::vector<eos::skin::Line> upper, lower;
  for (const auto &band : bands) {
    EOS_REQUIRE(band.bottom > band.top && band.inBottom >= band.inTop);
    EOS_REQUIRE(band.bottom - band.top < springs[band.row].high);
    upper.push_back(fe::bandEdge(400, 560, 620, band.top, band.inTop));
    lower.push_back(fe::bandEdge(400, 560, 620, band.bottom, band.inBottom));
  }
  for (std::size_t i = 0; i < bands.size(); ++i)
    for (std::size_t j = i + 1; j < bands.size(); ++j) {
      if (!bands[i].seen && !bands[j].seen)
        continue;
      EOS_REQUIRE(lower[i].size() == upper[j].size());
      for (std::size_t p = 0; p < lower[i].size(); ++p) {
        EOS_REQUIRE(lower[i][p].x == upper[j][p].x);
        EOS_REQUIRE(lower[i][p].y <= upper[j][p].y + 0.01f);
      }
    }
  // At the console, those in view are clear of each other and keep the proportions of the money.
  const fe::Band *before = nullptr;
  float least = 1e9f, largest = 0;
  for (const auto &band : bands) {
    if (!band.seen)
      continue;
    EOS_REQUIRE(!before || band.top - before->bottom > 1.0f);
    before = &band;
    const float per =
        (band.bottom - band.top) / static_cast<float>(books.earners[band.row].receive->ticks());
    if (band.bottom - band.top > eos::skin::px(4)) {
      least = std::min(least, per);
      largest = std::max(largest, per);
    }
  }
  EOS_REQUIRE(largest == 0 || largest <= least * 1.01f);
}

// The streams from the modules: of the demo games and of books that are made up.
void checkStreams(const Setting &setting) {
  UiFixture f(setting);
  // About the list of earners and the view between the consoles, in px of 1920 x 1080.
  const bool small = setting.height < 1080;
  const float list = small ? 780.0f : 820.0f, view = small ? 920.0f : 960.0f;
  const auto at = [&](const fe::Books &books, float scrolled) {
    requireClearBands(books, eos::skin::px(list), eos::skin::px(view), eos::skin::px(scrolled));
  };
  for (const Demo demo : {Demo::kYear, Demo::kFull, Demo::kLoss, Demo::kRich}) {
    f.start(demo);
    const auto books = fe::booksOf(f.game(), 0);
    EOS_REQUIRE(!books.earners.empty());
    for (const float scrolled : {0.0f, 31.0f, 240.0f})
      at(books, scrolled);
  }

  std::mt19937 random(20261);
  const auto below = [&](std::uint32_t n) { return static_cast<std::uint32_t>(random() % n); };
  for (std::size_t round = 0; round < 400; ++round) {
    fe::Books books;
    const std::size_t count = round < 20 ? 1 : 1 + below(20);
    const std::uint32_t scale = round % 2 ? 2000 : 200000;
    std::int64_t all = 0;
    for (std::size_t i = 0; i < count; ++i) {
      std::uint32_t ticks = below(scale);
      if (round % 5 == 1)
        ticks = scale; // all the same
      if (round % 5 == 2)
        ticks = i == count / 2 ? scale * 40 : 1 + below(3); // one earns nearly everything
      q::CommerceRow row{};
      row.receive = eos::model::Megacredits::from_ticks_unchecked(ticks);
      books.earners.push_back(row);
      all += ticks;
    }
    books.income[2] = all;
    books.income[3] = below(scale);
    books.income[4] = books.income[2] - books.income[3];
    at(books, round % 3 ? 0.0f : static_cast<float>(below(600)));
  }
  // The trunk grows with the money.
  EOS_REQUIRE(fe::trunkWidth(100, eos::skin::px(960)) < fe::trunkWidth(5000, eos::skin::px(960)));
  EOS_REQUIRE(fe::trunkWidth(5000, eos::skin::px(960)) < fe::trunkWidth(20000, eos::skin::px(960)));
}

// A module of last quarter is opened in Commerce by a double click, or from the keyboard.
void checkEarnerRows(const Setting &setting) {
  UiFixture f(setting);
  const auto open = [&] {
    f.start(Demo::kYear);
    f.ui.focus = fe::UiState::Focus::None;
    EOS_REQUIRE(f.click("Balance"));
    return fe::booksOf(f.game(), 0).earners;
  };
  const auto marked = [&](std::size_t id) {
    return f.ui.tab == fe::Tab::Commerce && f.ui.focus == fe::UiState::Focus::Module &&
        f.ui.focusIndex == id;
  };
  auto earners = open();
  EOS_REQUIRE(earners.size() > 1);
  const std::string row = earners[0].name + "##earner";
  EOS_REQUIRE(f.click(row));
  f.frames(40);
  EOS_REQUIRE(f.ui.tab == fe::Tab::Balance && f.ui.focus == fe::UiState::Focus::None);
  EOS_REQUIRE(f.tip());

  f.pointAt(row);
  for (const bool down : {true, false, true, false}) {
    ImGui::GetIO().AddMouseButtonEvent(0, down);
    f.frames(2);
  }
  f.frames(4);
  EOS_REQUIRE(marked(earners[0].id) && f.drawn(earners[0].name + "##markedModule"));

  for (const ImGuiKey key : {ImGuiKey_Enter, ImGuiKey_Space}) {
    earners = open();
    EOS_REQUIRE(f.click(row));
    f.key(ImGuiKey_DownArrow); // to the next row
    EOS_REQUIRE(f.ui.tab == fe::Tab::Balance);
    f.key(key);
    EOS_REQUIRE(marked(earners[1].id));
  }
}

void checkBank(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  EOS_REQUIRE(f.click("Balance"));

  // 50% and Deposit: savings grow by the amount, cash falls by it. The tank shows it before.
  const auto before = q::bank(f.game(), 0);
  EOS_REQUIRE(!f.enabled("Withdraw") && !f.enabled("Max##withdraw")); // no savings yet
  EOS_REQUIRE(!f.drawn("WILL BE LEFT") && f.click("50%##deposit"));
  const auto deposit = fe::bankPreset(Op::kDeposit, 50, before).ticks();
  EOS_REQUIRE(deposit != 0 && f.ui.deposit.amount().ticks() == deposit && f.drawn("WILL BE LEFT"));
  EOS_REQUIRE(f.click("Deposit"));
  auto now = q::bank(f.game(), 0);
  EOS_REQUIRE(
      now.savings.ticks() == before.savings.ticks() + deposit &&
      now.cash.ticks() + deposit == before.cash.ticks());
  // The field is 0.0 again, so a second press does nothing.
  EOS_REQUIRE(f.ui.deposit.text() == "0.0" && !f.enabled("Deposit") && !f.drawn("WILL BE LEFT"));
  EOS_REQUIRE(f.click("Max##withdraw") && f.drawn("WILL BE THERE") && f.click("Withdraw"));
  now = q::bank(f.game(), 0);
  EOS_REQUIRE(now.savings.ticks() == 0 && now.cash.ticks() == before.cash.ticks());

  // A typed amount counts without Enter.
  EOS_REQUIRE(!f.enabled("Pay Loan") && now.loanRoom.ticks() >= 125);
  EOS_REQUIRE(f.click("Amount##makeloan"));
  f.type("12.5");
  EOS_REQUIRE(f.ui.borrow.amount().ticks() == 125 && f.click("Make Loan"));
  now = q::bank(f.game(), 0);
  EOS_REQUIRE(now.loans.ticks() == 125 && now.cash.ticks() == before.cash.ticks() + 125);
  EOS_REQUIRE(f.ui.borrow.text() == "0.0" && !f.enabled("Make Loan"));
  EOS_REQUIRE(f.click("Max##payloan") && f.click("Pay Loan"));
  now = q::bank(f.game(), 0);
  EOS_REQUIRE(now.loans.ticks() == 0 && now.cash.ticks() == before.cash.ticks());

  // A bad amount: the outline and the message at once, a key that is off, nothing sent.
  const auto untouched = q::bank(f.game(), 0);
  EOS_REQUIRE(!f.drawn("Amount##deposit##bad") && f.click("Amount##deposit"));
  f.type("12.55");
  EOS_REQUIRE(f.drawn("Amount##deposit##bad") && f.drawn(kForm) && !f.enabled("Deposit"));
  EOS_REQUIRE(q::bank(f.game(), 0).savings == untouched.savings);
  // The text stays when the field loses focus.
  EOS_REQUIRE(f.click("Amount##withdraw") && f.ui.deposit.text() == "12.55" && f.drawn(kForm));
  // One digit less: the key sends the corrected amount.
  EOS_REQUIRE(f.click("Amount##deposit"));
  f.key(ImGuiKey_End); // the focus selected the whole text
  f.key(ImGuiKey_Backspace);
  EOS_REQUIRE(f.ui.deposit.text() == "12.5" && !f.drawn("Amount##deposit##bad") && !f.drawn(kForm));
  EOS_REQUIRE(
      f.click("Deposit") &&
      q::bank(f.game(), 0).savings.ticks() == untouched.savings.ticks() + 125);

  // Too much: the game's reason. Esc gives the last good text again (not the one that the field had
  // at focus), and only that.
  EOS_REQUIRE(f.click("Amount##withdraw"));
  f.type("999999");
  EOS_REQUIRE(f.drawn("The amount is more than your savings.") && !f.enabled("Withdraw"));
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(f.click("Amount##withdraw"));
  f.type("3.55");
  EOS_REQUIRE(f.drawn("Amount##withdraw##bad"));
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(
      f.ui.withdraw.text() == "3.5" && f.ui.tab == fe::Tab::Balance &&
      !f.drawn("Amount##withdraw##bad"));

  // Max leaves no cash; the field is 0.0 and not red.
  EOS_REQUIRE(
      f.click("Max##deposit") && f.click("Deposit") && q::bank(f.game(), 0).cash.ticks() == 0);
  EOS_REQUIRE(!f.drawn("Amount##deposit##bad") && !f.enabled("Deposit"));
}

// Cash, a module and a technology for another player.
void checkTrade(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  f.edit([](auto &state) {
    state.technologies[0].level_progress[0] = 40;
    state.technologies[3].level_progress[0] = 20;
    state.players[0].ready_stock[9] = 1;
    state.players[0].ready_stock[14] = 1;
  });
  EOS_REQUIRE(f.click("Balance"));
  const auto before = q::bank(f.game(), 0);
  EOS_REQUIRE(f.click("Amount##tradecash"));
  f.type("12.55");
  EOS_REQUIRE(f.drawn("Amount##tradecash##bad") && !f.enabled("Trade Cash"));
  f.key(ImGuiKey_Backspace);
  EOS_REQUIRE(f.ui.tradeCash.amount().ticks() == 125 && f.click("Trade Cash"));
  EOS_REQUIRE(q::bank(f.game(), 0).cash.ticks() + 125 == before.cash.ticks());
  EOS_REQUIRE(f.ui.tradeCash.text() == "0.0" && !f.enabled("Trade Cash"));
  EOS_REQUIRE(f.click("Amount##tradecash"));
  f.type("999999");
  EOS_REQUIRE(f.drawn("The amount is more than your cash on hand.") && !f.enabled("Trade Cash"));

  EOS_REQUIRE(f.click("Module##trade") && f.ui.tradeKind == 1);
  EOS_REQUIRE(
      !f.drawn("Trade Cash") && f.drawn("Trade Module") &&
      !f.enabled("Trade Module")); // none chosen
  EOS_REQUIRE(q::tradableModules(f.game(), 0).size() == 2);
  EOS_REQUIRE(
      f.click("Solar Collector##trademodule9") &&
      f.ui.tradeModule == std::optional<std::size_t>(9));
  EOS_REQUIRE(
      f.click("Trade Module") && q::tradableModules(f.game(), 0) == std::vector<std::size_t>{14});
  EOS_REQUIRE(!f.drawn("Solar Collector##trademodule9") && !f.enabled("Trade Module"));

  EOS_REQUIRE(f.click("Technology##trade") && f.ui.tradeKind == 2);
  const auto technologies = q::tradableTechnologies(f.game(), 0, 1);
  EOS_REQUIRE(technologies.size() == 2 && technologies[1].technology == 3);
  EOS_REQUIRE(f.click(technologies[1].name + "##tradetech3") && f.ui.tradeTechnology == 3);
  EOS_REQUIRE(f.enabled("Trade Technology"));
  f.ui.tradeTechnology = 7; // not one of them
  f.frames(2);
  EOS_REQUIRE(f.drawn("Trade Technology") && !f.enabled("Trade Technology"));
  EOS_REQUIRE(f.click(technologies[1].name + "##tradetech3"));
  const auto was = f.session.save().blob;
  EOS_REQUIRE(f.click("Trade Technology") && f.session.save().blob != was);
  EOS_REQUIRE(f.click("Cash##trade") && f.drawn("Trade Cash"));
}

// Of several players the one that is pressed gets it.
void checkPartners(const Setting &setting) {
  UiFixture f(setting);
  f.start(Demo::kYear);
  EOS_REQUIRE(f.click("Balance"));
  const auto &setups = f.game().playerSetups();
  EOS_REQUIRE(!f.drawn(setups[0].name + "##partner0") && f.ui.partner == 1);
  for (const std::size_t to : {std::size_t{3}, std::size_t{2}, std::size_t{1}}) {
    EOS_REQUIRE(f.click(setups[to].name + "##partner" + std::to_string(to)) && f.ui.partner == to);
    EOS_REQUIRE(f.click("Amount##tradecash"));
    f.type("1.5");
    f.sent.clear();
    EOS_REQUIRE(f.click("Trade Cash") && f.sent.size() == 1 && f.sent.front().accepted);
    const auto &gift =
        std::get<eos::game::TradeCash>(std::get<eos::game::Command>(f.sent.front().intent));
    EOS_REQUIRE(gift.player == 0 && gift.recipient == to);
  }
}

// A bad amount in a field of the bank and in Trade Cash.
void typeBadAmounts(UiFixture &f) {
  EOS_REQUIRE(f.click("Amount##deposit"));
  f.type("12.55");
  EOS_REQUIRE(f.click("Amount##tradecash"));
  f.type("1.55");
  EOS_REQUIRE(f.drawn("Amount##deposit##bad") && f.drawn("Amount##tradecash##bad"));
}

void requireNewFields(UiFixture &f) {
  EOS_REQUIRE(f.click("Balance"));
  for (const auto *entry :
       {&f.ui.deposit, &f.ui.withdraw, &f.ui.pay, &f.ui.borrow, &f.ui.tradeCash})
    EOS_REQUIRE(entry->text() == "0.0");
  for (const char *field : {"deposit", "withdraw", "payloan", "makeloan", "tradecash"})
    EOS_REQUIRE(
        f.drawn("Amount##" + std::string(field)) &&
        !f.drawn("Amount##" + std::string(field) + "##bad"));
  EOS_REQUIRE(!f.drawn(kForm));
}

// The money fields are new after a new game, a load, a restart and a change of player, and keep
// their text over a change of tab.
void checkFieldsReset(const Setting &setting) {
  UiFixture f(setting);
  const auto start = [&] {
    f.start([](fe::UiState &ui) { fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kHuman); });
  };
  start();
  EOS_REQUIRE(f.click("Balance"));
  typeBadAmounts(f);
  EOS_REQUIRE(f.click("Stations") && f.click("Balance"));
  EOS_REQUIRE(f.ui.deposit.text() == "12.55" && f.ui.tradeCash.text() == "1.55");
  EOS_REQUIRE(f.drawn("Amount##deposit##bad") && f.drawn("Amount##tradecash##bad"));

  start();
  requireNewFields(f);
  typeBadAmounts(f);
  f.load(f.session.save().blob);
  requireNewFields(f);
  typeBadAmounts(f);
  f.send(fe::RestartMission{});
  f.closeDialogs();
  requireNewFields(f);
  typeBadAmounts(f);
  const std::string second = f.game().playerSetups()[1].name;
  EOS_REQUIRE(
      f.ui.player == 0 && f.click("##playerchip") && f.click(second + "##player1") &&
      f.ui.player == 1);
  requireNewFields(f);
}

// The gift lines of a Rebalanced game: what the givers and the receiver are told.
void checkGiftLines(const Setting &setting) {
  UiFixture f(setting);
  f.start([](fe::UiState &ui) {
    ui.setup.rebalanced = true;
    fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kHuman);
    fe::setSlotType(ui.setup, 2, eos::game::PlayerKind::kHuman);
  });
  // Players 1 and 2 are ahead of player 0 in technology 0, player 1 the most.
  f.edit([](auto &state) {
    state.technologies[0].level_letter = {'A', 'C', 'B', 'A'};
    state.technologies[0].level_progress = {0, 40, 0, 0};
  });
  EOS_REQUIRE(f.click("Balance") && f.drawn(kNextQuarter) && !f.drawn("GIFTS OF LAST QUARTER"));
  // The rule is told where a technology is chosen, or by the tip of the key when there is no room.
  const std::string rule =
      "A player receives one technology a quarter, up to D 00.\nOf several, the one that helps most counts.";
  EOS_REQUIRE(!f.drawn(rule) && f.click("Technology##trade") && !f.tip());
  if (!f.drawn(rule)) {
    EOS_REQUIRE(setting.height < 1080);
    f.pointAt("Trade Technology");
    EOS_REQUIRE(f.tip());
  }
  EOS_REQUIRE(f.click("Cash##trade"));

  f.send(fe::trade(fe::TradeKind::kTechnology, 1, 0, 0));
  f.send(fe::trade(fe::TradeKind::kTechnology, 2, 0, 0));
  f.send(fe::trade(fe::TradeKind::kCash, 1, 0, 100));
  f.send(fe::nextQuarter());
  f.closeDialogs();

  const auto names = f.game().playerSetups();
  const std::string what = q::nameText(f.game().state().technologies[0].name.bytes);
  const auto shows = [&](std::size_t player) {
    f.ui.player = player;
    f.ui.tab = fe::Tab::Balance;
    f.frames(3);
    EOS_REQUIRE(f.drawn("GIFTS OF LAST QUARTER"));
  };
  shows(1);
  EOS_REQUIRE(f.drawn(what + " to " + names[0].name + ": arrived, C 40"));
  EOS_REQUIRE(f.drawn("Cash to " + names[0].name + ": arrived, 10.0"));
  shows(2);
  EOS_REQUIRE(f.drawn(what + " to " + names[0].name + ": did not count, another gift helped more"));
  shows(0);
  // Whatever is chosen to be given now.
  for (const char *kind : {"Module##trade", "Technology##trade", "Cash##trade"}) {
    EOS_REQUIRE(f.click(kind));
    EOS_REQUIRE(f.drawn(what + " from " + names[1].name + ", to C 40"));
    EOS_REQUIRE(f.drawn("Cash from " + names[1].name + ", 10.0"));
    EOS_REQUIRE(!f.drawn(what + " from " + names[2].name + ", to B 00"));
  }
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkFigures(setting);
    checkStreams(setting);
    checkEarnerRows(setting);
    checkBank(setting);
    checkTrade(setting);
    checkPartners(setting);
    checkFieldsReset(setting);
    checkGiftLines(setting);
  });
  std::cout << "ui_balance passed\n";
  return 0;
}
