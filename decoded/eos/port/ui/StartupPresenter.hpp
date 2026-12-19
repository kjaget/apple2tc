#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../data/StartupAssets.hpp"
#include "../game/Controller.hpp"
#include "../ports/Clock.hpp"
#include "../ports/Input.hpp"
#include "Application.hpp"

namespace eos::ui {

enum class StartupFrameKind {
  kLoResSplash,
  kOpening,
  kTextClear,
  kScreen,
};

struct StartupFrame {
  StartupFrameKind kind{StartupFrameKind::kLoResSplash};
  std::optional<data::DecodedPixelView> pixels;
  std::size_t openingStep{};
  std::optional<ScreenView> view;
};

// Host-independent startup presentation.  frame()/present() expose semantic
// frames; only the A2 adapter is responsible for copying them into host video.
class StartupPresenter {
 public:
  explicit StartupPresenter(game::Controller& controller);

  [[nodiscard]] StartupFrame frame() const;
  [[nodiscard]] StartupStage stage() const noexcept { return stage_; }
  [[nodiscard]] ScreenId screen() const noexcept { return screen_; }
  [[nodiscard]] DisplayMode displayMode() const noexcept {
    return display_mode_;
  }
  [[nodiscard]] std::size_t openingStep() const noexcept {
    return opening_step_;
  }

  // Marks the current frame as having been presented to the adapter.
  void present();
  void tick(Clock now);
  void runOpening(ports::Clock& clock);
  [[nodiscard]] std::vector<UiCommand> input(const ports::InputEvent& event);
  [[nodiscard]] ScreenView view() const;

 private:
  void setScreen(ScreenId screen);
  void setStage(StartupStage stage);
  [[nodiscard]] std::vector<UiCommand> acceptItem(std::size_t item);
  [[nodiscard]] static std::vector<UiCommand> reject(
      RejectionReason reason, const std::string& route);
  void clampSelection() noexcept;
  [[nodiscard]] std::vector<MenuItem> menuItems() const;

  game::Controller& controller_;
  StartupStage stage_{StartupStage::kBoot};
  ScreenId screen_{ScreenId::kBoot};
  DisplayMode display_mode_{DisplayMode::kUnselected};
  std::size_t opening_step_{};
  std::optional<std::size_t> active_item_{};
  std::optional<std::size_t> editing_player_{};
  game::PlayerKind pending_type_{game::PlayerKind::kHuman};
  std::string pending_name_;
  Clock profile_started_{};
  bool current_presented_{false};
  bool profile_started_valid_{false};
};

}  // namespace eos::ui
