// The module pictures (frontend/art) against the game's footprints, and the use of the module
// and station pictures on the Stations page.
#include <algorithm>
#include <cfloat>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <vector>

#include "../frontend/art/ModuleArt.hpp"
#include "../frontend/art/StationArt.hpp"
#include "../game/construction/Construction.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/Stations.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;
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

// Where the last frame shows a part of the texture.
std::vector<ImRect> pictures(ImTextureID texture) {
  std::vector<ImRect> found;
  const ImDrawData *data = ImGui::GetDrawData();
  for (const ImDrawList *list : data->CmdLists) {
    for (const auto &command : list->CmdBuffer) {
      if (command.GetTexID() != texture)
        continue;
      EOS_REQUIRE(command.ElemCount % 6 == 0);
      for (unsigned i = 0; i < command.ElemCount; i += 6) {
        ImRect box(FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX);
        for (unsigned k = 0; k < 6; ++k)
          box.Add(list->VtxBuffer[static_cast<int>(
                                      command.VtxOffset +
                                      list->IdxBuffer[static_cast<int>(command.IdxOffset + i + k)])]
                      .pos);
        found.push_back(box);
      }
    }
  }
  return found;
}

// Command and the Computer Lab on the grid; the list of modules and the inspector have pictures
// too.
void checkModules(const Setting &setting) {
  UiFixture f(setting);
  f.start();
  EOS_REQUIRE(check_footprints(f.game()) == 39); // all but the Probe, never placed
  f.edit([](auto &state) {
    state.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(100000);
  });
  f.send(fe::place(0, 0, 4, 4, 0, Rotation::kZero, false));
  f.send(fe::place(0, 0, 4, 6, 14, Rotation::kZero, false));
  const auto cells = q::grid(f.game(), 0);
  EOS_REQUIRE(cells[52].rotation == Rotation::kZero && !cells[0].rotation);

  std::size_t onGrid = 0, others = 0;
  const auto draw = [&] {
    f.frames(2);
    ImVec2 lo, hi, none;
    EOS_REQUIRE(f.headless.bounds("cell:0", lo, none) && f.headless.bounds("cell:143", none, hi));
    onGrid = others = 0;
    for (const auto &box : pictures(kTexture))
      ++(ImRect(lo, hi).Contains(box.GetCenter()) ? onGrid : others);
  };
  f.ui.module.reset();
  EOS_REQUIRE(!fe::moduleArtLoaded());
  draw();
  EOS_REQUIRE(onGrid == 0 && others == 0);
  fe::setModuleArtTexture(kTexture);
  draw();
  EOS_REQUIRE(onGrid == 2);
  const std::size_t listed = others;
  EOS_REQUIRE(listed != 0);
  f.ui.module = 9;
  draw();
  EOS_REQUIRE(onGrid == 2 && others == listed + 1); // and the inspector's Solar Collector
  f.ui.module = 39; // the Probe has no picture
  draw();
  EOS_REQUIRE(onGrid == 2 && others == listed);
  fe::setModuleArtTexture(0);
}

// Every class built from cargo has a picture for each stage of building, drawn in place of the
// grid: the plan (the complete picture) below a quarter, then one more at each quarter.
void checkStations(const Setting &setting) {
  const auto setTextures = [](bool on) {
    for (int stage = 1; stage <= fe::kStationArtStages; ++stage)
      fe::setStationArtTexture(stage, on ? kStageTexture + static_cast<ImTextureID>(stage) : 0);
  };
  EOS_REQUIRE(fe::stationArtStage(0, 0, false) == 0 && fe::stationArtStage(0, 0, true) == 4);
  EOS_REQUIRE(fe::stationArtStage(20, 20, false) == 3); // complete only when the game says so
  UiFixture f(setting);
  f.start();
  f.edit([](auto &state) {
    state.stations.insert(state.stations.begin() + 1, eos::game::makeStationRecord(0, 1, 2, 0, 0));
  });
  f.ui.module.reset();
  f.ui.station = 1;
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
      const int cargo = std::min<int>(have, rule.total);
      f.edit([&](auto &state) {
        auto &station = state.stations[1];
        station.station_class = stationClass;
        station.complete = stage == 4;
        station.delivery_counters = {static_cast<std::uint8_t>(cargo), 0, 0, 0};
        station.ore_units = static_cast<std::uint8_t>(have - cargo);
      });
      setTextures(false);
      EOS_REQUIRE(!fe::hasStationPicture(stationClass));
      f.frames(2);
      setTextures(true);
      EOS_REQUIRE(fe::hasStationPicture(stationClass));
      f.frames(2);
      // The large one is the station; the small ones are the supply of ore, all complete.
      const float large = ImGui::GetIO().DisplaySize.y * 0.3f;
      for (int other = 1; other <= fe::kStationArtStages; ++other) {
        const auto drawn = pictures(kStageTexture + static_cast<ImTextureID>(other));
        const auto stations = std::count_if(drawn.begin(), drawn.end(), [&](const ImRect &box) {
          return std::max(box.GetWidth(), box.GetHeight()) > large;
        });
        if (stations != (other == (stage == 0 ? 4 : stage) ? 1 : 0) ||
            (other != 4 && drawn.size() > 1)) {
          std::cerr << "class " << code << ", " << have << " of " << needed << ": stage " << other
                    << " drawn " << stations << " times\n";
          EOS_REQUIRE(false);
        }
      }
    }
  }
  EOS_REQUIRE(
      !fe::hasStationPicture(0) && !fe::hasStationPicture(7) && !fe::hasStationPicture(0x20));
  setTextures(false);
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkModules(setting);
    checkStations(setting);
  });
  std::cout << "ui_module_art passed\n";
  return 0;
}
