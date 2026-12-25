// Balance sheet screen, headless (P11 T10): the Deposit and Make Loan clicks change the bank.
#include <cstdint>
#include <string>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/BalanceSheet.hpp"
#include "../frontend/screens/TopBar.hpp"
#include "../game/queries/Calendar.hpp"
#include "../game/queries/Finance.hpp"
#include "Require.hpp"
#include "imgui.h"
#include "imgui_internal.h"

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;
using Op = eos::game::finance::BankOperation;

struct Fixture {
  eos::app::GameSession session;
  fe::UiState ui;
  eos::imgui::Headless headless;

  // Mission 0, slot 1 Human, slot 2 Computer, rule flags off.
  Fixture() {
    fe::openNewGame(ui);
    ui.setup.seed = 0;
    fe::setMission(ui, 0);
    fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kComputer);
    fe::Intents start;
    start.list.push_back(fe::setupGameOf(ui.setup));
    apply(start);
    EOS_REQUIRE(ui.screen == fe::Screen::Gameplay && ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
    frames(2);
  }

  const eos::game::Game &game() const {
    return session.game();
  }

  void apply(const fe::Intents &intents) {
    if (intents.list.empty())
      return;
    fe::afterOutcomes(ui, session.apply(intents), session.game());
  }

  // One frame of the top bar and the Balance sheet; its intents are applied.
  void frame() {
    fe::Intents out;
    headless.frame([&] {
      fe::drawTopBar(game(), ui, out);
      if (ui.tab == fe::Tab::Balance)
        fe::drawBalanceSheet(game(), ui, out);
    });
    apply(out);
  }

  void frames(int count) {
    for (int i = 0; i < count; ++i)
      frame();
  }

  // A click needs three frames before the widget reports pressed (T1).
  bool click(const std::string &label) {
    if (!headless.click(label))
      return false;
    frames(4);
    return true;
  }

  void press(ImGuiKey key) {
    ImGui::GetIO().AddKeyEvent(key, true);
    frames(1);
    ImGui::GetIO().AddKeyEvent(key, false);
    frames(2);
  }

  // Types into the focused field one character at a time; no Enter.
  void type(const std::string &characters) {
    for (const char c : characters) {
      const char one[2] = {c, '\0'};
      ImGui::GetIO().AddInputCharactersUTF8(one);
      frames(2);
    }
  }
};

// A bad amount in a bank field and in Trade Cash, typed on the Balance tab.
void typeBadAmounts(Fixture &f) {
  EOS_REQUIRE(f.click("Amount##deposit"));
  f.type("12.55");
  EOS_REQUIRE(f.click("Amount##tradecash"));
  f.type("1.55");
  EOS_REQUIRE(f.headless.drawn("Amount##deposit##bad"));
  EOS_REQUIRE(f.headless.drawn("Amount##tradecash##bad"));
}

void requireNewFields(Fixture &f) {
  EOS_REQUIRE(f.click("Balance"));
  for (const auto *entry :
       {&f.ui.deposit, &f.ui.withdraw, &f.ui.pay, &f.ui.borrow, &f.ui.tradeCash})
    EOS_REQUIRE(entry->text() == "0.0");
  for (const char *field : {"deposit", "withdraw", "payloan", "makeloan", "tradecash"})
    EOS_REQUIRE(!f.headless.drawn("Amount##" + std::string(field) + "##bad"));
  EOS_REQUIRE(!f.headless.drawn("Use one decimal place, like 12.5"));
}

// Clicks a point of the display with the mouse.
void clickAt(Fixture &f, ImVec2 at) {
  ImGui::GetIO().AddMousePosEvent(at.x, at.y);
  f.frames(2);
  ImGui::GetIO().AddMouseButtonEvent(0, true);
  f.frames(2);
  ImGui::GetIO().AddMouseButtonEvent(0, false);
  f.frames(3);
}

