#pragma once

#include <cstdint>

namespace eos::model {

// A source of rule draws: each call is one EOS op 2F with the given ceiling.
class RandomSource {
 public:
  virtual ~RandomSource() = default;
  virtual std::uint32_t next(std::uint32_t ceiling, const char *label) = 0;
};

}  // namespace eos::model
