#pragma once

// The random source of the Expert computer player's own measurements, and of the balance tool's
// games.

#include <cstdint>
#include <vector>

#include "../../../model/RandomSource.hpp"

namespace eos::game::opponents::expert {

// A modern generator with one stream per draw label and quarter. A change that makes one
// rule draw more or fewer numbers leaves every other rule's luck as it was, so two runs with
// the same seed differ only by the change under test.
class StreamRandom final : public model::RandomSource {
public:
  explicit StreamRandom(std::uint64_t seed) : seed_(seed) {}
  void startQuarter(unsigned quarter);
  std::uint32_t next(std::uint32_t ceiling, const char *label) override;

private:
  struct Stream {
    std::uint64_t label{};
    std::uint64_t counter{};
  };
  std::uint64_t seed_{};
  std::uint64_t quarter_{};
  std::vector<Stream> streams_;
};

[[nodiscard]] std::uint64_t mix(std::uint64_t value) noexcept;

} // namespace eos::game::opponents::expert
