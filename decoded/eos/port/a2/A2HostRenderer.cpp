#include "A2HostInternal.hpp"

#include <algorithm>
#include <cstdint>

#include "../ports/Presenter.hpp"

namespace eos::a2 {

namespace {

constexpr std::size_t kTextColumns = 40;
constexpr std::size_t kTitleRow = 10;

std::size_t textOffset(std::size_t row, std::size_t column) {
  return (row & 7u) * 0x80u + (row >> 3u) * 0x28u + column;
}

void drawTitle(std::uint8_t *page, const std::string &title) {
  const auto length = std::min(title.size(), kTextColumns);
  const auto column = (kTextColumns - length) / 2;
  for (std::size_t i = 0; i < length; ++i) {
    auto character = static_cast<std::uint8_t>(title[i]);
    if (character >= 'a' && character <= 'z') {
      character = static_cast<std::uint8_t>(character - 'a' + 'A');
    }
    page[textOffset(kTitleRow, column + i)] =
        static_cast<std::uint8_t>(character | 0x80u);
  }
}

class A2Renderer final : public ports::Presenter {
 public:
  void present(const ports::SceneCommand &command) override {
    auto &host = A2HostState::instance();
    host.scene().apply(command);
    for (std::size_t pageIndex = 0; pageIndex < 2; ++pageIndex) {
      auto *page = host.mutableTextPage(pageIndex);
      std::fill(page, page + 0x0400, kApple2TextSpace);
      if (host.scene().scene == ports::Scene::kTitle && host.scene().title) {
        drawTitle(page, *host.scene().title);
      }
    }
  }
};

}  // namespace

void presentScene(const ports::SceneCommand &command) {
  static A2Renderer renderer;
  renderer.present(command);
}

}  // namespace eos::a2
