// A launched probe takes as long as the launch list says, for every target of
// missions 0-6.
#include <cstddef>
#include <iostream>

#include "../game/Controller.hpp"
#include "../game/queries/Probes.hpp"
#include "Require.hpp"

namespace {

using eos::game::Command;
using eos::game::Controller;
using eos::game::LegalAction;
using eos::game::LegalActionKind;
using eos::game::PlayerKind;
using eos::game::SetupGame;
namespace q = eos::game::queries;

} // namespace

int main() {
  std::size_t launches = 0;
  for (std::size_t mission = 0; mission < 7; ++mission) {
    SetupGame setup;
    setup.mission = mission;
    for (auto &player : setup.players)
      player.kind = PlayerKind::kEmpty;
    setup.players[0] = {"One", PlayerKind::kHuman};
    Controller start;
    EOS_REQUIRE(start.process(Command{setup}));
    const auto targets = q::launchTargets(start.game(), 0);
    EOS_REQUIRE(!targets.empty());
    for (const auto &target : targets) {
      // Each launch starts from the new game: cash and free records are limited.
      Controller controller = start;
      LegalAction launch;
      launch.kind = LegalActionKind::kLaunchProbe;
      launch.player = 0;
      launch.subject = target.planet;
      launch.target = target.body;
      EOS_REQUIRE(controller.process(Command{launch}));
      const auto &probes = controller.game().state().probes;
      EOS_REQUIRE(probes.size() == 1);
      EOS_REQUIRE(probes.front().quarters_to_arrival == target.eta);
      ++launches;
    }
  }
  std::cout << "q_probe_eta: " << launches << " launches\n";
  return 0;
}
