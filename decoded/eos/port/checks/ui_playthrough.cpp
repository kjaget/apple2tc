// A whole session through the front end, headless and without SDL (P11 T16): Title,
// setup, Briefing, every tab, an ad, a module, a shift, a new station, a deposit, a
// probe, save and load in memory, Next Quarter to MissionEnd, Restart and Title. Every
// frame is drawn by the same dispatcher the native app uses; an ImGui assert throws.
#include <cstddef>
#include <string>
#include <variant>
#include <vector>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/host/Frame.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../game/queries/Advertising.hpp"
#include "../game/queries/Finance.hpp"
#include "../game/queries/NewStation.hpp"
#include "../game/queries/News.hpp"
#include "../game/queries/Probes.hpp"
#include "../game/queries/Shuttles.hpp"
#include "../game/queries/Stations.hpp"
#include "Require.hpp"

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;
namespace game = eos::game;

struct Rig {
  eos::app::GameSession session;
  fe::UiState ui;
  eos::imgui::Headless gui{1280, 720};
  eos::state::Blob saved; // what the host would have written to a file
  std::size_t frames{0};

  // One drawn frame; its intents are applied and the transitions run. Save and load
  // requests are answered in memory, as the host does with a file.
  void frame() {
    fe::Intents out;
    gui.frame([&] { fe::host::drawFrame(session.game(), ui, out); });
    ++frames;
    apply(out);
  }

  void frames_(int count) {
    for (int i = 0; i < count; ++i)
      frame();
  }

  void apply(const fe::Intents &intents) {
    if (intents.list.empty())
      return;
    const auto outcomes = session.apply(intents);
    for (const auto &intent : intents.list) {
      if (std::holds_alternative<fe::SaveRequested>(intent)) {
        const auto result = session.save();
        EOS_REQUIRE(static_cast<bool>(result));
        saved = result.blob;
      } else if (std::holds_alternative<fe::LoadRequested>(intent)) {
        EOS_REQUIRE(!saved.empty());
        fe::afterOutcome(ui, session.load(saved), session.game());
      }
    }
    fe::afterOutcomes(ui, outcomes, session.game());
  }

  // A command the game must accept.
  void accept(const fe::Intent &intent) {
    fe::Intents one;
    one.list.push_back(intent);
    const auto outcomes = session.apply(one);
    EOS_REQUIRE(outcomes.size() == 1);
    EOS_REQUIRE(outcomes.front().accepted);
    fe::afterOutcomes(ui, outcomes, session.game());
    frames_(2);
  }

  bool click(const std::string &label) {
    frame();
    if (!gui.click(label))
      return false;
    frames_(4);
    return true;
  }

  void addCash(std::int64_t ticks) {
    eos::state::GameState state;
    EOS_REQUIRE(static_cast<bool>(eos::state::load(state, session.save().blob)));
    state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(
        static_cast<std::uint32_t>(state.players[0].cash.ticks() + ticks));
    const auto blob = eos::state::save(state);
    EOS_REQUIRE(static_cast<bool>(blob));
    EOS_REQUIRE(session.load(blob.blob).accepted);
    frames_(2);
  }
};

} // namespace

