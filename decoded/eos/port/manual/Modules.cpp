// Writes modules.json for the manual: what the game's modules cost, need, give and look like at
// the start of a game with the rebalanced rules. The target owi-manual runs it.
#include <array>
#include <cstdio>
#include <string>
#include <vector>

#include "app/GameSession.hpp"
#include "game/queries/Activities.hpp"
#include "game/queries/Modules.hpp"
#include "game/queries/Stations.hpp"

namespace {

using namespace eos;
namespace q = game::queries;

constexpr std::size_t kModules = 39; // without the probe
constexpr std::uint8_t kResearchMission = 0, kColonyMission = 5;

app::GameSession newGame(std::uint8_t mission) {
  game::SetupGame setup;
  setup.mission = mission;
  setup.seed = 1;
  setup.rebalanced = true;
  setup.ownTechnologySpread = true;
  setup.players[0] = {"Manual", game::PlayerKind::kHuman, game::PlayerColor::kAmber};
  for (std::size_t p = 1; p < setup.players.size(); ++p)
    setup.players[p] = {"", game::PlayerKind::kEmpty};
  app::GameSession session;
  session.apply(app::Intent{game::Command{setup}});
  return session;
}

std::string money(model::Megacredits sum) {
  return std::to_string(sum.ticks() / 10) + "." + std::to_string(sum.ticks() % 10);
}

std::string twoDigits(unsigned number) {
  return (number < 10 ? "0" : "") + std::to_string(number);
}

} // namespace

int main() {
  const app::GameSession first = newGame(kResearchMission), late = newGame(kColonyMission);
  const game::Game &game = first.game();
  const auto modules = q::catalogue(game, 0);
  const auto activities = q::activities(game, 0);
  if (modules.size() < kModules || activities.empty()) {
    std::fprintf(stderr, "owi-manual-modules: the game did not start\n");
    return 1;
  }
  std::printf("[\n");
  for (std::size_t m = 0; m < kModules; ++m) {
    const auto &info = modules[m];
    // The news may have changed prices and upkeep already; these are the ones before it.
    const auto &record = game.state().module_definitions[m];
    const auto &lateRecord = late.game().state().module_definitions[m];
    std::string needs, serves, cells;
    if (info.need)
      needs = info.need->name + " " + info.need->letter + " " + twoDigits(info.need->number);
    for (const auto a : q::activitiesOfModule(game, m))
      serves += (serves.empty() ? "\"" : ", \"") + activities[a].name + "\"";
    for (const auto &cell : q::moduleFootprint(game, m, game::construction::Rotation::kZero))
      cells += (cells.empty() ? "[" : ", [") + std::to_string(cell.row) + ", " +
          std::to_string(cell.column) + ", " + std::to_string(cell.sides) + "]";
    std::printf(
        "{\"id\": %zu, \"name\": \"%s\", \"price\": %s, \"upkeep\": %s, \"charge\": %s, "
        "\"late_price\": %s, \"late_charge\": %s, \"crew\": %d, \"life\": %d, \"galley\": %d, "
        "\"power\": %d, \"tons\": %d, \"needs\": \"%s\", \"serves\": [%s], \"cells\": [%s]}%s\n",
        m,
        info.name.c_str(),
        money(record.first_purchase_price).c_str(),
        money(record.first_operating_cost).c_str(),
        money(record.base_charge).c_str(),
        money(lateRecord.first_purchase_price).c_str(),
        money(lateRecord.base_charge).c_str(),
        info.crew,
        info.life,
        info.galleyGym,
        info.power,
        info.tons,
        needs.c_str(),
        serves.c_str(),
        cells.c_str(),
        m + 1 < kModules ? "," : "");
  }
  std::printf("]\n");
}
