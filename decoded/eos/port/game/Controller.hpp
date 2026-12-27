#pragma once

#include <variant>

#include "Game.hpp"

namespace eos::game {

using Command = std::variant<
    SetupGame,
    PlaceModule,
    ChangeUse,
    Bank,
    TradeCash,
    TradeModule,
    TradeTechnology,
    LaunchProbe,
    LoadShuttle,
    SetCharge,
    SetResearchGoal,
    NextQuarter,
    NewStation,
    ShiftStation,
    Advertise,
    OpenShuttles,
    ChooseClass,
    Deliver,
    DeliverPlaced,
    MoveStation,
    RenameStation,
    LaunchCargoliner>;

class Controller {
 public:
  [[nodiscard]] Game &game() noexcept { return game_; }
  [[nodiscard]] const Game &game() const noexcept { return game_; }

  [[nodiscard]] CommandCheck process(const Command &command);
  [[nodiscard]] state::SaveResult save() const;
  [[nodiscard]] state::LoadResult load(const state::Blob &checkpoint);
  [[nodiscard]] bool restart();
  // Game::playOn. Restart still goes back to the start of the mission.
  [[nodiscard]] bool playOn();

private:
  [[nodiscard]] CommandCheck runOne(const Command &command);

  Game game_;
  state::Blob restart_checkpoint_;
};

}  // namespace eos::game
