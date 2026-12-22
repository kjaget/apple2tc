#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "../Game.hpp"
#include "Calendar.hpp"

namespace eos::game::queries {

// One scheduled shuttle flight (activities.md R7). index is the vehicle record
// index kLoadMission takes as its subject.
struct Flight {
  std::size_t index{};
  std::string vehicleName;
  std::uint8_t flight{};
  Date launchDate;
  // Cargo slots still free (byte $64), within the vehicle's slot count.
  std::size_t freeTons{};
  // Slots loaded by the asking player (owner byte = player, not free).
  std::size_t ownCargo{};
  // Shuttles rule on and the launch quarter not yet reached: the same test
  // kLoadMission applies.
  bool loadable{};
};

[[nodiscard]] std::vector<Flight> flights(const Game &game, std::size_t player);

// The player has already had this quarter's first look at the flights (Game::openShuttles).
[[nodiscard]] bool shuttlesOpened(const Game &game, std::size_t player);

struct ReadyStock {
  std::size_t module{};
  std::uint16_t count{};
};

// Module types with ready stock > 0 ($F0C8 + 2m, "Ready on shuttles").
[[nodiscard]] std::vector<ReadyStock> readyStock(const Game &game, std::size_t player);

} // namespace eos::game::queries
