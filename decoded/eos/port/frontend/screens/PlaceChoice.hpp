#pragma once

#include <cstddef>
#include <functional>
#include <string>
#include <vector>

#include "../skin/Scene.hpp"

// The choice of a place for a station: the worlds in a row, and the places of the chosen one.
namespace eos::frontend {

// A place that can be chosen, or why it cannot.
struct PlaceOption {
  std::size_t planet{}, body{};
  std::string name;
  bool allowed{};
  std::string reason;
};

// How high it is in px, with or without a line about the place at its foot.
constexpr float placesHigh(bool told) {
  return 8 + 88 + 8 + 69 + (told ? 32 : 8);
}

// `mark`: what stands at the upper corner of a world.
void placeChoice(
    const std::vector<PlaceOption> &options,
    const std::vector<std::string> &planets,
    std::size_t &planet,
    std::size_t &body,
    const skin::Box &box,
    const std::function<std::string(std::size_t)> &mark = {});

} // namespace eos::frontend
