#pragma once

#include <cstddef>
#include <cstdint>

#include "../model/Megacredits.hpp"
#include "../model/RecordTypes.hpp"

// Game rule values with one name each. Money is Megacredits (ticks of 0.1
// credit); counts are plain integers; rates are numerator/denominator.
// Every value carries its evidence: a KB note (decoded/eos/kb/notes) and
// section, or the generated record it is read from. A value without evidence
// stays a literal at its use, marked "unexplained: <what is unknown>".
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

// The 12x12 grid holds $64 for an empty cell. Evidence: kb/notes/subsystems.md
// section 2.9 ("12x12 grid $F2A0, value $64 empty").
inline constexpr std::uint8_t kEmptyGridCell = eos::model::Station::kEmptyCell;

// Table sizes. Module types 0-39 (kb/notes/construction.md R3: op 37 lists 0-38,
// 39 is the probe); 16 technologies (kb/notes/turn.md 4.3 step 5, "r AND 15");
// planets 0-8, each with 14 body slots (kb/notes/data.md, planets); 4 players
// (kb/notes/turn.md 4.1); the commerce tables cover module types 9-28
// (kb/notes/turn.md section 3, research_count).
inline constexpr std::size_t kPlayerCount = 4;
inline constexpr std::size_t kModuleTypeCount = 40;
inline constexpr std::size_t kTechnologyCount = 16;
inline constexpr std::size_t kPlanetCount = 9;
inline constexpr std::size_t kBodyCount = 14;
inline constexpr std::size_t kCommerceTypeCount = 20;
// 128 shuttle flight records (kb/notes/activities.md section 1, kind-5 records).
inline constexpr std::size_t kFlightCapacity = 128;
// The technology index of a module with no technology need (construction.md R3).
inline constexpr std::uint8_t kNoTechnology = 0xFF;
// The four connection sides of a tile, one bit each (construction.md R2, $D555).
inline constexpr std::uint8_t kConnectionMask = 0x0F;
// The cargo byte of the second and later tons of one load (kb/notes/activities.md
// section 4 R8: "for mass slots ... the byte $28 is stored").
inline constexpr std::uint8_t kContinuationCargo = 0x28;
// winner_bits has 2 bits per player: 03 0C 30 C0 (kb/notes/turn.md section 3, $0012).
inline constexpr unsigned kWinnerBitsPerPlayer = 2;
inline constexpr std::uint8_t kWinnerMask = 0x03;

// A player has 32 station slots; slot n of player p has station id 32 p + n.
// Evidence: kb/notes/construction.md section 4 R1 ("$D004[player] = 0, 32, 64,
// 96; the record loops use AND #$1F"), observed.
inline constexpr std::size_t kStationSlotsPerPlayer = 32;

// Station permits ($920C) are set to 1 at each settlement, +1 per station whose
// class has bit 3 (TransBase), -1 per new station (stored in play.station_permits). Evidence: kb/notes/turn.md
// section 4.3 steps 1 and 2; kb/notes/construction.md R1 (inferred).
inline constexpr std::size_t kBasePermits = 1;
inline constexpr std::uint8_t kTransBaseClassBit = 0x08;
inline constexpr std::uint8_t kModularClassFlag = 0x20;

// New stations open at planet 2 (Earth), body 0 (Low Earth). Evidence:
// kb/notes/construction.md R1 ($F46F = 2 at $D29C-$D2E5); kb/notes/stations-advanced.md
// S1 (observed).
inline constexpr std::uint8_t kNewStationPlanet = 2;
inline constexpr std::uint8_t kNewStationBody = 0;
// A new station starts with 20 fuel ($F28E = 20 at $D2E3; stations-advanced.md S1, S9
// observed/inferred); a Cargoliner is refuelled to 20 (R8).
inline constexpr std::uint8_t kStationFuelMax = 20;
// The grid is 12 x 12. In its module cells $64 is empty, a module id is at the
// anchor cell, and $6E + anchor cell number at the other cells of the
// footprint, so a byte above $64 is a pointer. Evidence:
// kb/notes/construction.md section 1 and R9 ("pointers $65+ adjusted by +-12
// or +-1").
inline constexpr std::size_t kStationGridSide = 12;
// A cell value at or above this points to its anchor: $6E + anchor cell number
// (construction.md section 1 and R2).
inline constexpr std::uint8_t kPointerBase = 0x6E;

// Advertising (op 68): 7 kinds, price (kind + 1) x 100 tenths (10.0 ... 70.0),
// strength kind + 1; the buyer's byte +$38+player of the technology record
// rises by the strength (cap $C8 = 200), each other player's falls (floor 0).
// Evidence: kb/notes/activities.md section 4 R10 (inferred; code-read
// $EA27-$EB45); manual-rules.md HA7-HA10.
inline constexpr std::size_t kAdKinds = 7;
inline constexpr std::uint32_t kAdPriceStepTicks = 100;
inline constexpr std::uint8_t kAdByteCap = 200;

} // namespace eos::game::constants
