#include "Activities.hpp"

#include "Calendar.hpp"

namespace eos::game::queries {

DemandBucket demandBucket(std::uint32_t now, std::uint32_t previous) {
  const std::int64_t change = static_cast<std::int64_t>(now) - static_cast<std::int64_t>(previous);
  const bool down = change < 0;
  const std::int64_t size = down ? -change : change;
  const bool over = static_cast<std::int64_t>(now / 10) - size < 0;
  return down ? (over ? DemandBucket::kDownOver10 : DemandBucket::kDown)
              : (over ? DemandBucket::kUpOver10 : DemandBucket::kUpOrEven);
}

std::vector<ActivityInfo> activities(const Game &game, std::size_t player) {
  std::vector<ActivityInfo> result;
  const auto &state = game.state();
  if (player >= state.players.size())
    return result;
  for (std::size_t t = 0; t < state.technologies.size(); ++t) {
    const auto &tech = state.technologies[t];
    ActivityInfo info;
    info.index = t;
    info.name = nameText(tech.name.bytes);
    info.demand = tech.demand_now();
    info.change = static_cast<std::int64_t>(tech.demand_now()) -
        static_cast<std::int64_t>(tech.demand_previous());
    info.bucket = demandBucket(tech.demand_now(), tech.demand_previous());
    info.levelLetter = static_cast<char>(tech.level_letter(player));
    info.levelProgress = tech.level_progress(player);
    for (std::size_t i = 0; i < eos::model::Technology::kLinkedModules; ++i) {
      const auto id = tech.linked_module(i);
      if (id != eos::model::Technology::kNoLinkedModule)
        info.modules.push_back(id);
    }
    result.push_back(std::move(info));
  }
  return result;
}

std::vector<std::size_t> activitiesOfModule(const Game &game, std::size_t module) {
  std::vector<std::size_t> result;
  for (const auto &info : activities(game, 0)) {
    for (const auto id : info.modules) {
      if (id == module) {
        result.push_back(info.index);
        break;
      }
    }
  }
  return result;
}

} // namespace eos::game::queries
