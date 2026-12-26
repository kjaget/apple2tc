// The Shuttles page: it sends OpenShuttles once per player and quarter, however it comes up (P12
// T23; activities.md R7); loading a module on a flight (P11 T13), and what waits to be placed.
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <optional>
#include <string>
#include <variant>

#include "../game/queries/Finance.hpp"
#include "../game/queries/Shuttles.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;

// Mission 0 with the Shuttles rule on, slots 1 and 3 Human, slot 2 Computer. In the original's
// rules the first look makes the flights.
void startWithShuttles(UiFixture &f, bool rebalanced) {
  f.start([&](fe::UiState &ui) {
    ui.setup.rebalanced = rebalanced;
    ui.setup.shuttles = true;
    fe::setSlotType(ui.setup, 2, eos::game::PlayerKind::kHuman);
  });
  EOS_REQUIRE(f.game().ruleFlags().shuttles);
}

std::size_t flightCount(const UiFixture &f) {
  return f.game().state().vehicles.size();
}

// `sends` OpenShuttles commands up to now, all accepted.
bool opened(const UiFixture &f, std::size_t sends) {
  std::size_t sent = 0, accepted = 0;
  for (const auto &one : f.sent) {
    const auto *command = std::get_if<eos::game::Command>(&one.intent);
    if (command == nullptr || !std::holds_alternative<eos::game::OpenShuttles>(*command))
      continue;
    ++sent;
    accepted += one.accepted ? 1 : 0;
  }
  return sent == sends && accepted == sends;
}

// The tab by click: once; redrawing, leaving and reopening send nothing more.
void checkOpenedOnce(const Setting &setting) {
  UiFixture f(setting);
  startWithShuttles(f, false);
  EOS_REQUIRE(flightCount(f) == 0 && opened(f, 0));
  EOS_REQUIRE(f.click("Shuttles") && f.ui.tab == fe::Tab::Shuttles);
  f.frames(20);
  EOS_REQUIRE(opened(f, 1) && flightCount(f) == 8);
  EOS_REQUIRE(f.click("Probes") && f.click("Shuttles"));
  f.frames(20);
  EOS_REQUIRE(opened(f, 1) && flightCount(f) == 8);

  // Another human player with the tab left open.
  f.ui.player = 2;
  f.frames(20);
  EOS_REQUIRE(opened(f, 2) && flightCount(f) > 8);
  std::size_t count = flightCount(f);
  f.ui.player = 0;
  f.frames(20);
  EOS_REQUIRE(opened(f, 2) && flightCount(f) == count);

  // Left open over Next Quarter: nothing under the news, once after they are closed.
  EOS_REQUIRE(f.click("Next Quarter") && f.click("Yes"));
  EOS_REQUIRE(f.ui.modal == fe::Modal::News && f.ui.tab == fe::Tab::Shuttles);
  count = flightCount(f); // the quarter end removes the flights that left
  f.frames(20);
  EOS_REQUIRE(opened(f, 2) && flightCount(f) == count);
  EOS_REQUIRE(fe::closeTopModal(f.ui, f.game()));
  f.frames(20);
  EOS_REQUIRE(opened(f, 3) && flightCount(f) > count);
}

// Rebalanced: the flights are there since the quarter began, and a look only marks itself.
void checkRebalanced(const Setting &setting) {
  UiFixture f(setting);
  startWithShuttles(f, true);
  EOS_REQUIRE(flightCount(f) == 8 && opened(f, 0));
  auto before = f.game().state();
  EOS_REQUIRE(f.click("Shuttles"));
  f.frames(20);
  EOS_REQUIRE(opened(f, 1) && flightCount(f) == 8);
  before.players[0].type = eos::model::PlayerType::kHumanOpenedShuttles;
  const auto expected = eos::state::save(before);
  const auto saved = f.session.save();
  EOS_REQUIRE(static_cast<bool>(expected) && static_cast<bool>(saved));
  EOS_REQUIRE(saved.blob == expected.blob);
}

