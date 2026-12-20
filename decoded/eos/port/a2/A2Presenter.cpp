#include "A2HostInternal.hpp"

#include <apple2tc/a2host.h>
#include <apple2tc/apple2iodefs.h>

#include <algorithm>
#include <cstdint>

#include "../data/generated/assets.hpp"

namespace eos::a2 {

namespace {

constexpr std::size_t kTextColumns = 40;
constexpr std::size_t kFirstTextRow = 10;
constexpr std::size_t kTextRowStep = 2;

std::size_t textOffset(std::size_t row, std::size_t column) {
  return (row & 7u) * 0x80u + (row >> 3u) * 0x28u + column;
}

void drawText(std::uint8_t *page, std::size_t row, const std::string &title) {
  const auto length = std::min(title.size(), kTextColumns);
  const auto column = (kTextColumns - length) / 2;
  for (std::size_t i = 0; i < length; ++i) {
    auto character = static_cast<std::uint8_t>(title[i]);
    if (character >= 'a' && character <= 'z') {
      character = static_cast<std::uint8_t>(character - 'a' + 'A');
    }
    page[textOffset(row, column + i)] =
        static_cast<std::uint8_t>(character | 0x80u);
  }
}

void showHires() {
  io_poke(A2_LOWSCR, 0);
  io_poke(A2_MIXCLR, 0);
  io_poke(A2_HIRES, 0);
  io_poke(A2_TXTCLR, 0);
}

}  // namespace

void A2Presenter::present(const ports::ScreenView &view) {
  last_ = view;
  io_poke(A2_TXTSET, 0);
  for (auto &page : pages_.text) {
    std::fill(page.begin(), page.end(), kApple2TextSpace);
    if (view.textRows.empty()) {
      drawText(page.data(), kFirstTextRow, view.title);
    } else {
      for (std::size_t i = 0; i < view.textRows.size(); ++i) {
        drawText(page.data(), kFirstTextRow + i * kTextRowStep,
                 view.textRows[i]);
      }
    }
  }
  if (!view.picture) {
    return;
  }
  auto &hires = pages_.hires[0];
  if (*view.picture == ports::PictureId::kBootSplash) {
    std::fill(hires.begin(), hires.end(), 0xff);
    for (std::size_t row = 0; row < 64; ++row) {
      const auto y = row + 64;
      const auto destination =
          (y & 7u) * 0x400u + ((y >> 3u) & 7u) * 0x80u +
          (y >> 6u) * 0x28u + 4u;
      const auto source = (row & 7u) * 0x100u + (row >> 3u) * 32u;
      std::copy_n(data::kBootHires.bytes.begin() + source, 32,
                  hires.begin() + destination);
    }
  } else {
    std::copy(data::kTitleHires.bytes.begin(), data::kTitleHires.bytes.end(),
              hires.begin());
  }
  showHires();
}

}  // namespace eos::a2
