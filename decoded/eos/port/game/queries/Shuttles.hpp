#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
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
  // Tons the asking player can still load (activities::freeTons).
  std::size_t freeTons{};
  // Tons loaded by the asking player.
  std::size_t ownCargo{};
  // Shuttles rule on and the launch quarter not yet reached: the same test
  // kLoadMission applies.
  bool loadable{};
};

[[nodiscard]] std::vector<Flight> flights(const Game &game, std::size_t player);

// What lies in the cargo bay of a flight, as the player sees it, from the front to the back.
struct Cargo {
  std::optional<std::size_t> module; // none: freight of somebody outside the game
  std::size_t tons{};
  std::size_t owner{}; // a player
};
struct Hold {
  std::size_t tons{}; // of the whole bay
  std::vector<Cargo> cargo;
  std::string outside; // who else has taken the whole flight: "NASA"
  unsigned quartersToLaunch{}; // 1: at the end of this quarter
};
// `flight` is Flight::index. When all players move at the same time each has the bay for itself.
[[nodiscard]] Hold hold(const Game &game, std::size_t flight, std::size_t player);

// The player has already had this quarter's first look at the flights (Game::openShuttles).
[[nodiscard]] bool shuttlesOpened(const Game &game, std::size_t player);

struct ReadyStock {
  std::size_t module{};
  std::uint16_t count{};
};

// Module types with ready stock > 0 ($F0C8 + 2m, "Ready on shuttles").
[[nodiscard]] std::vector<ReadyStock> readyStock(const Game &game, std::size_t player);

} // namespace eos::game::queries