// The module chosen on the Stations page stays chosen while Balance and Shuttles are drawn.
void checkModuleStays(const Setting &setting) {
  UiFixture f(setting);
  startWithShuttles(f, false);
  f.ui.module = 0;
  EOS_REQUIRE(f.click("Balance") && f.ui.tab == fe::Tab::Balance && f.ui.module == 0);
  EOS_REQUIRE(f.click("Shuttles") && f.ui.tab == fe::Tab::Shuttles && f.ui.module == 0);
}

// The tab by F7, and after loading a save.
void checkKeyAndLoad(const Setting &setting) {
  UiFixture f(setting);
  startWithShuttles(f, false);
  const auto toShuttles = [&] {
    f.key(ImGuiKey_F7);
    f.frames(20);
    return f.ui.tab == fe::Tab::Shuttles;
  };
  std::size_t count = flightCount(f);
  const auto unopened = f.session.save();
  EOS_REQUIRE(static_cast<bool>(unopened));
  EOS_REQUIRE(toShuttles() && opened(f, 1) && flightCount(f) > count);
  count = flightCount(f);
  f.key(ImGuiKey_F5);
  EOS_REQUIRE(
      f.ui.tab == fe::Tab::Probes && toShuttles() && opened(f, 1) && flightCount(f) == count);

  const auto now = f.session.save();
  EOS_REQUIRE(static_cast<bool>(now));
  f.load(now.blob);
  EOS_REQUIRE(toShuttles() && opened(f, 1) && flightCount(f) == count);
  f.load(unopened.blob);
  count = flightCount(f);
  EOS_REQUIRE(toShuttles() && opened(f, 2) && flightCount(f) > count);
}

// A module goes on a flight, by the key or by a press on the free place, for its price.
void checkLoad(const Setting &setting) {
  UiFixture f(setting);
  startWithShuttles(f, true);
  EOS_REQUIRE(f.click("Shuttles"));
  const auto flights = q::flights(f.game(), 0);
  EOS_REQUIRE(!flights.empty() && f.drawn("FLIGHTS (" + std::to_string(flights.size()) + ")"));
  const auto free = std::find_if(flights.begin(), flights.end(), [](const auto &flight) {
    return flight.index != 0 && flight.loadable && flight.freeTons >= 2;
  });
  EOS_REQUIRE(free != flights.end());
  const auto at = static_cast<std::size_t>(free - flights.begin());
  EOS_REQUIRE(f.click(
      free->vehicleName + " " + std::to_string(free->flight) + "##flight" + std::to_string(at)));
  EOS_REQUIRE(
      f.ui.flight == at && f.drawn("Load Module") &&
      !f.enabled("Load Module")); // no module is chosen
  const auto own = [&] { return q::flights(f.game(), 0)[at].ownCargo; };
  const auto cash = q::bank(f.game(), 0).cash.ticks();
  EOS_REQUIRE(
      own() == 0 && f.click("Station Power##send") &&
      f.ui.loadModule == std::optional<std::size_t>(2));
  EOS_REQUIRE(f.click("Load Module") && own() == 1);
  const auto price = cash - q::bank(f.game(), 0).cash.ticks();
  EOS_REQUIRE(price != 0);
  EOS_REQUIRE(
      f.click("Load here##bay") && own() == 2 &&
      q::bank(f.game(), 0).cash.ticks() + 2 * price == cash);
  // Until it is full.
  while (q::flights(f.game(), 0)[at].freeTons != 0)
    EOS_REQUIRE(f.click("Load Module"));
  EOS_REQUIRE(
      !f.enabled("Load Module") && !f.enabled("Load here##bay") && f.drawn("This flight is full."));

  // What has arrived waits to be placed on the Stations page.
  EOS_REQUIRE(!f.drawn("Solar Collector##ready"));
  f.edit([](auto &state) { state.players[0].ready_stock[9] = 2; });
  EOS_REQUIRE(f.drawn("Place these this quarter, or they are lost."));
  EOS_REQUIRE(f.click("Solar Collector##ready"));
  EOS_REQUIRE(f.ui.tab == fe::Tab::Stations && f.ui.module == std::optional<std::size_t>(9));
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkOpenedOnce(setting);
    checkRebalanced(setting);
    checkModuleStays(setting);
    checkKeyAndLoad(setting);
    checkLoad(setting);
  });
  std::cout << "ui_shuttles passed\n";
  return 0;
}
