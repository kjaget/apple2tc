#include "../ui/Application.hpp"

#include <type_traits>
#include <variant>
#include "Require.hpp"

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
  EOS_REQUIRE(firstView.screen == secondView.screen);
  EOS_REQUIRE(firstView.displayMode == secondView.displayMode);
  EOS_REQUIRE(firstView.title == secondView.title);
  EOS_REQUIRE(firstView.textRows == secondView.textRows);
  EOS_REQUIRE(firstView.selectableItems.size() == secondView.selectableItems.size());
  EOS_REQUIRE(firstView.activeItem == secondView.activeItem);
  EOS_REQUIRE(firstView.gameStateSummary == secondView.gameStateSummary);
}

}  // namespace

int main() {
  static_assert(std::is_same_v<eos::ui::Clock, std::uint64_t>);
  eos::game::Game game;

  const auto& routes = eos::ui::startupRoutes();
  EOS_REQUIRE(routes.size() == 19);
  for (const auto& route : routes) {
    EOS_REQUIRE(!route.id.empty());
    EOS_REQUIRE(!route.label.empty());
    EOS_REQUIRE(route.blocked == (route.to == ScreenId::kBlocked));
  }

  assertEquivalentViews(game);
  Application app{game};
  EOS_REQUIRE(app.stage() == StartupStage::kBoot);
  app.tick(0);
  app.tick(3000);
  EOS_REQUIRE(app.stage() == StartupStage::kOpening);
  app.input(key(eos::ports::Key::kReturn));
  EOS_REQUIRE(app.stage() == StartupStage::kDisplayMode);
  app.input(key(eos::ports::Key::kCharacter, 'C'));
  EOS_REQUIRE(app.displayMode() == DisplayMode::kColor);
  EOS_REQUIRE(app.stage() == StartupStage::kTitleMenu);
  EOS_REQUIRE(app.input(key(eos::ports::Key::kReturn)).size() == 2);
  EOS_REQUIRE(app.stage() == StartupStage::kMissionChoice);

  app.input(key(eos::ports::Key::kDown));
  app.input(key(eos::ports::Key::kReturn));
  EOS_REQUIRE(app.stage() == StartupStage::kMissionLoading);
  app.tick(10);
  EOS_REQUIRE(app.stage() == StartupStage::kMissionProfile);
  app.tick(89);
  EOS_REQUIRE(app.stage() == StartupStage::kMissionProfile);
  app.tick(90);
  EOS_REQUIRE(app.stage() == StartupStage::kPlayerSetup);

  Application blockedOldGame{game};
  blockedOldGame.tick(0);
  blockedOldGame.tick(3000);
  blockedOldGame.input(key(eos::ports::Key::kReturn));
  blockedOldGame.input(key(eos::ports::Key::kCharacter, 'B'));
  blockedOldGame.input(key(eos::ports::Key::kDown));
  const auto oldGame = blockedOldGame.input(key(eos::ports::Key::kReturn));
  EOS_REQUIRE(!hasGameCommand(oldGame));
  EOS_REQUIRE(std::holds_alternative<eos::ui::UiEvent>(oldGame.front()));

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
  EOS_REQUIRE(!hasGameCommand(diskRoute));
  EOS_REQUIRE(std::holds_alternative<eos::ui::UiEvent>(diskRoute.front()));

  Application missionZero{game};
  missionZero.tick(0);
  missionZero.tick(3000);
  missionZero.input(key(eos::ports::Key::kReturn));
  missionZero.input(key(eos::ports::Key::kCharacter, 'B'));
  missionZero.input(key(eos::ports::Key::kReturn));
  const auto missionRoute = missionZero.input(key(eos::ports::Key::kReturn));
  EOS_REQUIRE(hasGameCommand(missionRoute));
  EOS_REQUIRE(missionZero.stage() == StartupStage::kMissionLoading);

  Application players{game};
  players.tick(0);
  players.tick(3000);
  players.input(key(eos::ports::Key::kReturn));
  players.input(key(eos::ports::Key::kCharacter, 'B'));
  players.input(key(eos::ports::Key::kReturn));
  players.input(key(eos::ports::Key::kReturn));
  players.tick(1);
  players.tick(81);
  EOS_REQUIRE(players.stage() == StartupStage::kPlayerSetup);
  players.input(key(eos::ports::Key::kReturn));
  players.input(key(eos::ports::Key::kCharacter, 'A'));
  players.input(key(eos::ports::Key::kDown));
  const auto configure = players.input(key(eos::ports::Key::kReturn));
  EOS_REQUIRE(hasGameCommand(configure));

  return 0;
}