// Picks entry `row` (0-based) of the top bar's player list. A combo is not recorded, so it
// is found by its place: 24 pixels left of the News button.
void choosePlayer(Fixture &f, int row) {
  ImVec2 newsMin;
  ImVec2 newsMax;
  EOS_REQUIRE(f.headless.bounds("News", newsMin, newsMax));
  clickAt(f, ImVec2(newsMin.x - 24.0f - 40.0f, (newsMin.y + newsMax.y) * 0.5f));
  const auto &popups = ImGui::GetCurrentContext()->OpenPopupStack;
  EOS_REQUIRE(popups.Size == 1 && popups[0].Window != nullptr);
  const ImGuiWindow *list = popups[0].Window;
  clickAt(
      f,
      ImVec2(
          list->Pos.x + list->Size.x * 0.5f,
          list->Pos.y + ImGui::GetStyle().WindowPadding.y +
              static_cast<float>(row) * ImGui::GetTextLineHeightWithSpacing() +
              ImGui::GetTextLineHeight() * 0.5f));
}

// The money fields are new after a new game, a load, a restart and a change of player, and
// keep their text over a change of tab.
void checkMoneyFieldsReset() {
  Fixture f;
  // Back to the Title and New Game again, with two Human players.
  const auto start = [&] {
    fe::Intents title;
    title.list.push_back(fe::BackToTitle{});
    f.apply(title);
    fe::openNewGame(f.ui);
    f.ui.setup.seed = 0;
    fe::setSlotType(f.ui.setup, 1, eos::game::PlayerKind::kHuman);
    fe::Intents in;
    in.list.push_back(fe::setupGameOf(f.ui.setup));
    f.apply(in);
    EOS_REQUIRE(fe::closeTopModal(f.ui, f.game()));
    EOS_REQUIRE(fe::closeTopModal(f.ui, f.game()));
    f.frames(2);
  };
  start();
  EOS_REQUIRE(f.click("Balance"));

  typeBadAmounts(f);
  EOS_REQUIRE(f.click("Stations"));
  EOS_REQUIRE(f.click("Balance"));
  EOS_REQUIRE(f.ui.deposit.text() == "12.55" && f.ui.tradeCash.text() == "1.55");
  EOS_REQUIRE(f.headless.drawn("Amount##deposit##bad"));
  EOS_REQUIRE(f.headless.drawn("Amount##tradecash##bad"));

  start(); // new game
  requireNewFields(f);

  typeBadAmounts(f);
  fe::afterOutcome(f.ui, f.session.load(f.session.save().blob), f.game());
  f.frames(2);
  requireNewFields(f);

  typeBadAmounts(f);
  fe::Intents restart;
  restart.list.push_back(fe::RestartMission{});
  f.apply(restart);
  EOS_REQUIRE(fe::closeTopModal(f.ui, f.game()));
  EOS_REQUIRE(fe::closeTopModal(f.ui, f.game()));
  f.frames(2);
  requireNewFields(f);

  typeBadAmounts(f);
  EOS_REQUIRE(f.ui.player == 0);
  choosePlayer(f, 1);
  EOS_REQUIRE(f.ui.player == 1);
  requireNewFields(f);
}

