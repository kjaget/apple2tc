// Station panel for advanced stations and Cargoliners, headless (P11 T24).
#include <cstddef>
#include <iostream>
#include <string>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/StationBuilder.hpp"
#include "../frontend/screens/TopBar.hpp"
#include "../game/queries/Advanced.hpp"
#include "../game/queries/Modules.hpp"
#include "Require.hpp"

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;

struct Fixture {
  eos::app::GameSession session;
  fe::UiState ui;
  eos::imgui::Headless headless;

  Fixture() {
    fe::openNewGame(ui);
    ui.setup.seed = 0;
    fe::setMission(ui, 0);
    fe::setSlotType(ui.setup, 1, eos::game::PlayerKind::kComputer);
    fe::Intents start;
    start.list.push_back(fe::setupGameOf(ui.setup));
    apply(start);
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
    EOS_REQUIRE(fe::closeTopModal(ui, game()));
    eos::state::GameState state;
    EOS_REQUIRE(static_cast<bool>(eos::state::load(state, session.save().blob)));
    state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(100000);
    state.players[0].loans = eos::model::Megacredits::from_ticks_unchecked(0);
    for (auto &tech : state.technologies)
      tech.level_letter[0] = 'Z'; // Deliver needs the module's technology
    const auto saved = eos::state::save(state);
    EOS_REQUIRE(static_cast<bool>(saved));
    EOS_REQUIRE(session.load(saved.blob).accepted);
    frames(2);
  }

  const eos::game::Game &game() const {
    return session.game();
  }

  void apply(const fe::Intents &intents) {
    fe::afterOutcomes(ui, session.apply(intents), session.game());
  }

  void frame() {
    fe::Intents out;
    headless.frame([&] {
      fe::drawTopBar(game(), ui, out);
      if (ui.tab == fe::Tab::Stations)
        fe::drawStationBuilder(game(), ui, out);
    });
    if (!out.list.empty())
      apply(out);
  }

  void frames(int count) {
    for (int i = 0; i < count; ++i)
      frame();
  }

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
  EOS_REQUIRE(f.headless.drawn("Change Type"));
  const auto before = q::classInfo(f.game(), 0);
  EOS_REQUIRE(before && before->classChoices.size() == 18);

  // Change Type lists Free Form and the ten advanced types, not what modules decide.
  EOS_REQUIRE(f.click("Change Type"));
  std::size_t listed = 0;
  for (const auto &choice : before->classChoices) {
    const bool offered = choice.code != 7 && choice.code < 0x20;
    EOS_REQUIRE(
        f.headless.drawn(choice.name + "##class" + std::to_string(choice.code)) == offered);
    listed += offered ? 1 : 0;
  }
  EOS_REQUIRE(listed == 11);

  // Space Hospital (code 8) if offered.
  const q::ClassChoice *hospital = nullptr;
  for (const auto &choice : before->classChoices) {
    if (choice.code == 8 && choice.allowed)
      hospital = &choice;
  }
  EOS_REQUIRE(hospital != nullptr);
  const std::string oldName = before->className;
  EOS_REQUIRE(f.click(hospital->name + "##class8"));
  EOS_REQUIRE(f.ui.status.empty());
  const auto after = q::classInfo(f.game(), 0);
  EOS_REQUIRE(after && after->className != oldName && after->className == hospital->name);
  EOS_REQUIRE(after->classCode == 8);

  // Select the Space Hospital module (27) and deliver one.
  EOS_REQUIRE(!after->deliverable.empty() && after->deliverable[0].module == 27);
  f.ui.deliverModule = 27;
  f.frames(2);
  EOS_REQUIRE(f.headless.drawn("Deliver"));
  EOS_REQUIRE(f.click("Deliver"));
  EOS_REQUIRE(f.ui.status.empty());
  const auto delivered = q::classInfo(f.game(), 0);
  EOS_REQUIRE(delivered && delivered->cargo[0].delivered == 1 && delivered->cargo[0].needed == 12);
  bool progress = false;
  for (const auto &entry : q::catalogue(f.game(), 0)) {
    if (entry.id == 27)
      progress = f.headless.drawn("Delivered: " + entry.name + " 1 of 12");
  }
  EOS_REQUIRE(progress);

  // The first delivery fixes the type.
  EOS_REQUIRE(!f.headless.drawn("Change Type"));

  // No grid and no Shift for it, but how far it is; and the inspector offers no placing.
  EOS_REQUIRE(f.headless.drawn("Space Hospital 1 of 12"));
  EOS_REQUIRE(!f.headless.drawn("Shift Up") && !f.headless.drawn("cell:0"));
  f.ui.module = 0;
  f.frames(2);
  EOS_REQUIRE(
      f.headless.drawn("This station takes only delivered cargo; no module is placed on it"));

  // The Cargoliner part is drawn only for a Cargoliner; this station has none.
  EOS_REQUIRE(!delivered->cargoliner && !f.headless.drawn("Launch"));

  // A Space Hospital module placed on another station: the inspector delivers it here.
  {
    eos::state::GameState state;
    EOS_REQUIRE(static_cast<bool>(eos::state::load(state, f.session.save().blob)));
    state.stations.push_back(eos::game::makeStationRecord(0, 1, 2, 0, 0));
    const auto saved = eos::state::save(state);
    EOS_REQUIRE(static_cast<bool>(saved) && f.session.load(saved.blob).accepted);
  }
  const std::size_t source = f.game().state().stations.size() - 1;
  fe::Intents place;
  place.list.push_back(
      fe::place(0, source, 5, 5, 27, eos::game::construction::Rotation::kZero, false));
  f.apply(place);
  EOS_REQUIRE(f.game().state().stations[source].module_cells[65] == 27);
  // A modular station has no type to choose, only the Cargoliner, greyed without its needs.
  f.ui.station = source;
  f.frames(2);
  EOS_REQUIRE(f.headless.drawn("Make it a Cargoliner") && !f.headless.drawn("Change Type"));
  EOS_REQUIRE(!f.headless.click("Make it a Cargoliner"));
  f.ui.station = source;
  f.ui.cell = 65;
  f.ui.module = 27;
  f.frames(2);
  EOS_REQUIRE(f.headless.drawn("This module##deliverPlaced"));
  EOS_REQUIRE(f.click("All 1##deliverPlacedAll"));
  EOS_REQUIRE(f.ui.status == "Delivered 1 of 1");
  EOS_REQUIRE(q::classInfo(f.game(), 0)->cargo[0].delivered == 2);
  EOS_REQUIRE(!f.headless.drawn("This module##deliverPlaced"));
  EOS_REQUIRE(f.headless.drawn("Shift Up"));
  // Complete.
  {
    eos::state::GameState state;
    EOS_REQUIRE(static_cast<bool>(eos::state::load(state, f.session.save().blob)));
    state.stations[0].delivery_counters[0] = 12;
    state.stations[0].complete = true;
    const auto saved = eos::state::save(state);
    EOS_REQUIRE(static_cast<bool>(saved) && f.session.load(saved.blob).accepted);
  }
  f.ui.station = 0;
  f.frames(2);
  EOS_REQUIRE(f.headless.drawn("Space Hospital 12 of 12, complete"));
  std::cout << "ui_advanced passed\n";
  return 0;
}
