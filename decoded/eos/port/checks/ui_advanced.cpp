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
  EOS_REQUIRE(f.headless.drawn("New Class"));
  const auto before = q::classInfo(f.game(), 0);
  EOS_REQUIRE(before && before->classChoices.size() == 18);

  // The New Class combo lists classChoices.
  EOS_REQUIRE(f.click("New Class"));
  for (const auto &choice : before->classChoices)
    EOS_REQUIRE(f.headless.drawn(choice.name + "##class" + std::to_string(choice.code)));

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

  // The Cargoliner part is drawn only for a Cargoliner; this station has none.
  EOS_REQUIRE(!delivered->cargoliner && !f.headless.drawn("Launch"));
  std::cout << "ui_advanced passed\n";
  return 0;
}
