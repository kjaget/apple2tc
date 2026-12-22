// The module pictures (frontend/art) against the game's footprints, and their use on the
// station screen.
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/art/ModuleArt.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/StationBuilder.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/Stations.hpp"
#include "Require.hpp"

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;
using eos::game::construction::Rotation;
using eos::game::construction::UseState;

constexpr ImTextureID kTexture = 77;

// Each picture is as large as the footprint and draws only on cells the module takes.
std::size_t check_footprints(const eos::game::Game &game) {
  std::size_t modules = 0;
  for (std::size_t module = 0; module < 40; ++module) {
    if (fe::moduleSprite(module, UseState::kResearch, Rotation::kZero) == nullptr)
      continue;
    ++modules;
    const auto uses = q::allowedUses(module);
    for (unsigned turn = 0; turn < 4; ++turn) {
      const auto rotation = static_cast<Rotation>(turn);
      const auto *first = fe::moduleSprite(module, UseState::kResearch, rotation);
      EOS_REQUIRE(first != nullptr);
      // Every use has its own picture.
      for (const auto use : uses)
        EOS_REQUIRE(use == UseState::kResearch || fe::moduleSprite(module, use, rotation) != first);
      const auto parts = q::moduleFootprint(game, module, rotation);
      EOS_REQUIRE(!parts.empty());
      int minRow = 0, maxRow = 0, minColumn = 0, maxColumn = 0;
      for (const auto &part : parts) {
        minRow = std::min(minRow, part.row);
        maxRow = std::max(maxRow, part.row);
        minColumn = std::min(minColumn, part.column);
        maxColumn = std::max(maxColumn, part.column);
      }
      unsigned taken = 0;
      for (const auto &part : parts)
        taken |= 1U << (4 * (part.row - minRow) + part.column - minColumn);
      for (const auto use : {UseState::kResearch, UseState::kCommerce, UseState::kInactive}) {
        const auto *sprite = fe::moduleSprite(module, use, rotation);
        if (sprite->width != maxColumn - minColumn + 1 || sprite->height != maxRow - minRow + 1 ||
            (sprite->cells & ~taken) != 0) {
          std::cerr << "module " << module << " rotation " << turn << ": picture "
                    << int(sprite->width) << "x" << int(sprite->height) << " cells " << std::hex
                    << sprite->cells << ", footprint " << taken << std::dec << "\n";
          EOS_REQUIRE(false);
        }
      }
    }
  }
  return modules;
}

std::size_t picturesDrawn() {
  std::size_t count = 0;
  const ImDrawData *data = ImGui::GetDrawData();
  for (int l = 0; l < data->CmdListsCount; ++l) {
    for (const auto &command : data->CmdLists[l]->CmdBuffer) {
      if (command.GetTexID() == kTexture)
        count += command.ElemCount / 6;
    }
  }
  return count;
}

} // namespace

int main() {
  eos::app::GameSession session;
  fe::UiState ui;
  eos::imgui::Headless headless;
  fe::openNewGame(ui);
  ui.setup.seed = 0;
  fe::setMission(ui, 0);
  const auto apply = [&](const fe::Intents &intents) {
    const auto outcomes = session.apply(intents);
    for (const auto &outcome : outcomes)
      EOS_REQUIRE(outcome.accepted);
    fe::afterOutcomes(ui, outcomes, session.game());
  };
  fe::Intents start;
  start.list.push_back(fe::setupGameOf(ui.setup));
  apply(start);
  EOS_REQUIRE(fe::closeTopModal(ui, session.game()));
  EOS_REQUIRE(fe::closeTopModal(ui, session.game()));

  EOS_REQUIRE(check_footprints(session.game()) == 39); // all but the Probe, never placed

  // Command and the Computer Lab.
  fe::Intents build;
  build.list.push_back(fe::place(0, 0, 4, 4, 0, Rotation::kZero, false));
  build.list.push_back(fe::place(0, 0, 4, 6, 14, Rotation::kZero, false));
  apply(build);
  const auto cells = q::grid(session.game(), 0);
  EOS_REQUIRE(cells[52].rotation == Rotation::kZero && !cells[0].rotation);

  const auto draw = [&] {
    for (int i = 0; i < 2; ++i) {
      headless.frame([&] {
        fe::Intents out;
        fe::drawStationBuilder(session.game(), ui, out);
      });
    }
    return picturesDrawn();
  };
  ui.module.reset();
  EOS_REQUIRE(!fe::moduleArtLoaded() && draw() == 0);
  fe::setModuleArtTexture(kTexture);
  EOS_REQUIRE(draw() == 2);
  ui.module = 9;
  EOS_REQUIRE(draw() == 3); // and the inspector's Solar Collector
  ui.module = 39; // the Probe has no picture
  EOS_REQUIRE(draw() == 2);
  fe::setModuleArtTexture(0);
  std::cout << "ui_module_art passed\n";
  return 0;
}