// The gift lines of a Rebalanced game: what the givers and the receiver are told (P17 T2).
void checkGiftLines() {
  Fixture f;
  fe::Intents title;
  title.list.push_back(fe::BackToTitle{});
  f.apply(title);
  fe::openNewGame(f.ui);
  f.ui.setup.seed = 0;
  f.ui.setup.rebalanced = true;
  fe::setSlotType(f.ui.setup, 1, eos::game::PlayerKind::kHuman);
  fe::setSlotType(f.ui.setup, 2, eos::game::PlayerKind::kHuman);
  fe::Intents start;
  start.list.push_back(fe::setupGameOf(f.ui.setup));
  f.apply(start);
  EOS_REQUIRE(fe::closeTopModal(f.ui, f.game()));
  EOS_REQUIRE(fe::closeTopModal(f.ui, f.game()));

  // Players 1 and 2 are ahead of player 0 in technology 0, player 1 the most.
  eos::state::GameState state;
  EOS_REQUIRE(static_cast<bool>(eos::state::load(state, f.session.save().blob)));
  auto &tech = state.technologies[0];
  tech.level_letter = {'A', 'C', 'B', 'A'};
  tech.level_progress = {0, 40, 0, 0};
  const auto saved = eos::state::save(state);
  EOS_REQUIRE(static_cast<bool>(saved));
  fe::afterOutcome(f.ui, f.session.load(saved.blob), f.game());
  f.frames(2);

  EOS_REQUIRE(f.click("Balance"));
  EOS_REQUIRE(f.headless.drawn(
      "A player receives one technology a quarter, up to D 00. Of several, the one that helps "
      "most counts."));
  EOS_REQUIRE(!f.headless.drawn("Gifts of last quarter"));

  fe::Intents gifts;
  gifts.list.push_back(fe::trade(fe::TradeKind::kTechnology, 1, 0, 0));
  gifts.list.push_back(fe::trade(fe::TradeKind::kTechnology, 2, 0, 0));
  gifts.list.push_back(fe::trade(fe::TradeKind::kCash, 1, 0, 100));
  f.apply(gifts);
  fe::Intents next;
  next.list.push_back(eos::game::Command{eos::game::NextQuarter{}});
  f.apply(next);
  while (f.ui.modal != fe::Modal::None)
    EOS_REQUIRE(fe::closeTopModal(f.ui, f.game()));

  const auto names = f.game().playerSetups();
  const std::string what = q::nameText(f.game().state().technologies[0].name.bytes);
  const auto shows = [&](std::size_t player) {
    f.ui.player = player;
    f.ui.tab = fe::Tab::Balance;
    f.frames(3);
    EOS_REQUIRE(f.headless.drawn("Gifts of last quarter"));
  };
  shows(1);
  EOS_REQUIRE(f.headless.drawn(what + " to " + names[0].name + ": arrived, C 40"));
  EOS_REQUIRE(f.headless.drawn("Cash to " + names[0].name + ": arrived, 10.0"));
  shows(2);
  EOS_REQUIRE(f.headless.drawn(
      what + " to " + names[0].name + ": did not count, another gift helped more"));
  shows(0);
  EOS_REQUIRE(f.headless.drawn(what + " from " + names[1].name + ", to C 40"));
  EOS_REQUIRE(f.headless.drawn("Cash from " + names[1].name + ", 10.0"));
  EOS_REQUIRE(!f.headless.drawn(what + " from " + names[2].name + ", to B 00"));
}

} // namespace

