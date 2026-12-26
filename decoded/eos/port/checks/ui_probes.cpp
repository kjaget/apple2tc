// The Probes page (P11 T13): the worlds on the map, the places of a world, the launch, the own
// probes and those of the others.
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>
#include <utility>

#include "../game/queries/Finance.hpp"
#include "../game/queries/Probes.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;

std::string heading(std::size_t count) {
  return "PROBES (" + std::to_string(count) + ")";
}

void checkLaunch(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  EOS_REQUIRE(f.click("Probes") && f.ui.tab == fe::Tab::Probes && f.drawn(heading(0)));
  EOS_REQUIRE(f.drawn("YOUR PROBES (0)"));
  EOS_REQUIRE(f.drawn("To launch a probe you need 40.0 Cash On Hand"));
  for (const auto &[world, planet] :
       {std::pair("Jupiter", 4),
        std::pair("Pluto", 8),
        std::pair("Mercury", 0),
        std::pair("Earth", 2)})
    EOS_REQUIRE(
        f.click(std::string(world) + "##world") &&
        f.ui.probePlanet == static_cast<std::size_t>(planet));
  // Another world begins with its first place.
  const auto targets = q::launchTargets(f.game());
  const auto jupiter = std::find_if(
      targets.begin(), targets.end(), [](const auto &target) { return target.planet == 4; });
  EOS_REQUIRE(
      jupiter != targets.end() && f.click("Earth / The Moon") && f.ui.probeBody != jupiter->body);
  EOS_REQUIRE(f.click("Jupiter##world") && f.ui.probeBody == jupiter->body);
  EOS_REQUIRE(f.click("Earth##world") && f.click("Earth / The Moon"));
  const auto body = f.ui.probeBody;
  const std::string again = "You have a probe for The Moon. A second one finds nothing new there.";
  EOS_REQUIRE(!f.drawn(again));

  auto cash = q::bank(f.game(), 0).cash.ticks();
  const auto price = q::probePrice().ticks();
  EOS_REQUIRE(
      price == 400 && f.click("Launch Probe") && f.ui.modal == fe::Modal::None &&
      f.ui.status.empty());
  const auto probes = q::probes(f.game());
  EOS_REQUIRE(
      probes.size() == 1 && probes[0].planet == 2 && probes[0].body == body &&
      probes[0].owner == 0);
  EOS_REQUIRE(q::bank(f.game(), 0).cash.ticks() + price == cash);
  EOS_REQUIRE(f.drawn(heading(1)) && f.drawn("YOUR PROBES (1)") && f.drawn(again));
  EOS_REQUIRE(f.drawn("Earth / The Moon##site"));

  // As long as there is money for one.
  EOS_REQUIRE(f.click("Mars##world") && !f.drawn(again));
  for (cash -= price; cash >= price; cash -= price)
    EOS_REQUIRE(f.click("Launch Probe"));
  EOS_REQUIRE(f.drawn("Launch Probe") && !f.enabled("Launch Probe"));
  EOS_REQUIRE(q::bank(f.game(), 0).cash.ticks() == cash);

  // A press on one's own probe goes to where it flies.
  EOS_REQUIRE(f.click("Earth / The Moon##site") && f.ui.probePlanet == 2 && f.ui.probeBody == body);
}

// A game after a year: probes of all, some of them there.
void checkYear(const Setting &setting) {
  UiFixture f(setting);
  f.start(Demo::kYear);
  f.ui.tab = fe::Tab::Probes;
  f.frames(3);
  const auto probes = q::probes(f.game());
  const auto own = static_cast<std::size_t>(std::count_if(
      probes.begin(), probes.end(), [](const auto &probe) { return probe.owner == 0; }));
  EOS_REQUIRE(own != 0 && own < probes.size());
  EOS_REQUIRE(
      f.drawn(heading(probes.size())) && f.drawn("YOUR PROBES (" + std::to_string(own) + ")"));
  for (const auto &probe : probes) {
    if (probe.owner == 0)
      EOS_REQUIRE(f.drawn(probe.planetName + " / " + probe.bodyName + "##site"));
  }
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkLaunch(setting);
    checkYear(setting);
  });
  std::cout << "ui_probes passed\n";
  return 0;
}
