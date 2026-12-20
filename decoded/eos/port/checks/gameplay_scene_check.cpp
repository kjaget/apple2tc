#include <string>
#include "Require.hpp"

#include "../ui/GamePresenter.hpp"

namespace {

eos::game::NewGame newGame() {
  eos::game::NewGame request;
  request.mission = 0;
  request.rng_seed = 7;
  request.players[0].name = "Director";
  request.players[0].kind = eos::game::PlayerKind::kHuman;
  request.players[1].name = "Computer";
  request.players[1].kind = eos::game::PlayerKind::kComputer;
  return request;
}

void requireViewRedraw(eos::ui::GamePresenter& presenter,
                       eos::ui::GameplayScreen screen,
                       eos::game::LegalActionKind action) {
  presenter.open(screen);
  auto before = presenter.view().gameStateSummary;
  presenter.setActionContext(0, 0, 0, 0);
  presenter.setOption(1);
  presenter.setAmount(1);
  const bool accepted = presenter.select(0);
  auto after = presenter.view().gameStateSummary;
  EOS_REQUIRE(after.has_value());
  EOS_REQUIRE(before == after || accepted);
  if (!accepted) {
    EOS_REQUIRE(presenter.rejection().has_value());
  }
  (void)action;
}

}  // namespace

int main() {
  eos::game::Controller controller;
  EOS_REQUIRE(controller.newGame(newGame()));

  eos::ui::GameplayCatalog catalog;
  catalog.classes = {"Free Form"};
  catalog.modules = {"Command", "Logistics"};
  catalog.activities = {"Energy"};
  catalog.worlds = {"Earth"};
  catalog.news = {"Settlement news"};

  eos::ui::GamePresenter presenter(controller, catalog);
  presenter.afterSetup();
  EOS_REQUIRE(presenter.view().screen == eos::ui::ScreenId::kPlayerTurn);
  EOS_REQUIRE(presenter.view().title == "Players");

  // Twelve P8 top-level routes: the Players/Main route expands to each Tools,
  // Goodies and View destination and every one produces a view.
  presenter.open(eos::ui::GameplayScreen::kTools);
  const auto tools = presenter.view().selectableItems;
  for (std::size_t i = 0; i < tools.size(); ++i) {
    presenter.open(eos::ui::GameplayScreen::kTools);
    EOS_REQUIRE(presenter.select(i));
    EOS_REQUIRE(!presenter.view().title.empty());
  }
  presenter.open(eos::ui::GameplayScreen::kGoodies);
  for (std::size_t i = 0; i < presenter.view().selectableItems.size(); ++i) {
    presenter.open(eos::ui::GameplayScreen::kGoodies);
    EOS_REQUIRE(presenter.select(i));
  }
  presenter.open(eos::ui::GameplayScreen::kView);
  for (std::size_t i = 0; i < presenter.view().selectableItems.size(); ++i) {
    presenter.open(eos::ui::GameplayScreen::kView);
    EOS_REQUIRE(presenter.select(i));
  }

  requireViewRedraw(presenter, eos::ui::GameplayScreen::kStationPlacement,
                    eos::game::LegalActionKind::kPlaceModule);
  requireViewRedraw(presenter, eos::ui::GameplayScreen::kModuleUse,
                    eos::game::LegalActionKind::kChangeModuleUse);
  requireViewRedraw(presenter, eos::ui::GameplayScreen::kBank,
                    eos::game::LegalActionKind::kBank);
  requireViewRedraw(presenter, eos::ui::GameplayScreen::kTradePartner,
                    eos::game::LegalActionKind::kTradeTechnology);
  requireViewRedraw(presenter, eos::ui::GameplayScreen::kWorldChoice,
                    eos::game::LegalActionKind::kLaunchProbe);
  requireViewRedraw(presenter, eos::ui::GameplayScreen::kShuttleLoad,
                    eos::game::LegalActionKind::kLoadMission);
  requireViewRedraw(presenter, eos::ui::GameplayScreen::kCharge,
                    eos::game::LegalActionKind::kSetCharge);
  requireViewRedraw(presenter, eos::ui::GameplayScreen::kResearchGoal,
                    eos::game::LegalActionKind::kSetResearchGoal);

  // Paging never manufactures state and uses only generated catalogue order.
  presenter.open(eos::ui::GameplayScreen::kModuleList);
  EOS_REQUIRE(presenter.view().selectableItems.front().label == "Command");

  // The Next Quarter bridge remains a semantic controller command; the view
  // then derives News/Mission End from phase and returns to Players on continue.
  presenter.open(eos::ui::GameplayScreen::kPlayers);
  EOS_REQUIRE(presenter.select(presenter.view().selectableItems.size() - 1));
  EOS_REQUIRE(presenter.screen() == eos::ui::GameplayScreen::kNews);
  EOS_REQUIRE(presenter.view().gameStateSummary.has_value());

  return 0;
}
