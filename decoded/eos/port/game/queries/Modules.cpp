#include "Modules.hpp"

#include <limits>

#include "Calendar.hpp"
#include "Stations.hpp"

namespace eos::game::queries {
namespace {

using eos::game::construction::ModuleRole;
using eos::game::construction::UseState;

constexpr std::size_t kModuleTypes = 40;
constexpr std::size_t kLastListedModule = 38; // construction.md R3: op 37 lists 0..38
constexpr std::uint8_t kNoTechnology = 0xFF; // construction.md R3: tech index 255

// $DA8A[module]: 0 none, 1 support (2-6, 38), 2 commerce/research (9-26).
// construction.md section 3.
int useKind(std::size_t module) {
  if ((module >= 2 && module <= 6) || module == 38)
    return 1;
  if (module >= 9 && module <= 26)
    return 2;
  return 0;
}

} // namespace

ModuleGroup moduleGroup(std::size_t module) {
  if (module == 9)
    return ModuleGroup::kEnergy;
  const auto *row = eos::game::construction::find_module_role(module);
  if (row == nullptr)
    return ModuleGroup::kOther;
  switch (row->role) {
  case ModuleRole::kCommand:
    return ModuleGroup::kCommand;
  case ModuleRole::kLogistics:
    return ModuleGroup::kLogistics;
  case ModuleRole::kSupport:
    return ModuleGroup::kSupport;
  case ModuleRole::kCargo:
    return ModuleGroup::kCargo;
  case ModuleRole::kCommerce:
    switch (row->class_group) {
    case 1:
      return ModuleGroup::kEnergy;
    case 2:
      return ModuleGroup::kComm;
    case 3:
      return ModuleGroup::kResource;
    case 4:
      return ModuleGroup::kShuttle;
    case 5:
      return ModuleGroup::kFabrication;
    default:
      return ModuleGroup::kOther;
    }
  case ModuleRole::kNone:
    break;
  }
  return ModuleGroup::kOther;
}

bool moduleAvailable(const Game &game, std::size_t player, std::size_t module) {
  const auto &state = game.state();
  if (player >= state.players.size() || module > kLastListedModule)
    return false;
  const auto &definition = state.module_definitions[module];
  if (definition.prerequisite_technology == kNoTechnology)
    return true;
  if (definition.prerequisite_technology >= state.technologies.size())
    return false;
  const auto &tech = state.technologies[definition.prerequisite_technology];
  return eos::game::construction::ConstructionService{}.technology_available(
      tech.level_letter(player),
      tech.level_progress(player),
      definition.prerequisite_letter,
      definition.prerequisite_number);
}

eos::model::Megacredits timesCount(eos::model::Megacredits each, std::size_t count) {
  const std::uint64_t product = static_cast<std::uint64_t>(each.ticks()) * count;
  constexpr std::uint64_t kMax = std::numeric_limits<std::uint32_t>::max();
  return eos::model::Megacredits::from_ticks_unchecked(
      static_cast<std::uint32_t>(product > kMax ? kMax : product));
}

std::vector<ModuleInfo> catalogue(const Game &game, std::size_t player) {
  std::vector<ModuleInfo> result;
  const auto &state = game.state();
  if (player >= state.players.size())
    return result;
  const auto &record = state.players[player];
  for (std::size_t m = 0; m < kModuleTypes; ++m) {
    const auto &definition = state.module_definitions[m];
    ModuleInfo info;
    info.id = m;
    info.name = nameText(definition.name.bytes);
    info.group = moduleGroup(m);
    info.available = moduleAvailable(game, player, m);
    info.price = definition.purchase_price;
    info.opCost = definition.operating_cost;
    info.baseCharge = definition.base_charge;
    info.crew = definition.crew;
    info.life = definition.life;
    info.galleyGym = definition.galley_gym;
    info.power = definition.power;
    info.tons = definition.mass;
    info.readyStock = record.ready_stock(m);
    result.push_back(std::move(info));
  }
  return result;
}

std::optional<PlacedModule> placedModule(const Game &game, std::size_t station, std::size_t cell) {
  const auto cells = grid(game, station);
  if (cell >= cells.size() || !cells[cell].module)
    return std::nullopt;
  PlacedModule placed;
  placed.anchor = *cells[cell].anchor;
  placed.id = *cells[cell].module;
  placed.use = cells[cell].use;
  switch (useKind(placed.id)) {
  case 2:
    placed.allowedUses = {UseState::kResearch, UseState::kCommerce, UseState::kInactive};
    break;
  case 1:
    placed.allowedUses = {UseState::kResearch, UseState::kInactive};
    break;
  default:
    placed.allowedUses = {UseState::kResearch};
    break;
  }
  return placed;
}

} // namespace eos::game::queries
