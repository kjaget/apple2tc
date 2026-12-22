// Balance sheet screen, headless (P11 T10): the Deposit and Make Loan clicks change the bank.
#include <cstdint>
#include <string>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/BalanceSheet.hpp"
#include "../frontend/screens/TopBar.hpp"
#include "../game/queries/Finance.hpp"
#include "Require.hpp"
#include "imgui.h"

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
    EOS_REQUIRE(fe::closeTopModal(ui));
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

} // namespace

int main() {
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
        "Trading"}) {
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

  EOS_REQUIRE(typedLoan.cash.ticks() >= 125);
  EOS_REQUIRE(f.click("Amount##tradecash"));
  f.type("12.5");
  EOS_REQUIRE(f.ui.tradeCash.amount().ticks() == 125);
  EOS_REQUIRE(f.click("Trade Cash"));
  EOS_REQUIRE(q::bank(f.game(), 0).cash.ticks() + 125 == typedLoan.cash.ticks());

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

  // Deposit of Max leaves no cash: the sent amount no longer fits, yet is not red.
  EOS_REQUIRE(f.click("Max##deposit"));
  EOS_REQUIRE(f.click("Deposit"));
  EOS_REQUIRE(q::bank(f.game(), 0).cash.ticks() == 0);
  EOS_REQUIRE(!f.headless.drawn("Amount##deposit##bad"));
  EOS_REQUIRE(!f.headless.click("Deposit"));
  return 0;
}
