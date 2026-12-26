#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "../../model/Megacredits.hpp"
#include "../Game.hpp"

// Read side of op 40 (new station); kb/notes/construction.md R1.
namespace eos::game::queries {

struct StationLocation {
  std::size_t planet{};
  std::size_t body{};
  std::string name; // the body's name from the planet record
  bool allowed{};
  std::string reason; // empty when allowed
};

// A cargo module and how many of them a type takes.
struct StationPart {
  std::size_t module{};
  std::uint8_t count{};
};

// Free Form (code 0) or one of the ten advanced classes.
struct StationType {
  std::uint8_t code{};
  std::string name;
  bool allowed{};
  std::string reason; // empty when allowed
  std::size_t planet{}; // where the class usually goes
  std::size_t body{};
  std::uint16_t cargo{}; // the cargo modules that complete it, and the ore
  std::uint8_t ore{};
  std::vector<StationPart> parts; // which they are, `cargo` together
};

struct NewStationOffer {
  eos::model::Megacredits licence{};
  std::size_t slotsUsed{};
  std::size_t slotsMax{};
  std::size_t permits{};
  bool loansClear{};
  // Every blocking reason except the class and the place (they have their own reasons).
  bool canOpen{};
  std::string reason; // empty when canOpen
  std::vector<StationType> types; // Free Form first
  std::vector<StationLocation> locations; // `allowed` for the class asked about
};

[[nodiscard]] NewStationOffer
newStationOffer(const Game &game, std::size_t player, std::uint8_t classCode = 0);

} // namespace eos::game::queries
