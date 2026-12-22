#include "Settlement.hpp"

namespace eos::game::settlement {

// Step 2 ($E1B0, turn.md 4.3 step 2), for every station of class >= $20: bit 0 one
// research try, bit 1 the scoring quotas (+3 stations, +7 probes) and the outer-planet
// permission from planet 4 on, bit 2 +2 on every technology level number of the owner
// (while < 199), bit 3 (TransBase) +1 station permit ($920C, up to 255), bit 4 one
// research try for modules 24-26.
void SettlementService::stationBonuses(
    eos::state::GameState &state,
    SettlementScratch &scratch,
    eos::model::RandomSource &) {
  runMarker(SettlementStep::kStationBonuses);
  for (const auto &station : state.stations) {
    const auto o = station.owner;
    if (o >= state.players.size() || station.station_class < 0x20)
      continue;
    const auto code = station.station_class;
    auto &permits = state.play.station_permits[o];
    if ((code & constants::kTransBaseClassBit) != 0 && permits < 255)
      ++permits;
    if ((code & 0x01) != 0)
      ++scratch.research_tries[o];
    if ((code & 0x02) != 0) {
      scratch.station_quotas[o] = static_cast<std::uint8_t>(scratch.station_quotas[o] + 3);
      scratch.probe_quotas[o] = static_cast<std::uint8_t>(scratch.probe_quotas[o] + 7);
      if (eos::model::raw(station.planet) >= 4)
        scratch.outer_planet_permission[o] = true;
    }
    if ((code & 0x04) != 0) {
      for (auto &technology : state.technologies) {
        if (technology.ad_strength[o] < 199)
          technology.ad_strength[o] = static_cast<std::uint8_t>(technology.ad_strength[o] + 2);
      }
    }
    if ((code & 0x10) != 0)
      ++scratch.advanced_research_tries[o];
  }
}

} // namespace eos::game::settlement
