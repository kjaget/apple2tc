// The module pictures (frontend/art) against the game's footprints, and the use of the module
// and station pictures on the station screen.
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>
#include <vector>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/art/ModuleArt.hpp"
#include "../frontend/art/StationArt.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/StationBuilder.hpp"
#include "../game/construction/Construction.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/Stations.hpp"
#include "Require.hpp"

namespace {

namespace fe = eos::frontend;
namespace q = eos::game::queries;
using eos::game::construction::Rotation;
using eos::game::construction::UseState;

constexpr ImTextureID kTexture = 77;
constexpr ImTextureID kStageTexture = 100; // and the stage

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

std::size_t picturesDrawn(ImTextureID texture = kTexture) {
  std::size_t count = 0;
  const ImDrawData *data = ImGui::GetDrawData();
  for (int l = 0; l < data->CmdListsCount; ++l) {
    for (const auto &command : data->CmdLists[l]->CmdBuffer) {
      if (command.GetTexID() == texture)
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

  // Every class built from cargo has a picture for each stage of building, drawn in place of the
  // grid: the plan (the complete picture) below a quarter, then one more at each quarter.
  const auto setTextures = [](bool on) {
    for (int stage = 1; stage <= fe::kStationArtStages; ++stage)
      fe::setStationArtTexture(stage, on ? kStageTexture + static_cast<ImTextureID>(stage) : 0);
  };
  EOS_REQUIRE(fe::stationArtStage(0, 0, false) == 0 && fe::stationArtStage(0, 0, true) == 4);
  EOS_REQUIRE(fe::stationArtStage(20, 20, false) == 3); // complete only when the game says so
  ui.module.reset();
  ui.station = 1;
  for (const int code : {8, 9, 10, 11, 12, 13, 14, 15, 19, 20}) {
    const auto stationClass = static_cast<std::uint8_t>(code);
    const auto rule = eos::game::construction::completion_rule(stationClass);
    const int needed = rule.total + rule.ore;
    EOS_REQUIRE(needed != 0);
    // Just under and at each quarter, and complete.
    struct Case {
      int have, stage;
    };
    std::vector<Case> cases{{0, 0}};
    for (int quarter = 1; quarter <= 4; ++quarter) {
      const int at = (needed * quarter + 3) / 4;
      cases.push_back({at - 1, quarter - 1});
      cases.push_back({at, quarter});
    }
    for (const auto &[have, stage] : cases) {
      eos::state::GameState state;
      EOS_REQUIRE(static_cast<bool>(eos::state::load(state, session.save().blob)));
      if (state.stations.size() < 2 || state.stations[1].owner != 0)
        state.stations.insert(
            state.stations.begin() + 1, eos::game::makeStationRecord(0, 1, 2, 0, 0));
      auto &station = state.stations[1];
      station.station_class = stationClass;
      station.complete = stage == 4;
      const int cargo = std::min<int>(have, rule.total);
      station.delivery_counters = {static_cast<std::uint8_t>(cargo), 0, 0, 0};
      station.ore_units = static_cast<std::uint8_t>(have - cargo);
      const auto saved = eos::state::save(state);
      EOS_REQUIRE(static_cast<bool>(saved) && session.load(saved.blob).accepted);
      setTextures(false);
      EOS_REQUIRE(!fe::hasStationPicture(stationClass) && draw() == 0);
      setTextures(true);
      EOS_REQUIRE(fe::hasStationPicture(stationClass));
      draw();
      for (int other = 1; other <= fe::kStationArtStages; ++other) {
        const std::size_t want = other == (stage == 0 ? 4 : stage) ? 1 : 0;
        const auto drawn = picturesDrawn(kStageTexture + static_cast<ImTextureID>(other));
        if (drawn != want) {
          std::cerr << "class " << code << ", " << have << " of " << needed << ": stage " << other
                    << " drawn " << drawn << " times\n";
          EOS_REQUIRE(false);
        }
      }
    }
  }
  EOS_REQUIRE(
      !fe::hasStationPicture(0) && !fe::hasStationPicture(7) && !fe::hasStationPicture(0x20));
  setTextures(false);
  std::cout << "ui_module_art passed\n";
  return 0;
}
