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
    fe::setSlotType(ui.setup, 1, fe::SlotType::Computer);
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
  EOS_REQUIRE(f.ui.deposit == static_cast<std::int64_t>(deposit));
  EOS_REQUIRE(f.click("Deposit"));
  const auto afterDeposit = q::bank(f.game(), 0);
  EOS_REQUIRE(afterDeposit.savings.ticks() == before.savings.ticks() + deposit);
  EOS_REQUIRE(afterDeposit.cash.ticks() + deposit == before.cash.ticks());

  // Borrow 10.0 (100 ticks), then Make Loan: loans grow by 10.0.
  EOS_REQUIRE(afterDeposit.loanRoom.ticks() >= 100);
  f.ui.borrow = 100;
  EOS_REQUIRE(f.click("Make Loan"));
  const auto afterLoan = q::bank(f.game(), 0);
  EOS_REQUIRE(afterLoan.loans.ticks() == afterDeposit.loans.ticks() + 100);
  return 0;
}
