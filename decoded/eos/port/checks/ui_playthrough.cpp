// A whole session through the front end, without a window (P11 T16): title, New Game, briefing,
// every page, an ad, a module, a shift, a new station, a deposit, a probe, save and load in memory,
// Next Quarter to the end of the mission, Restart and back to the title. Every frame is drawn as
// the program draws it, and an assert of Dear ImGui throws.
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <variant>

#include "../game/queries/Advertising.hpp"
#include "../game/queries/Finance.hpp"
#include "../game/queries/NewStation.hpp"
#include "../game/queries/Probes.hpp"
#include "../game/queries/Shuttles.hpp"
#include "../game/queries/Stations.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;
namespace game = eos::game;

void pressEveryPage(UiFixture &f) {
  for (int function = 0; function < 7; ++function) {
    f.key(static_cast<ImGuiKey>(ImGuiKey_F1 + function));
    EOS_REQUIRE(f.ui.tab == static_cast<fe::Tab>(function));
    f.frames(3);
  }
  f.key(ImGuiKey_F1);
}

void checkSession(const Setting &setting) {
  UiFixture f(setting);
  EOS_REQUIRE(f.ui.screen == fe::Screen::Title && f.drawn("New Game") && f.drawn("Load Game"));

  // Human, Computer, Off, Off on Research with the shuttles.
  EOS_REQUIRE(f.click("New Game") && f.ui.screen == fe::Screen::NewGameSetup);
  f.ui.setup.seed = 0;
  EOS_REQUIRE(
      f.click("Research") && f.click("Computer##type2") && f.click("Shuttles") && f.click("Ads"));
  EOS_REQUIRE(f.ui.setup.shuttles && f.ui.setup.ads && f.ui.setup.mission == 0);
  EOS_REQUIRE(
      f.click("Start") && f.ui.screen == fe::Screen::Gameplay && f.ui.modal == fe::Modal::Briefing);
  EOS_REQUIRE(f.game().ruleFlags().shuttles && f.game().ruleFlags().ads);
  EOS_REQUIRE(
      f.click("Begin") && f.ui.modal == fe::Modal::News && f.click("Exit News") &&
      f.ui.modal == fe::Modal::None);
  pressEveryPage(f);

  // Commands, with enough cash for all of them.
  f.edit([](eos::state::GameState &state) {
    state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(
        static_cast<std::uint32_t>(state.players[0].cash.ticks() + 300000));
  });
  const std::size_t player = f.ui.player;
  const auto ads = q::adOffers(f.game(), player);
  EOS_REQUIRE(ads.enabled && ads.offers[0].affordable);
  f.send(fe::advertise(player, 0, 0));

  // With the shuttles there is nothing to place in quarter 1. A Command module is loaded, the
  // quarter ends, and what arrived is placed.
  const auto kUpright = game::construction::Rotation::kZero;
  EOS_REQUIRE(!f.game().checkPlaceModule({player, 0, 4, 4, 0, kUpright, {}, true}).allowed);
  const auto flights = q::flights(f.game(), player);
  EOS_REQUIRE(!flights.empty() && flights.front().loadable);
  f.send(fe::loadShuttle(player, flights.front().index, 0));
  EOS_REQUIRE(f.click("Next Quarter") && f.click("Yes") && f.ui.modal == fe::Modal::News);
  f.closeDialogs();
  EOS_REQUIRE(f.click("Command") && f.click("cell:52"));
  const auto grid = q::grid(f.game(), 0);
  EOS_REQUIRE(grid[52].module && *grid[52].module == 0);
  EOS_REQUIRE(f.click("##Shift Right"));
  const auto shifted = q::grid(f.game(), 0);
  EOS_REQUIRE(!shifted[52].module && shifted[53].module == 0U && shifted[54].module == 0U);

  const auto stations = f.game().state().stations.size();
  EOS_REQUIRE(q::newStationOffer(f.game(), player).canOpen);
  EOS_REQUIRE(f.click("New Station") && f.click("Launch##newStation"));
  EOS_REQUIRE(f.game().state().stations.size() == stations + 1 && f.ui.station == stations);

  const auto bank = q::bank(f.game(), player);
  const auto deposit = fe::bankPreset(game::finance::BankOperation::kDeposit, 25, bank).ticks();
  EOS_REQUIRE(deposit > 0);
  f.send(fe::bankCommand(player, game::finance::BankOperation::kDeposit, deposit));

  const auto targets = q::launchTargets(f.game());
  const auto probes = q::probes(f.game()).size();
  EOS_REQUIRE(!targets.empty());
  f.send(fe::launchProbe(player, targets.front().planet, targets.front().body));
  EOS_REQUIRE(q::probes(f.game()).size() == probes + 1);
  pressEveryPage(f);

  // Save, change the game, and load what was saved. The program asks for a file in between.
  f.sent.clear();
  EOS_REQUIRE(
      f.click("Save Game") && f.sent.size() == 1 &&
      std::holds_alternative<fe::SaveRequested>(f.sent.front().intent));
  const auto saved = f.session.save();
  EOS_REQUIRE(static_cast<bool>(saved));
  f.send(fe::bankCommand(player, game::finance::BankOperation::kDeposit, 10));
  EOS_REQUIRE(f.session.save().blob != saved.blob);
  fe::afterOutcome(f.ui, f.session.load(saved.blob), f.game());
  f.frames(2);
  EOS_REQUIRE(f.session.save().blob == saved.blob);
  EOS_REQUIRE(f.ui.screen == fe::Screen::Gameplay && f.ui.modal == fe::Modal::None);

  // Next Quarter until the mission ends. It asks first; the News after it is closed with its key
  // the first time and with Esc after that.
  int quarters = 0;
  while (f.game().phase() != game::Phase::kMissionEnd && quarters < 40) {
    EOS_REQUIRE(
        f.click("Next Quarter") && f.ui.modal == fe::Modal::ConfirmQuarter && f.click("Yes"));
    ++quarters;
    if (f.game().phase() == game::Phase::kMissionEnd)
      break;
    EOS_REQUIRE(f.newsShown(0));
    if (quarters == 1) {
      EOS_REQUIRE(f.click("Next") && f.newsShown(1));
      EOS_REQUIRE(f.click("Exit News") && f.ui.modal == fe::Modal::None);
    } else {
      f.key(ImGuiKey_Escape);
    }
    f.frames(2);
  }
  EOS_REQUIRE(f.game().phase() == game::Phase::kMissionEnd && quarters > 4);
  EOS_REQUIRE(f.ui.modal == fe::Modal::None && f.ui.tab == fe::Tab::Standings);
  EOS_REQUIRE(
      f.enabled("Restart mission") && f.enabled("Main Menu##result") && !f.enabled("Next Quarter"));

  // Again from the beginning, and back to the title.
  EOS_REQUIRE(f.click("Restart mission") && f.game().phase() != game::Phase::kMissionEnd);
  EOS_REQUIRE(f.ui.screen == fe::Screen::Gameplay && f.ui.modal == fe::Modal::Briefing);
  f.send(fe::BackToTitle{});
  f.frames(3);
  EOS_REQUIRE(f.ui.screen == fe::Screen::Title && f.drawn("New Game"));
}

} // namespace

int main() {
  inEverySetting(checkSession);
  std::cout << "ui_playthrough passed\n";
  return 0;
}
