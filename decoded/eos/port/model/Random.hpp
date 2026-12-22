#pragma once

#include "RandomSource.hpp"
#include "Rng.hpp"

namespace eos::model {

class Random final : public RandomSource {
public:
  Random() : state_(kInitialRngState) {}
  explicit Random(RngState state) : state_(state) {}

  [[nodiscard]] std::uint32_t draw(std::uint32_t ceiling) {
    return Rng::step(state_, ceiling);
  }
  std::uint32_t next(std::uint32_t ceiling, const char * /*label*/) override {
    return draw(ceiling);
  }
  [[nodiscard]] const RngState &state() const noexcept { return state_; }
  void restore(RngState state) noexcept { state_ = state; }

 private:
  RngState state_;
};

}  // namespace eos::model
