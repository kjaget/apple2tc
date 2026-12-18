#include "A2HostInternal.hpp"

#include <algorithm>
#include <array>
#include <cstdint>

#include <apple2tc/a2io.h>

#include "../ports/Presenter.hpp"

namespace eos::a2 {

class A2Renderer final : public ports::Presenter {
 public:
  A2Renderer() = default;

  void present(const ports::SceneCommand &command) override {
    applySceneCommand(command);
    ++presentations_;
  }

  void invalidate() {
    auto &host = A2HostState::instance();
    std::fill(host.mutableTextPage(0), host.mutableTextPage(0) + 0x0400,
              std::uint8_t{});
    std::fill(host.mutableTextPage(1), host.mutableTextPage(1) + 0x0400,
              std::uint8_t{});
    std::fill(host.mutableHiresPage(0), host.mutableHiresPage(0) + 0x2000,
              std::uint8_t{});
    std::fill(host.mutableHiresPage(1), host.mutableHiresPage(1) + 0x2000,
              std::uint8_t{});
  }

  [[nodiscard]] a2_screen rasterize(const std::uint64_t milliseconds) const {
    a2_screen screen{};
    apple2_render_hgr_screen(
        A2HostState::instance().hiresPage(0),
        A2HostState::instance().textPage(0), &screen, milliseconds, false,
        false);
    return screen;
  }

  [[nodiscard]] unsigned presentations() const noexcept {
    return presentations_;
  }

 private:
  unsigned presentations_{};
};

}  // namespace eos::a2
