#pragma once

#include "../../app/GameSession.hpp"

// Games as they are after some play, for the checks of the pages (ui_layout) and for pictures of
// them (owi-shot). They are built with the game's own commands, and with edits where play would
// take too long. A step that the game refuses ends the program.
namespace eos::checks {

enum class Demo {
  kFirst, // the first quarter: nothing is built
  kYear, // a year of Search for Life: four stations, labs, earners, probes, shuttles
  kGifts, // the same, and some gifts came and went
  kOriginal, // the same with the rules of the original; two players have cargo in one bay
  kRace, // a mission with a goal under way
  kWon, // that mission at its end
  kLost, // a mission that ended without a winner
  kLoss, // a quarter with a loss
  kRich, // very large sums
  kFull, // every type of module is open, earns and researches
  kNews, // one piece of news of each sort
  kCargo, // stations that are built from cargo, a Cargoliner here and one on its way
  kWide // four people at this computer with the widest names there can be
};

app::GameSession demoGame(Demo demo);

} // namespace eos::checks
