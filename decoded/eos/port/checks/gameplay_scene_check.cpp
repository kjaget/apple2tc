#include <chrono>
#include <string>

#include "../app/Session.hpp"
#include "Require.hpp"

namespace {

using eos::ports::Key;
using eos::ui::GameplayScreen;

eos::game::NewGame newGame() {
  eos::game::NewGame request;
  request.mission = 0;
  request.rng_seed = 7;
  request.players[0].name = "Director";
  request.players[0].kind = eos::game::PlayerKind::kHuman;
  request.players[1].name = "Computer";
  request.players[1].kind = eos::game::PlayerKind::kComputer;
  request.players[2].name = "Third";
  request.players[3].name = "Fourth";
  return request;
}

// The shipped path: Application and Session over in-memory ports.
struct Host {
  eos::ports::RecordingPresenter presenter;
  eos::ports::NoAudio audio;
  eos::ports::MemorySaveStorage storage;
  eos::app::Session session{{presenter, audio, storage}};

  [[nodiscard]] eos::ui::Application &app() {
    return session.mutableApplication();
  }
  void open(GameplayScreen screen) {
    (void)app().openGameplay(screen);
  }
  // Selects `item` as a pointer would and accepts it. True when the
  // application and the game took it.
  bool select(std::size_t item) {
    session.input(eos::ports::PointerEvent{{0, item}});
    session.input(eos::ports::KeyEvent{Key::kReturn, 0});
    return !session.application().view().rejection.has_value();
  }
};

void requireViewRedraw(Host &host, GameplayScreen screen, eos::game::LegalActionKind action) {
  host.open(screen);
  const auto before = host.session.application().view().gameStateSummary;
  host.app().setActionContext(0, 0, 0, 0);
  host.app().setOption(1);
  host.app().setAmount(1);
  const bool accepted = host.select(0);
  const auto after = host.session.application().view().gameStateSummary;
  EOS_REQUIRE(after.has_value());
  EOS_REQUIRE(before == after || accepted);
  if (!accepted) {
    EOS_REQUIRE(host.session.application().view().rejection.has_value());
  }
  (void)action;
}

}  // namespace

int main() {
  Host host;
  host.session.reset();
  EOS_REQUIRE(host.session.mutableController().newGame(newGame()));
  host.app().syncFromGame();

  eos::ui::GameplayCatalog catalog;
  catalog.classes = {"Free Form"};
  catalog.modules = {"Command", "Logistics"};
  catalog.activities = {"Energy"};
  catalog.worlds = {"Earth"};
  catalog.news = {"Settlement news"};
  host.app().setCatalog(catalog);

  const auto &app = host.session.application();
  EOS_REQUIRE(app.view().screen == eos::ui::ScreenId::kPlayerTurn);
  EOS_REQUIRE(app.view().title == "Players");

  // Every route of the Tools, Goodies and View menus opens a screen with a
  // view, or sends a command the session carries out.
  for (const auto screen :
       {GameplayScreen::kTools, GameplayScreen::kGoodies, GameplayScreen::kView}) {
    host.open(screen);
    const auto items = app.view().selectableItems;
    EOS_REQUIRE(!items.empty());
    for (std::size_t i = 0; i < items.size(); ++i) {
      host.open(screen);
      EOS_REQUIRE(host.select(i));
      EOS_REQUIRE(!app.view().title.empty());
    }
  }

  requireViewRedraw(
      host, GameplayScreen::kStationPlacement, eos::game::LegalActionKind::kPlaceModule);
  requireViewRedraw(host, GameplayScreen::kModuleUse, eos::game::LegalActionKind::kChangeModuleUse);
  requireViewRedraw(host, GameplayScreen::kBank, eos::game::LegalActionKind::kBank);
  requireViewRedraw(
      host, GameplayScreen::kTradePartner, eos::game::LegalActionKind::kTradeTechnology);
  requireViewRedraw(host, GameplayScreen::kWorldChoice, eos::game::LegalActionKind::kLaunchProbe);
  requireViewRedraw(host, GameplayScreen::kShuttleLoad, eos::game::LegalActionKind::kLoadMission);
  requireViewRedraw(host, GameplayScreen::kCharge, eos::game::LegalActionKind::kSetCharge);
  requireViewRedraw(
      host, GameplayScreen::kResearchGoal, eos::game::LegalActionKind::kSetResearchGoal);

  // Paging never manufactures state and uses only generated catalogue order.
  host.open(GameplayScreen::kModuleList);
  EOS_REQUIRE(app.view().selectableItems.front().label == "Command");

  // Every screen builds a view, and the route count does not shrink.
  for (std::size_t i = 0; i <= static_cast<std::size_t>(GameplayScreen::kTitle); ++i) {
    host.open(static_cast<GameplayScreen>(i));
    EOS_REQUIRE(!app.view().title.empty());
  }
  const auto count = eos::ui::Application::routeCount();
  EOS_REQUIRE(count.screens == 42);
  EOS_REQUIRE(count.routes >= 12);

  // The Next Quarter bridge remains a semantic controller command; the view
  // then derives News/Mission End from the game and returns to Players on
  // continue.
  host.open(GameplayScreen::kPlayers);
  const auto quarter = host.session.controller().game().state().quarter;
  EOS_REQUIRE(host.select(app.view().selectableItems.size() - 1));
  EOS_REQUIRE(host.session.controller().game().state().quarter == quarter + 1);
  host.session.tick(std::chrono::milliseconds(1000));
  EOS_REQUIRE(app.gameplayScreen() == GameplayScreen::kNews);
  EOS_REQUIRE(app.view().gameStateSummary.has_value());
  return 0;
}
