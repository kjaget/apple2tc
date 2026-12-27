#include "QuarterEnd.hpp"

#include <algorithm>
#include <cstdint>
#include <limits>

#include "../activities/Activities.hpp"
#include "../finance/ThisQuarter.hpp"
#include "Modules.hpp"
#include "Shuttles.hpp"
#include "Stations.hpp"

namespace eos::game::queries {

QuarterEnd quarterEnd(const Game &game, std::size_t player) {
  QuarterEnd end;
  const auto &state = game.state();
  if (player >= state.players.size())
    return end;
  const auto &record = state.players[player];
  end.last = state.mission.quarter_limit != 0 && state.quarter >= state.mission.quarter_limit;

  for (const auto &row : stationsByClass(game, player))
    end.stations += row.count;
  for (const auto &station : stations(game, player)) {
    const auto cells = grid(game, station.index);
    for (std::size_t cell = 0; cell < cells.size(); ++cell) {
      if (!cells[cell].module || cells[cell].anchor != cell)
        continue;
      const bool off = cells[cell].use == construction::UseState::kInactive &&
          !allowedUses(*cells[cell].module).empty();
      ++(off ? end.off : end.modules);
    }
  }

  const auto figures = finance::thisQuarter(state, player);
  end.cash = record.cash;
  end.income = figures.incomeLikely;
  end.newTypes = figures.typesWithoutUse;
  end.expenses = figures.expenses;
  const std::int64_t rest =
      static_cast<std::int64_t>(end.cash.ticks()) + end.income.ticks() - end.expenses.ticks();
  end.loan = eos::model::Megacredits::from_ticks_unchecked(static_cast<std::uint32_t>(
      std::clamp<std::int64_t>(-rest, 0, std::numeric_limits<std::uint32_t>::max())));
  for (std::size_t c = 0; c < record.research_count.size(); ++c) {
    const std::size_t owned = record.module_count[eos::model::Player::kFirstCommerceType + c],
                      labs = record.research_count[c];
    end.labs += labs;
    end.selling += owned > labs ? owned - labs : 0;
  }

  for (const auto &probe : state.probes) {
    if (probe.owner.value() != player || probe.quarters_to_arrival == 0)
      continue;
    ++end.probes;
    end.probesArriving += probe.quarters_to_arrival == 1 ? 1U : 0U;
  }

  for (const auto &ready : readyStock(game, player))
    end.lost += ready.count;
  for (const auto &flight : state.vehicles) {
    if (flight.launch_quarter != state.quarter + 1)
      continue;
    end.arriving += activities::cargoOf(flight, player).size();
    end.freeTons += state.play.shuttles ? activities::freeTons(state, flight, player) : 0;
  }
  return end;
}

} // namespace eos::game::queries