int main() {
  checkMoneyFieldsReset();
  checkGiftLines();

  Fixture f;
  EOS_REQUIRE(f.click("Balance"));
  EOS_REQUIRE(f.ui.tab == fe::Tab::Balance);

  // Every Income Summary caption, the bank rows and the trading rows are drawn.
  for (const char *caption :
       {"Last Quarter Cash",
        "Expected Earnings",
        "Actual Earnings",
        "Operating Expenses",
        "Profit / Loss",
        "This Quarter Cash",
        "Cash Now",
        "Savings",
        "Cash to Loan",
        "Total Cash Available",
        "Cash On Hand",
        "Loan Limit",
        "Loan Room",
        "Trading",
        "A gift arrives at the start of next quarter."}) {
    EOS_REQUIRE(f.headless.drawn(caption));
  }

  // 50% deposit, then Deposit: savings grow by the amount, cash falls by it.
  const auto before = q::bank(f.game(), 0);
  EOS_REQUIRE(f.click("50%##deposit"));
  const auto deposit = fe::bankPreset(Op::kDeposit, 50, before).ticks();
  EOS_REQUIRE(f.ui.deposit.amount().ticks() == deposit);
  EOS_REQUIRE(f.click("Deposit"));
  const auto afterDeposit = q::bank(f.game(), 0);
  EOS_REQUIRE(afterDeposit.savings.ticks() == before.savings.ticks() + deposit);
  EOS_REQUIRE(afterDeposit.cash.ticks() + deposit == before.cash.ticks());
  // The field is 0.0 again, so a second press does nothing.
  EOS_REQUIRE(f.ui.deposit.text() == "0.0" && !f.headless.click("Deposit"));

  // Borrow 10.0 (100 ticks), then Make Loan: loans grow by 10.0.
  EOS_REQUIRE(afterDeposit.loanRoom.ticks() >= 100);
  f.ui.borrow.preset(eos::model::Megacredits::from_ticks_unchecked(100));
  f.frames(1);
  EOS_REQUIRE(f.click("Make Loan"));
  const auto afterLoan = q::bank(f.game(), 0);
  EOS_REQUIRE(afterLoan.loans.ticks() == afterDeposit.loans.ticks() + 100);

  // A typed amount counts without Enter: 12.5 (125 ticks), then the button.
  EOS_REQUIRE(afterLoan.loanRoom.ticks() >= 125);
  EOS_REQUIRE(f.click("Amount##makeloan"));
  f.type("12.5");
  EOS_REQUIRE(f.ui.borrow.amount().ticks() == 125);
  EOS_REQUIRE(f.click("Make Loan"));
  const auto typedLoan = q::bank(f.game(), 0);
  EOS_REQUIRE(typedLoan.loans.ticks() == afterLoan.loans.ticks() + 125);
  EOS_REQUIRE(f.ui.borrow.text() == "0.0" && !f.headless.click("Make Loan"));

  EOS_REQUIRE(typedLoan.cash.ticks() >= 125);
  EOS_REQUIRE(f.click("Amount##tradecash"));
  f.type("12.5");
  EOS_REQUIRE(f.ui.tradeCash.amount().ticks() == 125);
  EOS_REQUIRE(f.click("Trade Cash"));
  EOS_REQUIRE(q::bank(f.game(), 0).cash.ticks() + 125 == typedLoan.cash.ticks());
  EOS_REQUIRE(f.ui.tradeCash.text() == "0.0" && !f.headless.click("Trade Cash"));

  // A bad amount: the outline and the message at once, a disabled button, no intent.
  const auto untouched = q::bank(f.game(), 0);
  const std::string form = "Use one decimal place, like 12.5";
  EOS_REQUIRE(!f.headless.drawn("Amount##deposit##bad"));
  EOS_REQUIRE(f.click("Amount##deposit"));
  f.type("12.55");
  EOS_REQUIRE(f.headless.drawn("Amount##deposit##bad") && f.headless.drawn(form));
  EOS_REQUIRE(!f.headless.click("Deposit"));
  EOS_REQUIRE(q::bank(f.game(), 0).savings == untouched.savings);
  // The text stays when the field loses focus.
  EOS_REQUIRE(f.click("Amount##withdraw"));
  EOS_REQUIRE(f.ui.deposit.text() == "12.55" && f.headless.drawn(form));
  // One digit less: the button sends the corrected amount.
  EOS_REQUIRE(f.click("Amount##deposit"));
  f.press(ImGuiKey_End); // the focus selected the whole text
  f.press(ImGuiKey_Backspace);
  EOS_REQUIRE(f.ui.deposit.text() == "12.5");
  EOS_REQUIRE(!f.headless.drawn("Amount##deposit##bad") && !f.headless.drawn(form));
  EOS_REQUIRE(f.click("Deposit"));
  EOS_REQUIRE(q::bank(f.game(), 0).savings.ticks() == untouched.savings.ticks() + 125);

  // Over the limit: the game's reason.
  EOS_REQUIRE(f.click("Amount##withdraw"));
  f.type("999999");
  EOS_REQUIRE(f.headless.drawn("The amount is more than your savings."));
  EOS_REQUIRE(!f.headless.click("Withdraw"));
  // Esc gives the last good text again (not the one the field had at focus), and only that.
  f.press(ImGuiKey_Escape);
  EOS_REQUIRE(f.click("Amount##withdraw"));
  f.type("3.55");
  EOS_REQUIRE(f.headless.drawn("Amount##withdraw##bad"));
  f.press(ImGuiKey_Escape);
  EOS_REQUIRE(f.ui.withdraw.text() == "3.5" && f.ui.tab == fe::Tab::Balance);
  EOS_REQUIRE(!f.headless.drawn("Amount##withdraw##bad"));

  // Trade Cash over the limit.
  EOS_REQUIRE(f.click("Amount##tradecash"));
  f.type("999999");
  EOS_REQUIRE(f.headless.drawn("The amount is more than your cash on hand."));
  EOS_REQUIRE(!f.headless.click("Trade Cash"));

  // Deposit of Max leaves no cash; the field is 0.0 and not red.
  EOS_REQUIRE(f.click("Max##deposit"));
  EOS_REQUIRE(f.click("Deposit"));
  EOS_REQUIRE(q::bank(f.game(), 0).cash.ticks() == 0);
  EOS_REQUIRE(!f.headless.drawn("Amount##deposit##bad"));
  EOS_REQUIRE(!f.headless.click("Deposit"));
  return 0;
}
