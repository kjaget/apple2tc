#include "A2HostInternal.hpp"

#include <apple2tc/a2host.h>
#include <apple2tc/apple2iodefs.h>

#include <algorithm>
#include <cstdint>

#include "../data/generated/assets.hpp"

namespace eos::a2 {

namespace {

constexpr std::size_t kTextColumns = 40;
constexpr std::size_t kTextRows = 24;

// Layout of the text page.  scenes-start.md puts the menus of the start, turn
// and Tools screens in the right panel (x 198-274: columns 28-39; heading at
// y 20, entries from y 31 in 9-pixel steps, so one text row each) and a
// gameplay title in the top bar (x 128, y 2: row 0, column 18).  Everything
// the notes do not place (view text rows, the rejection line, the summary) is a
// plain left-aligned list in the left panel (x 8-188: columns 1-26) or in a
// full-width line at the foot of the page.
constexpr std::size_t kPanelColumn = 28;
constexpr std::size_t kPanelWidth = kTextColumns - kPanelColumn;
constexpr std::size_t kHeadingRow = 2;
constexpr std::size_t kFirstItemRow = 4;
constexpr std::size_t kTopBarColumn = 18;
constexpr std::size_t kLeftColumn = 1;
constexpr std::size_t kLeftWidth = 26;
constexpr std::size_t kFirstTextRow = 2;
constexpr std::size_t kRejectionRow = kTextRows - 2;
constexpr std::size_t kSummaryRow = kTextRows - 1;
constexpr std::size_t kFootWidth = kTextColumns - 2;

std::size_t textOffset(std::size_t row, std::size_t column) {
  return (row & 7u) * 0x80u + (row >> 3u) * 0x28u + column;
}

// The Apple II character code of `c`: upper case only; normal text sets bit 7,
// inverse text is the code in $00-$3F.
std::uint8_t characterCode(char c, bool inverse) {
  auto character = static_cast<std::uint8_t>(c);
  if (character >= 'a' && character <= 'z') {
    character = static_cast<std::uint8_t>(character - 'a' + 'A');
  }
  if (character < 0x20 || character > 0x5f) {
    character = '?';
  }
  return inverse ? static_cast<std::uint8_t>(character & 0x3fu)
                 : static_cast<std::uint8_t>(character | 0x80u);
}

// Draws `text` at (row, column), cut to `width`; an inverse item fills the
// whole width.
void drawText(
    std::uint8_t *page,
    std::size_t row,
    std::size_t column,
    std::size_t width,
    const std::string &text,
    bool inverse = false) {
  const auto length = std::min(text.size(), width);
  for (std::size_t i = 0; i < width; ++i) {
    if (i < length) {
      page[textOffset(row, column + i)] = characterCode(text[i], inverse);
    } else if (inverse) {
      page[textOffset(row, column + i)] = characterCode(' ', true);
    }
  }
}

void showText() {
  io_poke(A2_LOWSCR, 0);
  io_poke(A2_LORES, 0);
  io_poke(A2_TXTSET, 0);
}

void showHires() {
  io_poke(A2_LOWSCR, 0);
  io_poke(A2_MIXCLR, 0);
  io_poke(A2_HIRES, 0);
  io_poke(A2_TXTCLR, 0);
}

void drawView(std::uint8_t *page, const ports::ScreenView &view) {
  if (!view.title.empty()) {
    if (view.title.size() <= kPanelWidth) {
      drawText(page, kHeadingRow, kPanelColumn, kPanelWidth, view.title);
    } else {
      drawText(page, 0, kTopBarColumn, kTextColumns - kTopBarColumn, view.title);
    }
  }
  for (std::size_t i = 0; i < view.textRows.size() && kFirstTextRow + i < kRejectionRow; ++i) {
    drawText(page, kFirstTextRow + i, kLeftColumn, kLeftWidth, view.textRows[i]);
  }
  // A list longer than the panel scrolls so that the active item stays shown.
  const auto visible = kRejectionRow - kFirstItemRow;
  const auto active = view.activeItem.value_or(0);
  const auto first = active >= visible ? active - visible + 1 : 0;
  for (std::size_t i = first; i < view.selectableItems.size() && i - first < visible; ++i) {
    drawText(
        page,
        kFirstItemRow + (i - first),
        kPanelColumn,
        kPanelWidth,
        view.selectableItems[i].label,
        view.activeItem && *view.activeItem == i);
  }
  if (view.rejection) {
    drawText(page, kRejectionRow, kLeftColumn, kFootWidth, "REJECTED " + *view.rejection);
  }
  if (view.gameStateSummary) {
    drawText(page, kSummaryRow, kLeftColumn, kFootWidth, *view.gameStateSummary);
  }
}

}  // namespace

void A2Presenter::present(const ports::ScreenView &view) {
  last_ = view;
  for (auto &page : pages_.text) {
    std::fill(page.begin(), page.end(), kApple2TextSpace);
  }
  // Monochrome or colour only selects how the hi-res page is rendered, which
  // is the front end's choice (--hgr-mode); the bytes drawn are the same.
  if (!view.picture) {
    drawView(pages_.text[0].data(), view);
    showText();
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
