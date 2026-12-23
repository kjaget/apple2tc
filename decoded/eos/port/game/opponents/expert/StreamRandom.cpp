#include "StreamRandom.hpp"

#include <algorithm>

namespace eos::game::opponents::expert {

// splitmix64's output function.
std::uint64_t mix(std::uint64_t value) noexcept {
  value += 0x9E3779B97F4A7C15ULL;
  value = (value ^ (value >> 30U)) * 0xBF58476D1CE4E5B9ULL;
  value = (value ^ (value >> 27U)) * 0x94D049BB133111EBULL;
  return value ^ (value >> 31U);
}

void StreamRandom::startQuarter(unsigned quarter) {
  quarter_ = quarter;
  for (auto &stream : streams_)
    stream.counter = 0;
}

std::uint32_t StreamRandom::next(std::uint32_t ceiling, const char *label) {
  std::uint64_t name = 1469598103934665603ULL; // FNV-1a
  for (const char *c = label; *c != 0; ++c)
    name = (name ^ static_cast<unsigned char>(*c)) * 1099511628211ULL;
  auto stream = std::find_if(
      streams_.begin(), streams_.end(), [&](const auto &s) { return s.label == name; });
  if (stream == streams_.end())
    stream = streams_.insert(streams_.end(), {name, 0});
  const auto value = mix(mix(mix(seed_ ^ name) + quarter_) + stream->counter++);
  return static_cast<std::uint32_t>(((value >> 32U) * ceiling) >> 32U);
}

} // namespace eos::game::opponents::expert
