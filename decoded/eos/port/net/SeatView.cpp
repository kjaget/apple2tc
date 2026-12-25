#include "SeatView.hpp"

#include <algorithm>
#include <iterator>

#include "../model/Random.hpp"

namespace eos::net {

namespace {

constexpr std::uint32_t kHiddenGrowthFactor = 10000;

} // namespace

state::GameState seatView(const state::GameState &state, std::size_t seat) {
  state::GameState view = state;
  view.play.seed = 0;
  view.random = model::Random{};
  view.play.growth_random = 0;
  for (auto &technology : view.technologies)
    technology.growth_factor = kHiddenGrowthFactor;
  view.play.experts = {};
  for (auto &vehicle : view.vehicles) {
    auto &loads = vehicle.loads;
    loads.erase(
        std::remove_if(
            loads.begin(), loads.end(), [seat](const auto &load) { return load.player != seat; }),
        loads.end());
  }
  // The gifts that the seat gives or receives. One more kind is kept: when a gift of the seat did
  // not arrive, the screens say whether another gift helped its receiver more
  // (queries::lastGifts), so the gifts of that kind that did arrive there stay too.
  const auto shown = [&state, seat](const state::GiftResult &gift) {
    if (gift.giver == seat || gift.recipient == seat)
      return true;
    return gift.arrived &&
        std::any_of(state.gift_results.begin(), state.gift_results.end(), [&](const auto &own) {
             return own.giver == seat && !own.arrived && own.kind == gift.kind &&
                 own.recipient == gift.recipient;
           });
  };
  view.gift_results.clear();
  std::copy_if(
      state.gift_results.begin(),
      state.gift_results.end(),
      std::back_inserter(view.gift_results),
      shown);
  return view;
}

std::uint32_t crc32(const Bytes &data) noexcept {
  std::uint32_t crc = 0xFFFFFFFFU;
  for (const std::uint8_t byte : data) {
    crc ^= byte;
    for (int bit = 0; bit < 8; ++bit)
      crc = (crc >> 1U) ^ (0xEDB88320U & (0U - (crc & 1U)));
  }
  return ~crc;
}

} // namespace eos::net
