#include "../ui/Application.hpp"

#include <cassert>
#include <type_traits>
#include <variant>

namespace {

using eos::ui::Application;
using eos::ui::DisplayMode;
using eos::ui::ScreenId;
using eos::ui::StartupStage;
using eos::ui::UiCommand;

eos::ports::InputEvent key(eos::ports::Key key,
                           std::uint8_t character = 0) {
  return eos::ports::KeyEvent{key, character};
}

bool hasGameCommand(const std::vector<UiCommand>& commands) {
  for (const auto& command : commands) {
    if (std::holds_alternative<eos::ui::GameUiCommand>(command)) {
      return true;
    }
  }
  return false;
}

void assertEquivalentViews(const eos::game::Game& game) {
  Application first{game};
  Application second{game};
  first.tick(0);
  second.tick(0);
  first.tick(3000);
  second.tick(3000);
  const std::vector<eos::ports::InputEvent> events{
      key(eos::ports::Key::kReturn),
      key(eos::ports::Key::kCharacter, 'C'),
      key(eos::ports::Key::kReturn),
      key(eos::ports::Key::kDown)};
  for (const auto& event : events) {
    first.input(event);
    second.input(event);
  }
  const auto firstView = first.view();
  const auto secondView = second.view();
  assert(firstView.screen == secondView.screen);
  assert(firstView.displayMode == secondView.displayMode);
  assert(firstView.title == secondView.title);
  assert(firstView.textRows == secondView.textRows);
  assert(firstView.selectableItems.size() == secondView.selectableItems.size());
  assert(firstView.activeItem == secondView.activeItem);
  assert(firstView.gameStateSummary == secondView.gameStateSummary);
}

}  // namespace

int main() {
  static_assert(std::is_same_v<eos::ui::Clock, std::uint64_t>);
  eos::game::Game game;

  const auto& routes = eos::ui::startupRoutes();
  assert(routes.size() == 19);
  for (const auto& route : routes) {
    assert(!route.id.empty());
    assert(!route.label.empty());
    assert(route.blocked == (route.to == ScreenId::kBlocked));
  }

  assertEquivalentViews(game);
  Application app{game};
  assert(app.stage() == StartupStage::kBoot);
  app.tick(0);
  app.tick(3000);
  assert(app.stage() == StartupStage::kOpening);
  app.input(key(eos::ports::Key::kReturn));
  assert(app.stage() == StartupStage::kDisplayMode);
  app.input(key(eos::ports::Key::kCharacter, 'C'));
  assert(app.displayMode() == DisplayMode::kColor);
  assert(app.stage() == StartupStage::kTitleMenu);
  assert(app.input(key(eos::ports::Key::kReturn)).size() == 2);
  assert(app.stage() == StartupStage::kMissionChoice);

  app.input(key(eos::ports::Key::kDown));
  app.input(key(eos::ports::Key::kReturn));
  assert(app.stage() == StartupStage::kMissionLoading);
  app.tick(10);
  assert(app.stage() == StartupStage::kMissionProfile);
  app.tick(89);
  assert(app.stage() == StartupStage::kMissionProfile);
  app.tick(90);
  assert(app.stage() == StartupStage::kPlayerSetup);

  Application blockedOldGame{game};
  blockedOldGame.tick(0);
  blockedOldGame.tick(3000);
  blockedOldGame.input(key(eos::ports::Key::kReturn));
  blockedOldGame.input(key(eos::ports::Key::kCharacter, 'B'));
  blockedOldGame.input(key(eos::ports::Key::kDown));
  const auto oldGame = blockedOldGame.input(key(eos::ports::Key::kReturn));
  assert(!hasGameCommand(oldGame));
  assert(std::holds_alternative<eos::ui::UiEvent>(oldGame.front()));

  Application blockedMission{game};
  blockedMission.tick(0);
  blockedMission.tick(3000);
  blockedMission.input(key(eos::ports::Key::kReturn));
  blockedMission.input(key(eos::ports::Key::kCharacter, 'B'));
  blockedMission.input(key(eos::ports::Key::kReturn));
  for (int i = 0; i < 7; ++i) {
    blockedMission.input(key(eos::ports::Key::kDown));
  }
  const auto diskRoute = blockedMission.input(key(eos::ports::Key::kReturn));
  assert(!hasGameCommand(diskRoute));
  assert(std::holds_alternative<eos::ui::UiEvent>(diskRoute.front()));

  Application missionZero{game};
  missionZero.tick(0);
  missionZero.tick(3000);
  missionZero.input(key(eos::ports::Key::kReturn));
  missionZero.input(key(eos::ports::Key::kCharacter, 'B'));
  missionZero.input(key(eos::ports::Key::kReturn));
  const auto missionRoute = missionZero.input(key(eos::ports::Key::kReturn));
  assert(hasGameCommand(missionRoute));
  assert(missionZero.stage() == StartupStage::kMissionLoading);

  Application players{game};
  players.tick(0);
  players.tick(3000);
  players.input(key(eos::ports::Key::kReturn));
  players.input(key(eos::ports::Key::kCharacter, 'B'));
  players.input(key(eos::ports::Key::kReturn));
  players.input(key(eos::ports::Key::kReturn));
  players.tick(1);
  players.tick(81);
  assert(players.stage() == StartupStage::kPlayerSetup);
  players.input(key(eos::ports::Key::kReturn));
  players.input(key(eos::ports::Key::kCharacter, 'A'));
  players.input(key(eos::ports::Key::kDown));
  const auto configure = players.input(key(eos::ports::Key::kReturn));
  assert(hasGameCommand(configure));

  return 0;
}
