#include "../ui/StartupPresenter.hpp"

#include "Require.hpp"
#include <cstddef>
#include <string>
#include <variant>

namespace {

using eos::ports::Key;
using eos::ports::KeyEvent;
using eos::ui::DisplayMode;
using eos::ui::StartupFrameKind;
using eos::ui::StartupPresenter;
using eos::ui::StartupStage;

eos::ports::InputEvent key(Key value, unsigned char character = 0) {
  return KeyEvent{value, character};
}

void reachTitle(StartupPresenter& presenter, char display) {
  presenter.present();
  presenter.tick(0);
  for (std::size_t i = 0; i < 228; ++i) {
    presenter.present();
    presenter.tick(i);
  }
  presenter.present();
  presenter.input(key(Key::kCharacter, static_cast<unsigned char>(display)));
  EOS_REQUIRE(presenter.stage() == StartupStage::kTitleMenu);
}

void select(StartupPresenter& presenter, std::size_t item) {
  while (presenter.view().activeItem.value_or(0) > 0) {
    presenter.input(key(Key::kUp));
  }
  for (std::size_t i = 0; i < item; ++i) {
    presenter.input(key(Key::kDown));
  }
  presenter.input(key(Key::kReturn));
}

void configurePlayer(StartupPresenter& presenter, bool computer) {
  presenter.input(key(Key::kReturn));
  if (computer) {
    presenter.input(key(Key::kDown));
  }
  presenter.input(key(Key::kReturn));
}

}  // namespace

int main() {
  eos::game::Controller controller;
  StartupPresenter startup{controller};
  const auto first = startup.frame();
  EOS_REQUIRE(first.kind == StartupFrameKind::kLoResSplash);
  EOS_REQUIRE(first.pixels);
  EOS_REQUIRE(first.pixels->pixels == eos::data::kStartupAssets[0].payload.data);

  eos::ports::ImmediateClock immediate;
  eos::ports::NormalClock normal;
  StartupPresenter immediate_run{controller};
  StartupPresenter normal_run{controller};
  immediate_run.runOpening(immediate);
  normal_run.runOpening(normal);
  EOS_REQUIRE(immediate_run.stage() == normal_run.stage());
  EOS_REQUIRE(immediate_run.openingStep() == 228);

  for (char mode : {'B', 'C'}) {
    eos::game::Controller display_controller;
    StartupPresenter display{display_controller};
    const auto before = display_controller.game().mission();
    reachTitle(display, mode);
    EOS_REQUIRE(display_controller.game().mission() == before);
    EOS_REQUIRE(
        display.displayMode() == (mode == 'B' ? DisplayMode::kMonochrome : DisplayMode::kColor));
  }

  reachTitle(startup, 'C');
  select(startup, 0);
  EOS_REQUIRE(startup.view().selectableItems.size() == 8);
  select(startup, 6);
  startup.present();
  startup.tick(0);
  EOS_REQUIRE(startup.stage() == StartupStage::kPlayerSetup);
  EOS_REQUIRE(startup.view().selectableItems.size() == 4);

  select(startup, 0);
  EOS_REQUIRE(startup.view().selectableItems.size() == 2);
  startup.input(key(Key::kEscape));
  EOS_REQUIRE(startup.view().selectableItems.size() == 4);
  for (std::size_t player = 0; player < 4; ++player) {
    select(startup, player);
    configurePlayer(startup, player == 1 || player == 3);
  }
  EOS_REQUIRE(controller.game().mission() == 6);
  EOS_REQUIRE(controller.game().phase() == eos::game::Phase::kPlayerTurn);
  EOS_REQUIRE(controller.game().state().stations.size() == 4);
  EOS_REQUIRE(eos::state::validate(controller.game().state()) == eos::state::StateError::kNone);
  EOS_REQUIRE(startup.stage() == StartupStage::kMissionProfile);
  startup.present();
  startup.tick(10);
  startup.present();
  startup.tick(90);
  EOS_REQUIRE(startup.stage() == StartupStage::kPlayerTurn);
}
