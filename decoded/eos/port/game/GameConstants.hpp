#pragma once

#include <cstddef>
#include <cstdint>

#include "../model/Megacredits.hpp"
#include "../model/RecordTypes.hpp"

// Game rule values with one name each. Money is Megacredits (ticks of 0.1
// credit); counts are plain integers; rates are numerator/denominator.
// Every value carries its evidence: a KB note (decoded/eos/kb/notes) and
// section, or the generated record it is read from. A value without evidence
// stays a literal at its use, marked "unexplained: <review row id>".
namespace eos::game::constants {

struct Rate {
  std::uint32_t numerator;
  std::uint32_t denominator;
};

// Player name length: the size of the generated Player record's name field
// (data/generated/records.hpp, model/RecordTypes.hpp Player::name).
inline constexpr std::size_t kPlayerNameLength = sizeof(eos::model::Player::name.bytes);

// Savings pay 7% and loans cost 10% at each settlement, applied as 107/100 and
// 110/100. Evidence: kb/notes/setup.md section 2 row apply_interest_reset_players;
// kb/notes/subsystems.md section 4 step 1 ("savings x 107/100; loans x 110/100").
inline constexpr Rate kSavingsInterest{107, 100};
inline constexpr Rate kLoanInterest{110, 100};

// Loan limit is max(500 ticks, profit / 5). Evidence: kb/notes/subsystems.md
// section 2.8 ("loan limit max(500, profit / 5) tenths").
inline constexpr std::uint32_t kLoanLimitMinimumTicks = 500;
inline constexpr std::int64_t kLoanLimitProfitDivisor = 5;

// A new station licence costs 250.0 (2500 ticks). Evidence: kb/notes/bytecode.md
// line 222 table row "A new station license costs 250$"; kb/notes/scenes-construction.md.
inline constexpr std::uint32_t kStationLicenceTicks = 2500;

// Launching a probe costs 40.0 (400 ticks). Evidence: kb/notes/activities.md
// section 1 ("Probe costs 40.0 (400 tenths; observed F014 2000 -> 1600)").
inline constexpr std::uint32_t kProbePriceTicks = 400;

// 256 probe records; a record whose byte 0 is $64 is free. Evidence:
// kb/notes/activities.md section 2 R1 (records 0 to 255, first with byte 0 = $64).
inline constexpr std::size_t kProbeCapacity = 256;
inline constexpr std::uint8_t kFreeRecord = 0x64;

// Station metadata is $140 bytes; the 12x12 grid holds $64 for an empty cell.
// Evidence: kb/notes/setup.md section 4 (kind 8, index $07, $140 bytes to
// $F280); kb/notes/subsystems.md section 2.9 ("12x12 grid $F2A0, value $64 empty").
inline constexpr std::size_t kStationMetadataSize = 0x140;
inline constexpr std::uint8_t kEmptyGridCell = 0x64;

} // namespace eos::game::constants
