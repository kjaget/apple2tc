#include "A2HostInternal.hpp"

#include <apple2tc/a2host.h>
#include <apple2tc/apple2iodefs.h>

#include <algorithm>
#include <cstdint>

#include "../data/generated/assets.hpp"
#include "../ports/Presenter.hpp"

namespace eos::a2 {

namespace {

constexpr std::size_t kTextColumns = 40;
constexpr std::size_t kTitleRow = 10;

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

class A2Renderer final : public ports::Presenter {
 public:
  void present(const ports::SceneCommand &command) override {
    auto &host = A2HostState::instance();
    host.scene().apply(command);
    io_poke(A2_TXTSET, 0);
    for (std::size_t pageIndex = 0; pageIndex < 2; ++pageIndex) {
      auto *page = host.mutableTextPage(pageIndex);
      std::fill(page, page + 0x0400, kApple2TextSpace);
      if (host.scene().title) {
        drawText(page, kTitleRow, *host.scene().title);
      }
    }
  }
};

}  // namespace

void presentScene(const ports::SceneCommand &command) {
  static A2Renderer renderer;
  renderer.present(command);
}

void presentStartup(ui::ScreenId screen) {
  auto &host = A2HostState::instance();
  if (screen == ui::ScreenId::kBoot) {
    auto *page = host.mutableHiresPage(0);
    std::fill(page, page + 0x2000, 0xff);
    for (std::size_t row = 0; row < 64; ++row) {
      const auto y = row + 64;
      const auto destination =
          (y & 7u) * 0x400u + ((y >> 3u) & 7u) * 0x80u +
          (y >> 6u) * 0x28u + 4u;
      const auto source = (row & 7u) * 0x100u + (row >> 3u) * 32u;
      std::copy_n(data::kBootHires.bytes.begin() + source, 32,
                  page + destination);
    }
    io_poke(A2_LOWSCR, 0);
    io_poke(A2_MIXCLR, 0);
    io_poke(A2_HIRES, 0);
    io_poke(A2_TXTCLR, 0);
  } else if (screen == ui::ScreenId::kOpening) {
    std::copy(data::kTitleHires.bytes.begin(), data::kTitleHires.bytes.end(),
              host.mutableHiresPage(0));
    io_poke(A2_LOWSCR, 0);
    io_poke(A2_MIXCLR, 0);
    io_poke(A2_HIRES, 0);
    io_poke(A2_TXTCLR, 0);
  } else if (screen == ui::ScreenId::kDisplayMode) {
    for (std::size_t pageIndex = 0; pageIndex < 2; ++pageIndex) {
      auto *page = host.mutableTextPage(pageIndex);
      std::fill(page, page + 0x0400, kApple2TextSpace);
      drawText(page, 10, "COLOR OR BLACK AND WHITE?");
      drawText(page, 12, "PRESS C OR B");
    }
  }
}

}  // namespace eos::a2
