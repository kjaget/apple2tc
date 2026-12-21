#include "Settlement.hpp"

namespace eos::game::settlement {

// Step 4 ($E561, turn.md 4.3 step 4). Ported: only the probe countdown
// (settlement-detail.md D7, $E5B0). No mission points are awarded.
void SettlementService::missionPoints(SettlementState &state) {
  runMarker(SettlementStep::kMissionPoints);
  for (auto &probe : state.probes) {
    if (probe.quarters_to_arrival != 0)
      --probe.quarters_to_arrival;
  }
}

} // namespace eos::game::settlement
