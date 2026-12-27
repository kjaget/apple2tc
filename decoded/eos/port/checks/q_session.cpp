// Front-end state, intents and GameSession (P11 T6). No ImGui.
#include <cstddef>
#include <variant>
#include <vector>

#include "../app/GameSession.hpp"
#include "../frontend/Format.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../game/queries/Finance.hpp"
#include "Require.hpp"

namespace {

using namespace eos::frontend;
namespace app = eos::app;
namespace game = eos::game;
using eos::game::construction::UseState;
using eos::model::Megacredits;

// Title -> NewGameSetup -> SetupGame (slot 1 Human, slot 2 Computer) -> Gameplay.
void start(app::GameSession &session, UiState &ui, std::size_t mission = 0) {
  EOS_REQUIRE(ui.screen == Screen::Title);
  openNewGame(ui);
  EOS_REQUIRE(ui.screen == Screen::NewGameSetup);
  ui.setup.seed = 0;
  setMission(ui, mission);
  setSlotType(ui.setup, 1, eos::game::PlayerKind::kComputer);
  EOS_REQUIRE(setupStartable(ui.setup));
  Intents out;
  out.list.push_back(setupGameOf(ui.setup));
  const auto outcomes = session.apply(out);
  EOS_REQUIRE(outcomes.size() == 1 && outcomes[0].accepted);
  afterOutcomes(ui, outcomes, session.game());
}

void check_flow() {
  app::GameSession session;
  UiState ui;
  start(session, ui);
  EOS_REQUIRE(ui.screen == Screen::Gameplay);
  EOS_REQUIRE(ui.modal == Modal::Briefing);
  EOS_REQUIRE(ui.tab == Tab::Stations);
  EOS_REQUIRE(session.game().phase() == game::Phase::kPlayerTurn);
  EOS_REQUIRE(closeTopModal(ui, session.game()) && ui.modal == Modal::News);
  EOS_REQUIRE(closeTopModal(ui, session.game()) && ui.modal == Modal::None);

  // A deposit is accepted.
  const auto bank0 = game::queries::bank(session.game(), ui.player);
  EOS_REQUIRE(bank0.cash.ticks() > 100);
  Intents deposit;
  deposit.list.push_back(bankCommand(ui.player, game::finance::BankOperation::kDeposit, 100));
  auto outcomes = session.apply(deposit);
  afterOutcomes(ui, outcomes, session.game());
  EOS_REQUIRE(outcomes[0].accepted && ui.status.empty());
  const auto bank1 = game::queries::bank(session.game(), ui.player);
  EOS_REQUIRE(bank1.savings.ticks() == bank0.savings.ticks() + 100);
  EOS_REQUIRE(bank1.cash.ticks() == bank0.cash.ticks() - 100);

  // A withdraw larger than savings is refused with a status.
  Intents withdraw;
  withdraw.list.push_back(
      bankCommand(ui.player, game::finance::BankOperation::kWithdraw, bank1.savings.ticks() + 10));
  outcomes = session.apply(withdraw);
  afterOutcomes(ui, outcomes, session.game());
  EOS_REQUIRE(!outcomes[0].accepted);
  EOS_REQUIRE(!ui.status.empty());
  EOS_REQUIRE(
      game::queries::bank(session.game(), ui.player).savings.ticks() == bank1.savings.ticks());

  // Next Quarter opens News and clears the status.
  Intents next;
  next.list.push_back(nextQuarter());
  outcomes = session.apply(next);
  afterOutcomes(ui, outcomes, session.game());
  EOS_REQUIRE(outcomes[0].accepted);
  EOS_REQUIRE(ui.modal == Modal::News);
  EOS_REQUIRE(ui.status.empty());
}

void check_save_load() {
  app::GameSession a;
  UiState ui;
  start(a, ui);
  const auto saved = a.save();
  EOS_REQUIRE(static_cast<bool>(saved));

  app::GameSession b;
  const auto outcome = b.load(saved.blob);
  EOS_REQUIRE(outcome.accepted);
  UiState ui2;
  afterOutcome(ui2, outcome, b.game());
  EOS_REQUIRE(ui2.screen == Screen::Gameplay && ui2.modal == Modal::None);
  EOS_REQUIRE(b.save().blob == saved.blob);

  // Save and load intents are the host's.
  {
    const auto request = a.apply(app::Intent{app::SaveRequested{}});
    EOS_REQUIRE(request.accepted && request.reason.empty());
    EOS_REQUIRE(request.kind == app::IntentKind::kSave);
  }
  {
    const auto request = a.apply(app::Intent{app::LoadRequested{}});
    EOS_REQUIRE(request.accepted && request.reason.empty());
    EOS_REQUIRE(request.kind == app::IntentKind::kLoadRequested);
  }

  // Garbage: the load fails and the state is unchanged.
  const eos::state::Blob garbage(10, 0xAB);
  const auto bad = b.load(garbage);
  EOS_REQUIRE(!bad.accepted && !bad.reason.empty());
  EOS_REQUIRE(b.save().blob == saved.blob);
  UiState ui3;
  afterOutcome(ui3, bad, b.game());
  EOS_REQUIRE(ui3.screen == Screen::Title && !ui3.status.empty());
}

void check_helpers() {
  const auto bank = [] {
    game::queries::Bank b;
    b.cash = Megacredits::from_ticks_unchecked(1000);
    b.savings = Megacredits::from_ticks_unchecked(400);
    return b;
  }();
  using Op = game::finance::BankOperation;
  EOS_REQUIRE(bankPreset(Op::kDeposit, 25, bank).ticks() == 250); // 25.0 of 100.0
  EOS_REQUIRE(bankPreset(Op::kDeposit, 100, bank).ticks() == 1000);
  EOS_REQUIRE(bankPreset(Op::kWithdraw, 50, bank).ticks() == 200);
  EOS_REQUIRE(money(Megacredits::from_ticks_unchecked(12345)) == "1,234.5");
  EOS_REQUIRE(delta(eos::model::MegacreditDelta::from_ticks(120)) == "+12.0");
  EOS_REQUIRE(delta(eos::model::MegacreditDelta::from_ticks(-35)) == "-3.5");

  // The form: mission 0, all rule boxes off; the mission sets them.
  UiState ui;
  EOS_REQUIRE(ui.setup.mission == 0);
  EOS_REQUIRE(!ui.setup.shuttles && !ui.setup.sponsors && !ui.setup.ads);
  setMission(ui, 2);
  EOS_REQUIRE(ui.setup.shuttles && ui.setup.sponsors && ui.setup.ads);
  setMission(ui, 1);
  EOS_REQUIRE(!ui.setup.shuttles && ui.setup.sponsors && ui.setup.ads);
  setMission(ui, 0);
  EOS_REQUIRE(!ui.setup.shuttles && !ui.setup.sponsors && !ui.setup.ads);
  EOS_REQUIRE(
      ui.setup.players[0].name == "Player 1" &&
      ui.setup.players[0].kind == eos::game::PlayerKind::kHuman);
  setSlotType(ui.setup, 1, eos::game::PlayerKind::kComputer);
  EOS_REQUIRE(ui.setup.players[1].name == "Apple 2");
  setSlotType(ui.setup, 0, eos::game::PlayerKind::kEmpty);
  EOS_REQUIRE(!setupStartable(ui.setup)); // no Human

  // changeUse scopes (D13).
  auto one = changeUse(0, 3, 40, UseState::kCommerce, UseScope::kModule);
  EOS_REQUIRE(one.size() == 1);
  EOS_REQUIRE(!std::get<game::ChangeUse>(one[0]).allOfType);
  one = changeUse(0, 3, 40, UseState::kCommerce, UseScope::kStation);
  EOS_REQUIRE(one.size() == 1 && std::get<game::ChangeUse>(one[0]).allOfType);
  const std::vector<StationAnchor> pairs{{0, 5}, {1, 7}, {4, 9}};
  const auto all = changeUse(0, 3, 40, UseState::kCommerce, UseScope::kAllStations, pairs);
  EOS_REQUIRE(all.size() == 3);
  for (std::size_t i = 0; i < 3; ++i) {
    const auto &a = std::get<game::ChangeUse>(all[i]);
    EOS_REQUIRE(a.allOfType && a.station == pairs[i].station && a.cell == pairs[i].anchor);
  }
}

void check_list_continues_after_refusal() {
  app::GameSession session;
  UiState ui;
  start(session, ui);
  const auto before = game::queries::bank(session.game(), ui.player);
  Intents out;
  using Op = game::finance::BankOperation;
  add(out, bankCommand(ui.player, Op::kWithdraw, before.savings.ticks() + 10)); // refused
  add(out, bankCommand(ui.player, Op::kDeposit, 100)); // applied
  const auto outcomes = session.apply(out);
  EOS_REQUIRE(outcomes.size() == 2);
  EOS_REQUIRE(!outcomes[0].accepted && outcomes[1].accepted);
  EOS_REQUIRE(
      game::queries::bank(session.game(), ui.player).savings.ticks() ==
      before.savings.ticks() + 100);
  afterOutcomes(ui, outcomes, session.game());
  EOS_REQUIRE(!ui.status.empty());

  // A refused use change names its station (cell 0 holds no module).
  Intents change;
  add(change, changeUse(ui.player, 0, 0, UseState::kCommerce, UseScope::kModule));
  const auto refused = session.apply(change);
  EOS_REQUIRE(!refused[0].accepted);
  EOS_REQUIRE(refused[0].reason.rfind("Not changed on E ", 0) == 0);

  // All that was refused is told.
  add(change, bankCommand(ui.player, Op::kWithdraw, 1000000));
  const auto both = session.apply(change);
  EOS_REQUIRE(both.size() == 2 && !both[0].accepted && !both[1].accepted);
  afterOutcomes(ui, both, session.game());
  EOS_REQUIRE(ui.status == both[0].reason + "; " + both[1].reason);
}

void check_tabs_and_title() {
  app::GameSession session;
  UiState ui;
  start(session, ui, 0); // Research: Shuttles off
  EOS_REQUIRE(!selectTab(ui, 6, session.game()) && ui.tab == Tab::Stations);
  EOS_REQUIRE(selectTab(ui, 2, session.game()) && ui.tab == Tab::Commerce);
  app::GameSession shuttle;
  UiState ui2;
  start(shuttle, ui2, 2);
  EOS_REQUIRE(selectTab(ui2, 6, shuttle.game()) && ui2.tab == Tab::Shuttles);

  Intents back;
  back.list.push_back(app::BackToTitle{});
  ui2.modal = Modal::Options;
  afterOutcomes(ui2, shuttle.apply(back), shuttle.game());
  EOS_REQUIRE(ui2.screen == Screen::Title && ui2.modal == Modal::None && !ui2.quit);
  afterOutcome(ui2, shuttle.apply(app::Intent{app::Quit{}}), shuttle.game());
  EOS_REQUIRE(ui2.quit);
}

// The next game begins clean: nothing that was chosen or typed in the last one is left.
void check_next_game_is_clean() {
  app::GameSession session;
  UiState ui;
  openNewGame(ui);
  setSlotType(ui.setup, 0, eos::game::PlayerKind::kComputer);
  setSlotType(ui.setup, 1, eos::game::PlayerKind::kHuman);
  EOS_REQUIRE(session.apply(app::Intent{setupGameOf(ui.setup)}).accepted);
  const auto play = [&] {
    ui.tab = Tab::Research;
    ui.modal = Modal::Encyclopedia;
    ui.player = 3;
    ui.station = 5;
    ui.cell = 60;
    ui.module = ui.tradeModule = ui.loadModule = 9;
    ui.tradeTechnology = 3;
    ui.partner = 3;
    ui.activity = ui.focusIndex = 7;
    ui.focus = UiState::Focus::Module;
    ui.flight = 2;
    for (auto *entry : {&ui.deposit, &ui.withdraw, &ui.pay, &ui.borrow, &ui.tradeCash})
      entry->type("12");
    ui.price[2].type("12");
  };
  const auto clean = [&] {
    bool typed = ui.price[2].edited();
    for (const auto *entry : {&ui.deposit, &ui.withdraw, &ui.pay, &ui.borrow, &ui.tradeCash})
      typed = typed || entry->edited();
    // The first human is shown.
    return !typed && ui.screen == Screen::Gameplay && ui.tab == Tab::Stations && ui.player == 1 &&
        ui.station == 0 && ui.cell == UiState::kNoCell && !ui.module && !ui.tradeModule &&
        !ui.loadModule && ui.tradeTechnology == 0 && ui.partner == 0 && ui.activity == 0 &&
        ui.focus == UiState::Focus::None && ui.flight == 0;
  };
  play();
  EOS_REQUIRE(!clean());
  afterOutcome(ui, session.load(session.save().blob), session.game());
  EOS_REQUIRE(clean() && ui.modal == Modal::None);
  play();
  afterOutcome(ui, session.apply(app::Intent{app::RestartMission{}}), session.game());
  EOS_REQUIRE(clean() && ui.modal == Modal::Briefing);

  // So does the form of a new game, and the Network screen.
  openLobbyForm(ui);
  setMission(ui, 2);
  setSlotType(ui.setup, 1, eos::game::PlayerKind::kHuman);
  ui.status = "old";
  EOS_REQUIRE(ui.lobbyForm);
  openNewGame(ui);
  EOS_REQUIRE(ui.screen == Screen::NewGameSetup && !ui.lobbyForm && ui.status.empty());
  EOS_REQUIRE(ui.setup.mission == 0 && !ui.setup.shuttles);
  EOS_REQUIRE(ui.setup.players[1].kind == eos::game::PlayerKind::kEmpty);
  ui.lobbyForm = true;
  ui.modal = Modal::Options;
  ui.status = "old";
  openNetwork(ui);
  EOS_REQUIRE(ui.screen == Screen::Network && ui.modal == Modal::None);
  EOS_REQUIRE(!ui.lobbyForm && ui.status.empty() && ui.netRequests.size() == 1);
  EOS_REQUIRE(std::get<Search>(ui.netRequests.front()).on);
}

// The questions before a game is left. Whatever the answer is, nothing of the question is left.
void check_ways_out() {
  app::GameSession session;
  UiState ui;
  start(session, ui);
  const auto idle = [&] {
    return ui.modalBeforeQuit == Modal::None && ui.leaveTo == LeaveTo::Title && !ui.leaveAfterSave;
  };
  const auto ask = [&](Modal question) {
    ui.modal = Modal::News;
    ui.quit = false;
    requestQuit(ui);
    EOS_REQUIRE(ui.modal == question && ui.modalBeforeQuit == Modal::News && !ui.quit);
  };
  ask(Modal::ConfirmQuit);
  EOS_REQUIRE(closeTopModal(ui, session.game()) && ui.modal == Modal::News && idle());
  ask(Modal::ConfirmQuit);
  leaveWithoutSaving(ui);
  EOS_REQUIRE(ui.quit && !ui.titleDue && ui.modal == Modal::None && idle());
  ask(Modal::ConfirmQuit);
  beginSaveAndLeave(ui);
  EOS_REQUIRE(ui.leaveAfterSave && ui.modal == Modal::None && ui.modalBeforeQuit == Modal::None);

  // The game's own prompt for the file: it begins with a name to save under, and without what was
  // wrong or chosen the last time. Esc cancels the quit too, and the bar at the foot says so.
  ui.filePrompt.error = "old";
  ui.filePrompt.chosen = "old.eos";
  openFilePrompt(ui, true, "/saves", {"a.eos"});
  EOS_REQUIRE(ui.modal == Modal::FilePrompt && ui.filePrompt.name == "game.eos");
  EOS_REQUIRE(ui.filePrompt.error.empty() && ui.filePrompt.focus && !ui.filePrompt.chosen);
  ui.filePrompt.chosen = "a.eos";
  EOS_REQUIRE(closeTopModal(ui, session.game()) && ui.modal == Modal::None && idle());
  EOS_REQUIRE(!ui.quit && !ui.filePrompt.chosen);
  EOS_REQUIRE(ui.status == "Leaving canceled: the game was not saved");
  ui.filePrompt = {};
  openFilePrompt(ui, false, "/saves", {"a.eos"});
  EOS_REQUIRE(!ui.filePrompt.saving && ui.filePrompt.name.empty()); // none to load under
  ui.status.clear();
  EOS_REQUIRE(closeTopModal(ui, session.game()) && ui.status.empty());

  // The way to the title screen: the question becomes the one about quitting when the window is
  // closed, and never the other way round. The screens are told to empty the session.
  ui.quit = false;
  ui.modal = Modal::News;
  requestMainMenu(ui);
  EOS_REQUIRE(ui.modal == Modal::ConfirmQuit && ui.leaveTo == LeaveTo::Title);
  requestQuit(ui);
  requestMainMenu(ui);
  EOS_REQUIRE(ui.leaveTo == LeaveTo::Program && ui.modalBeforeQuit == Modal::News);
  EOS_REQUIRE(closeTopModal(ui, session.game()) && ui.modal == Modal::News && idle());
  requestMainMenu(ui);
  leaveWithoutSaving(ui);
  EOS_REQUIRE(ui.titleDue && !ui.quit && ui.modal == Modal::None && idle());
  ui.titleDue = false;
  requestMainMenu(ui);
  beginSaveAndLeave(ui);
  requestQuit(ui); // while the file is asked for, nothing is done
  requestMainMenu(ui);
  EOS_REQUIRE(ui.modal == Modal::None && ui.leaveTo == LeaveTo::Title && !ui.quit);
  saveDialogDone(ui, SaveDialog::Failed);
  EOS_REQUIRE(!ui.titleDue && !ui.quit && idle());
  saveDialogDone(ui, SaveDialog::Saved); // an ordinary save
  EOS_REQUIRE(!ui.titleDue && !ui.quit);

  // A network game. Asked again while the question is open, it still knows what was open and that
  // the window is to close.
  ui.net.phase = NetPhase::Playing;
  ask(Modal::ConfirmLeave);
  confirmLeave(ui, LeaveTo::Title);
  EOS_REQUIRE(ui.leaveTo == LeaveTo::Program && ui.modalBeforeQuit == Modal::News);
  EOS_REQUIRE(closeTopModal(ui, session.game()) && ui.modal == Modal::News && idle());
  ask(Modal::ConfirmLeave);
  EOS_REQUIRE(ui.netRequests.empty());
  leaveNetworkGame(ui);
  EOS_REQUIRE(ui.quit && ui.modal == Modal::None && idle() && ui.netRequests.size() == 1);
  EOS_REQUIRE(std::holds_alternative<Leave>(ui.netRequests.front()));
  // Without a quit it is the way to the title screen.
  ui.quit = false;
  ui.leaveTo = LeaveTo::Program; // of a question that is long gone
  confirmLeave(ui, LeaveTo::Title);
  leaveNetworkGame(ui);
  EOS_REQUIRE(!ui.quit && ui.screen == Screen::Title && ui.modal == Modal::None && idle());

  // A new quarter leaves the host's prompt for the file open.
  ui.screen = Screen::Gameplay;
  confirmLeave(ui, LeaveTo::Title);
  beginSaveAndLeave(ui);
  openFilePrompt(ui, true, "/saves", {});
  afterTurnStart(ui, TurnStartWhy::NextQuarter, session.game(), session.game());
  EOS_REQUIRE(ui.modal == Modal::FilePrompt && ui.leaveAfterSave);
  confirmLeave(ui, LeaveTo::Program);
  EOS_REQUIRE(ui.modal == Modal::FilePrompt && ui.leaveTo == LeaveTo::Title);
  forgetLeave(ui);
  EOS_REQUIRE(!ui.leaveAfterSave);
}

} // namespace

int main() {
  check_flow();
  check_save_load();
  check_helpers();
  check_list_continues_after_refusal();
  check_tabs_and_title();
  check_next_game_is_clean();
  check_ways_out();
  return 0;
}
