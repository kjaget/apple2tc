#include "Modules.hpp"

#include <limits>

#include "../GameConstants.hpp"
#include "Calendar.hpp"
#include "Stations.hpp"

namespace eos::game::queries {
namespace {

using eos::game::construction::ModuleRole;
using eos::game::construction::UseState;

constexpr std::size_t kLastListedModule = 38; // construction.md R3: op 37 lists 0..38
constexpr std::size_t kShortConnector = 7;
constexpr std::size_t kLongConnector = 8;

std::optional<TechnologyNeed>
technologyNeed(const Game &game, std::size_t player, const eos::model::ModuleDefinition &definition) {
  const auto &technologies = game.state().technologies;
  const std::size_t index = definition.prerequisite_technology;
  if (index >= technologies.size()) // kNoTechnology
    return std::nullopt;
  const auto &tech = technologies[index];
  TechnologyNeed need;
  need.activity = index;
  need.name = nameText(tech.name.bytes);
  need.letter = static_cast<char>(definition.prerequisite_letter);
  need.number = definition.prerequisite_number;
  need.levelLetter = static_cast<char>(tech.level_letter[player]);
  need.levelProgress = tech.level_progress[player];
  return need;
}

} // namespace

ModuleGroup moduleGroup(std::size_t module) {
  if (module == 9)
    return ModuleGroup::kEnergy;
  if (module == kShortConnector || module == kLongConnector)
    return ModuleGroup::kCore; // no role row; the manual's basic-station parts (HC1)
  const auto *row = eos::game::construction::find_module_role(module);
  if (row == nullptr)
    return ModuleGroup::kOther;
  switch (row->role) {
  case ModuleRole::kCommand:
  case ModuleRole::kLogistics:
  case ModuleRole::kSupport:
    return ModuleGroup::kCore;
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

std::string moduleName(const Game &game, std::size_t module) {
  const auto &definitions = game.state().module_definitions;
  return module < definitions.size() ? nameText(definitions[module].name.bytes) : std::string{};
}

bool moduleAvailable(const Game &game, std::size_t player, std::size_t module) {
  const auto &state = game.state();
  if (player >= state.players.size() || module > kLastListedModule)
    return false;
  const auto &definition = state.module_definitions[module];
  if (definition.prerequisite_technology == constants::kNoTechnology)
    return true;
  if (definition.prerequisite_technology >= state.technologies.size())
    return false;
  const auto &tech = state.technologies[definition.prerequisite_technology];
  return eos::game::construction::ConstructionService{}.technology_available(
      tech.level_letter[player],
      tech.level_progress[player],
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
  for (std::size_t m = 0; m < constants::kModuleTypeCount; ++m) {
    const auto &definition = state.module_definitions[m];
    ModuleInfo info;
    info.id = m;
    info.name = moduleName(game, m);
    info.group = moduleGroup(m);
    info.available = moduleAvailable(game, player, m);
    info.need = technologyNeed(game, player, definition);
    info.price = definition.purchase_price;
    info.opCost = definition.operating_cost;
    info.baseCharge = definition.base_charge;
    info.crew = definition.crew;
    info.life = definition.life;
    info.galleyGym = definition.galley_gym;
    info.power = definition.power;
    info.tons = definition.mass;
    info.readyStock = record.ready_stock[m];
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
  placed.allowedUses = allowedUses(placed.id);
  return placed;
}

std::vector<UseState> allowedUses(std::size_t module) {
  // In the order of the op 47 rows (scenes-construction.md section 47). A module with no
  // use kind gets none: its one op 47 row re-selects state 0 and changes nothing.
  std::vector<UseState> uses;
  if (eos::game::construction::use_kind(module) == 0)
    return uses;
  for (const auto use : {UseState::kResearch, UseState::kCommerce, UseState::kInactive}) {
    if (eos::game::construction::use_allowed(module, use))
      uses.push_back(use);
  }
  return uses;
}

std::string useName(std::size_t module, UseState use) {
  if (eos::game::construction::use_kind(module) == 0)
    return {};
  switch (use) {
  case UseState::kResearch:
    return eos::game::construction::use_kind(module) == 1 ? "Support" : "Research";
  case UseState::kCommerce:
    return "Commerce";
  case UseState::kInactive:
    break;
  }
  return "Inactive";
}

} // namespace eos::game::queries
