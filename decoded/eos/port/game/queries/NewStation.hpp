#pragma once

#include <cstddef>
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

struct NewStationOffer {
  eos::model::Megacredits licence{};
  std::size_t slotsUsed{};
  std::size_t slotsMax{};
  std::size_t permits{};
  bool loansClear{};
  // Every blocking reason except the place (a place has its own reason).
  bool canOpen{};
  std::string reason; // empty when canOpen
  std::vector<StationLocation> locations;
};

[[nodiscard]] NewStationOffer newStationOffer(const Game &game, std::size_t player);

} // namespace eos::game::queries
