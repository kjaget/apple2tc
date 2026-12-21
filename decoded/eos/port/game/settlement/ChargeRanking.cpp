#include "Settlement.hpp"

namespace eos::game::settlement {

// Step 6 ($E69F, turn.md 4.3 step 6): not ported.
void SettlementService::chargeRanking(SettlementState &) {
  runMarker(SettlementStep::kChargeRanking);
}

} // namespace eos::game::settlement
