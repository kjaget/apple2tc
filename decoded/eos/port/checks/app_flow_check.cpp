#include <chrono>
#include <cstdint>
#include <memory>
#include <type_traits>
#include <variant>

#include "../app/Session.hpp"
#include "Require.hpp"

namespace {

using eos::ports::Key;
using eos::ui::Application;
using eos::ui::DisplayMode;
using eos::ui::GameplayScreen;
using eos::ui::ScreenId;
using eos::ui::StartupStage;
using eos::ui::UiCommand;

eos::ports::InputEvent key(Key key, std::uint8_t character = 0) {
  return eos::ports::KeyEvent{key, character};
}

// A session over in-memory ports, driven the way a host drives it.
struct Host {
  eos::ports::RecordingPresenter presenter;
  eos::ports::NoAudio audio;
  eos::ports::MemorySaveStorage storage;
  eos::app::Session session{{presenter, audio, storage}};

  Host() {
    session.reset();
  }
  void at(std::uint64_t ms) {
    session.tick(std::chrono::milliseconds(ms));
  }
  void press(Key k, std::uint8_t character = 0) {
    session.input(key(k, character));
  }
  [[nodiscard]] const Application &app() const {
    return session.application();
  }
  [[nodiscard]] const eos::game::Game &game() const {
    return session.controller().game();
  }
  // Boot to the title menu with the given display letter.
  void reachTitle(char display) {
    at(0);
    at(3000);
    press(Key::kReturn);
    press(Key::kCharacter, static_cast<std::uint8_t>(display));
  }
  void pickMission(std::size_t mission) {
    for (std::size_t i = 0; i < mission; ++i) {
      press(Key::kDown);
    }
    press(Key::kReturn);
  }
  // Mission choice to the player setup screen (loading, then the profile hold).
  void reachSetup(std::size_t mission) {
    pickMission(mission);
    at(1);
    at(81);
  }
};

bool hasGameCommand(const std::vector<UiCommand> &commands) {
  for (const auto &command : commands) {
    if (std::holds_alternative<eos::ui::GameUiCommand>(command)) {
      return true;
    }
  }
  return false;
}

eos::game::NewGame playableRequest() {
  eos::game::NewGame request;
  request.mission = 0;
  request.rng_seed = 0x19827364u;
  const char *names[] = {"ONE", "TWO", "THREE", "FOUR"};
  for (std::size_t i = 0; i < 4; ++i) {
    request.players[i].name = names[i];
  }
  return request;
}

void requireEquivalentViews() {
  Host first;
  Host second;
  for (Host *host : {&first, &second}) {
    host->at(0);
    host->at(3000);
    host->press(Key::kReturn);
    host->press(Key::kCharacter, 'C');
    host->press(Key::kReturn);
    host->press(Key::kDown);
  }
  const auto a = first.app().view();
  const auto b = second.app().view();
  EOS_REQUIRE(a.screen == b.screen);
  EOS_REQUIRE(a.displayMode == b.displayMode);
  EOS_REQUIRE(a.title == b.title);
  EOS_REQUIRE(a.textRows == b.textRows);
  EOS_REQUIRE(a.selectableItems.size() == b.selectableItems.size());
  EOS_REQUIRE(a.activeItem == b.activeItem);
  EOS_REQUIRE(a.gameStateSummary == b.gameStateSummary);
  // The presenter saw every change a host would draw.
  EOS_REQUIRE(!first.presenter.views().empty());
  EOS_REQUIRE(first.presenter.views().back().screen == a.screen);
}

void requireRoutes() {
  const auto &routes = eos::ui::startupRoutes();
  EOS_REQUIRE(routes.size() == 19);
  std::size_t blocked = 0;
  for (const auto &route : routes) {
    EOS_REQUIRE(!route.id.empty());
    EOS_REQUIRE(!route.label.empty());
    EOS_REQUIRE(route.blocked == (route.to == ScreenId::kBlocked));
    blocked += route.blocked;
  }
  EOS_REQUIRE(blocked == 1);
  EOS_REQUIRE(Application::routeCount().routes >= 12);
}

void requireStartupFlow() {
  Host host;
  EOS_REQUIRE(host.app().stage() == StartupStage::kBoot);
  host.at(0);
  host.at(3000);
  EOS_REQUIRE(host.app().stage() == StartupStage::kOpening);
  host.press(Key::kReturn);
  EOS_REQUIRE(host.app().stage() == StartupStage::kDisplayMode);
  host.press(Key::kCharacter, 'C');
  EOS_REQUIRE(host.app().displayMode() == DisplayMode::kColor);
  EOS_REQUIRE(host.app().stage() == StartupStage::kTitleMenu);
  host.press(Key::kReturn);
  EOS_REQUIRE(host.app().stage() == StartupStage::kMissionChoice);
  EOS_REQUIRE(host.game().phase() == eos::game::Phase::kMissionChoice);

  host.press(Key::kDown);
  host.press(Key::kReturn);
  EOS_REQUIRE(host.app().stage() == StartupStage::kMissionLoading);
  EOS_REQUIRE(host.game().mission() == 1);
  host.at(10);
  EOS_REQUIRE(host.app().stage() == StartupStage::kMissionProfile);
  host.at(89);
  EOS_REQUIRE(host.app().stage() == StartupStage::kMissionProfile);
  host.at(90);
  EOS_REQUIRE(host.app().stage() == StartupStage::kPlayerSetup);
}

// Old Game is listed only when a save exists, and the list the player sees is
// the list navigation and selection use.
void requireOldGameMenu() {
  Host none;
  none.reachTitle('B');
  EOS_REQUIRE(none.app().view().selectableItems.size() == 1);
  none.press(Key::kDown);
  EOS_REQUIRE(none.app().activeItem() == 0);
  EOS_REQUIRE(none.app().view().activeItem == 0);
  none.press(Key::kReturn);
  EOS_REQUIRE(none.app().stage() == StartupStage::kMissionChoice);
  EOS_REQUIRE(!none.app().view().rejection.has_value());

  Host saver;
  EOS_REQUIRE(saver.session.mutableController().newGame(playableRequest()));
  saver.session.mutableApplication().syncFromGame();
  EOS_REQUIRE(saver.session.save());
  eos::ports::StateBlob blob;
  EOS_REQUIRE(saver.storage.read(blob).ok);

  Host saved;
  EOS_REQUIRE(saved.storage.write(blob).ok);
  saved.session.reset();
  saved.reachTitle('B');
  const auto view = saved.app().view();
  EOS_REQUIRE(view.selectableItems.size() == 2);
  EOS_REQUIRE(view.selectableItems[1].selectable);
  saved.press(Key::kDown);
  EOS_REQUIRE(saved.app().activeItem() == 1);
  saved.press(Key::kReturn);
  EOS_REQUIRE(saved.game().phase() == eos::game::Phase::kPlayerTurn);
  EOS_REQUIRE(saved.session.controller().save().blob == blob);
  EOS_REQUIRE(saved.app().stage() == StartupStage::kPlayerTurn);
  EOS_REQUIRE(saved.app().view().title == "Players");
}

void requireBlockedMission() {
  Host host;
  host.reachTitle('B');
  host.press(Key::kReturn);
  for (int i = 0; i < 7; ++i) {
    host.press(Key::kDown);
  }
  host.press(Key::kReturn);
  EOS_REQUIRE(host.game().phase() == eos::game::Phase::kMissionChoice);
  const auto view = host.app().view();
  EOS_REQUIRE(!view.selectableItems[7].selectable);
  EOS_REQUIRE(view.rejection.has_value());
  bool known = false;
  for (const auto &route : eos::ui::startupRoutes()) {
    known = known || (route.blocked && route.id == *view.rejection);
  }
  EOS_REQUIRE(known);

  // The same through Application: a rejection event and no game command.
  eos::game::Game game;
  Application app{game};
  (void)app.tick(0);
  (void)app.tick(3000);
  (void)app.input(key(Key::kReturn));
  (void)app.input(key(Key::kCharacter, 'B'));
  (void)app.input(key(Key::kReturn));
  for (int i = 0; i < 7; ++i) {
    (void)app.input(key(Key::kDown));
  }
  const auto commands = app.input(key(Key::kReturn));
  EOS_REQUIRE(!hasGameCommand(commands));
  EOS_REQUIRE(std::holds_alternative<eos::ui::UiEvent>(commands.front()));
}

void requirePlayerSetup() {
  Host host;
  host.reachTitle('B');
  host.press(Key::kReturn);
  host.reachSetup(0);
  EOS_REQUIRE(host.app().stage() == StartupStage::kPlayerSetup);
  EOS_REQUIRE(host.game().mission() == 0);

  host.press(Key::kReturn);
  EOS_REQUIRE(host.app().screen() == ScreenId::kPlayerType);
  host.press(Key::kCharacter, 'A');
  host.press(Key::kDown);
  host.press(Key::kReturn);
  EOS_REQUIRE(host.game().playerSetups()[0].name == "Player 1A");
  EOS_REQUIRE(host.game().playerSetups()[0].kind == eos::game::PlayerKind::kComputer);
  EOS_REQUIRE(host.app().screen() == ScreenId::kPlayerSetup);

  for (std::size_t player = 1; player < 4; ++player) {
    for (std::size_t i = 0; i < player; ++i) {
      host.press(Key::kDown);
    }
    host.press(Key::kReturn);
    host.press(Key::kReturn);
  }
  EOS_REQUIRE(host.game().phase() == eos::game::Phase::kPlayerTurn);
  host.at(100);
  EOS_REQUIRE(host.app().stage() == StartupStage::kPlayerTurn);
  EOS_REQUIRE(host.app().gameplayScreen() == GameplayScreen::kPlayers);
}

void requireGameplayNavigation() {
  Host host;
  EOS_REQUIRE(host.session.mutableController().newGame(playableRequest()));
  host.session.mutableApplication().syncFromGame();
  EOS_REQUIRE(host.app().stage() == StartupStage::kPlayerTurn);
  EOS_REQUIRE(host.app().view().title == "Players");
  // Four named players and Next Quarter.
  EOS_REQUIRE(host.app().view().selectableItems.size() == 5);

  // Escape follows the `back` row of the route table, and is rejected where
  // the table has none.
  (void)host.session.mutableApplication().openGameplay(GameplayScreen::kBank);
  host.press(Key::kEscape);
  EOS_REQUIRE(host.app().gameplayScreen() == GameplayScreen::kTools);
  host.press(Key::kEscape);
  EOS_REQUIRE(host.app().gameplayScreen() == GameplayScreen::kTools);
  EOS_REQUIRE(host.app().view().rejection.has_value());

  // Next Quarter changes the game; the news follows on the next tick.
  (void)host.session.mutableApplication().openGameplay(GameplayScreen::kPlayers);
  const auto quarter = host.game().state().quarter;
  for (int i = 0; i < 4; ++i) {
    host.press(Key::kDown);
  }
  host.press(Key::kReturn);
  EOS_REQUIRE(host.game().state().quarter == quarter + 1);
  host.at(1000);
  EOS_REQUIRE(host.app().gameplayScreen() == GameplayScreen::kNews);
  EOS_REQUIRE(host.app().screen() == ScreenId::kNews);
  host.press(Key::kReturn); // "Players" is the only item
  EOS_REQUIRE(host.app().gameplayScreen() == GameplayScreen::kPlayers);

  // Save Game is a route of the Goodies menu.
  (void)host.session.mutableApplication().openGameplay(GameplayScreen::kGoodies);
  EOS_REQUIRE(host.app().view().selectableItems.size() >= 10);
  host.press(Key::kReturn); // the Goodies header route stays on the screen
  eos::ports::StateBlob blob;
  EOS_REQUIRE(!host.storage.read(blob).ok);
  for (std::size_t i = 0; i < 9; ++i) {
    host.press(Key::kDown);
  }
  host.press(Key::kReturn);
  EOS_REQUIRE(host.storage.read(blob).ok);
}

} // namespace

int main() {
  static_assert(std::is_same_v<eos::ui::Clock, std::uint64_t>);
  requireRoutes();
  requireEquivalentViews();
  requireStartupFlow();
  requireOldGameMenu();
  requireBlockedMission();
  requirePlayerSetup();
  requireGameplayNavigation();
  return 0;
}