int main() {
  Rig r;

  // Title.
  r.frames_(2);
  EOS_REQUIRE(r.ui.screen == fe::Screen::Title);
  EOS_REQUIRE(r.gui.drawn("New Game") && r.gui.drawn("Load Game"));

  // Setup: Human, Computer, Off, Off on Research with the Shuttles box ticked.
  EOS_REQUIRE(r.click("New Game"));
  EOS_REQUIRE(r.ui.screen == fe::Screen::NewGameSetup);
  r.ui.setup.seed = 0;
  r.frames_(2);
  EOS_REQUIRE(r.click("Research"));
  fe::setSlotType(r.ui.setup, 1, eos::game::PlayerKind::kComputer);
  r.frames_(2);
  EOS_REQUIRE(r.click("Shuttles"));
  EOS_REQUIRE(r.click("Ads"));
  EOS_REQUIRE(r.ui.setup.shuttles && r.ui.setup.ads && r.ui.setup.mission == 0);
  EOS_REQUIRE(r.click("Start"));
  EOS_REQUIRE(r.ui.screen == fe::Screen::Gameplay && r.ui.modal == fe::Modal::Briefing);
  EOS_REQUIRE(r.session.game().ruleFlags().shuttles && r.session.game().ruleFlags().ads);
  r.frames_(2);
  EOS_REQUIRE(r.gui.drawn("Begin"));
  EOS_REQUIRE(r.click("Begin"));
  EOS_REQUIRE(r.ui.modal == fe::Modal::News);
  EOS_REQUIRE(fe::closeTopModal(r.ui, r.session.game()));
  r.frames_(2);

  // F1-F7: every tab, drawn.
  for (std::size_t function = 0; function < 7; ++function) {
    EOS_REQUIRE(fe::selectTab(r.ui, function, r.session.game()));
    EOS_REQUIRE(r.ui.tab == static_cast<fe::Tab>(function));
    r.frames_(3);
  }
  r.ui.tab = fe::Tab::Stations;
  r.frames_(2);

  // Commands, with enough cash for all of them.
  r.addCash(300000);
  const std::size_t player = r.ui.player;
  const auto adOffers = q::adOffers(r.session.game(), player);
  EOS_REQUIRE(adOffers.enabled && adOffers.offers[0].affordable);
  r.accept(fe::advertise(player, 0, 0));

  // Shuttles is on: nothing to place in quarter 1. Load a Command module (the F7 tab made
  // the flights), end the quarter, and place what arrived.
  EOS_REQUIRE(!r.session.game()
                   .checkPlaceModule(
                       {player, 0, 4, 4, 0, eos::game::construction::Rotation::kZero, {}, true})
                   .allowed);
  const auto flights = q::flights(r.session.game(), player);
  EOS_REQUIRE(!flights.empty() && flights.front().loadable);
  r.accept(fe::loadShuttle(player, flights.front().index, 0));
  EOS_REQUIRE(r.click("Next Quarter"));
  EOS_REQUIRE(r.click("Yes"));
  EOS_REQUIRE(r.ui.modal == fe::Modal::News);
  EOS_REQUIRE(fe::closeTopModal(r.ui, r.session.game()));
  r.frames_(2);
  r.accept(fe::place(player, 0, 4, 4, 0, eos::game::construction::Rotation::kZero, true));
  const auto grid = q::grid(r.session.game(), 0);
  EOS_REQUIRE(grid[52].module && *grid[52].module == 0);

  bool shifted = false;
  for (const auto direction :
       {game::ShiftStation::Direction::kUp,
        game::ShiftStation::Direction::kDown,
        game::ShiftStation::Direction::kLeft,
        game::ShiftStation::Direction::kRight}) {
    if (!shifted && r.session.game().checkShiftStation({player, 0, direction}).allowed) {
      r.accept(fe::shiftStation(player, 0, direction));
      shifted = true;
    }
  }
  EOS_REQUIRE(shifted);

  const auto stationsBefore = r.session.game().state().stations.size();
  const auto offer = q::newStationOffer(r.session.game(), player);
  EOS_REQUIRE(offer.canOpen);
  const q::StationLocation *place = nullptr;
  for (const auto &location : offer.locations) {
    if (location.allowed && place == nullptr)
      place = &location;
  }
  EOS_REQUIRE(place != nullptr);
  r.accept(fe::newStation(player, place->planet, place->body));
  EOS_REQUIRE(r.session.game().state().stations.size() == stationsBefore + 1);

  const auto bank = q::bank(r.session.game(), player);
  const auto deposit = fe::bankPreset(game::finance::BankOperation::kDeposit, 25, bank).ticks();
  EOS_REQUIRE(deposit > 0);
  r.accept(fe::bankCommand(player, game::finance::BankOperation::kDeposit, deposit));

  const auto targets = q::launchTargets(r.session.game());
  EOS_REQUIRE(!targets.empty());
  const auto probesBefore = q::probes(r.session.game()).size();
  r.accept(fe::launchProbe(player, targets.front().planet, targets.front().body));
  EOS_REQUIRE(q::probes(r.session.game()).size() == probesBefore + 1);
  for (std::size_t function = 0; function < 7; ++function) {
    fe::selectTab(r.ui, function, r.session.game());
    r.frames_(2);
  }

  // Save through the top bar button, change the game, load the bytes back.
  r.ui.tab = fe::Tab::Stations;
  r.frames_(2);
  EOS_REQUIRE(r.click("Save Game"));
  EOS_REQUIRE(!r.saved.empty());
  const auto blob = r.saved;
  r.accept(fe::bankCommand(player, game::finance::BankOperation::kDeposit, 10));
  EOS_REQUIRE(r.session.save().blob != blob);
  fe::Intents load;
  load.list.push_back(fe::LoadRequested{});
  r.apply(load);
  r.frames_(2);
  EOS_REQUIRE(r.session.save().blob == blob);
  EOS_REQUIRE(r.ui.screen == fe::Screen::Gameplay && r.ui.modal == fe::Modal::None);

  // Next Quarter until the mission ends. Each press asks first; Yes ends the quarter. The
  // News modal is closed with Exit News the first time and with Esc's action after.
  int quarters = 0;
  while (r.session.game().phase() != game::Phase::kMissionEnd && quarters < 40) {
    EOS_REQUIRE(r.click("Next Quarter"));
    EOS_REQUIRE(r.ui.modal == fe::Modal::ConfirmQuarter);
    EOS_REQUIRE(r.click("Yes"));
    ++quarters;
    if (r.session.game().phase() != game::Phase::kMissionEnd) {
      // EOS News opens at item 1 over the tab, drawn by the same dispatcher as the app.
      EOS_REQUIRE(r.ui.modal == fe::Modal::News);
      const auto pages = q::newsPages(r.session.game());
      EOS_REQUIRE(!pages.empty());
      r.frames_(1);
      EOS_REQUIRE(r.gui.drawn(pages[0].quarter) && r.gui.drawn(pages[0].topic));
      for (const auto &line : pages[0].lines)
        EOS_REQUIRE(r.gui.drawn(line));
      if (quarters == 1) {
        EOS_REQUIRE(r.click("Next"));
        EOS_REQUIRE(r.ui.newsItem == (pages.size() > 1 ? 1U : 0U));
        EOS_REQUIRE(r.click("Exit News"));
        EOS_REQUIRE(r.ui.modal == fe::Modal::None);
      } else {
        EOS_REQUIRE(fe::closeTopModal(r.ui, r.session.game()));
      }
    }
    r.frames_(2);
  }
  EOS_REQUIRE(r.session.game().phase() == game::Phase::kMissionEnd);
  EOS_REQUIRE(r.ui.modal == fe::Modal::None && r.ui.tab == fe::Tab::Standings);
  r.frames_(2);
  EOS_REQUIRE(r.gui.drawn("Restart mission") && r.gui.drawn("Title"));

  // Restart, then back to the Title.
  EOS_REQUIRE(r.click("Restart mission"));
  EOS_REQUIRE(r.session.game().phase() != game::Phase::kMissionEnd);
  EOS_REQUIRE(r.ui.screen == fe::Screen::Gameplay && r.ui.modal == fe::Modal::Briefing);
  r.frames_(2);
  fe::Intents title;
  title.list.push_back(fe::BackToTitle{});
  r.apply(title);
  r.frames_(3);
  EOS_REQUIRE(r.ui.screen == fe::Screen::Title);
  EOS_REQUIRE(r.gui.drawn("New Game"));
  EOS_REQUIRE(r.frames > 100);
  return 0;
}
