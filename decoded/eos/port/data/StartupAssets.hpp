#pragma once

#include "generated/startup_assets.hpp"

#include <cstddef>
#include <cstdint>

namespace eos::data {

struct DecodedPixelView {
  const std::uint8_t* pixels;
  std::size_t width;
  std::size_t height;
};

struct DecodedRowView {
  const std::uint8_t* pixels;
  std::size_t width;
};

constexpr DecodedPixelView decoded_pixels(const std::uint8_t* pixels,
                                          std::size_t width,
                                          std::size_t height) noexcept {
  return {pixels, width, height};
}

constexpr DecodedRowView decoded_row(DecodedPixelView view,
                                     std::size_t row) noexcept {
  if (row >= view.height || view.pixels == nullptr) {
    return {nullptr, 0};
  }
  return {view.pixels + row * view.width, view.width};
}

}  // namespace eos::data
