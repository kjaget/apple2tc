#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "../../model/RandomSource.hpp"
#include "../../state/State.hpp"
#include "../activities/Activities.hpp"
#include "../construction/Construction.hpp"
#include "../finance/Finance.hpp"

namespace eos::game::opponents {

// The computer player's quarter end, op 5E (kb/notes/opponents.md section 3, static;
// `$E5C4`): for a player of type computer, the quarter-one bonus, one station built from a
// fixed module plan, the research/commerce changes, the charges and research goals of
// modules 9-26, and 7 % on the cash. Does nothing for any other player. Draws from `rng`
// in the original's order (opponents.md, "Random draws of one call").
//
// A computer station holds each module at its anchor cell only, as in the original.
//
// Two deliberate differences from the original (D6, user decision 2026-12-21), each
// commented at its rule: a long station is finished, and the status odds hold after
// quarter 64.
//
// One more (user decision, 2026-12-23): in a Rebalanced game with Shuttles on the computer
// places only modules a shuttle brought this quarter, goes on to the next slot at a plan's
// end, and loads the next modules of its plan on the flights of the coming quarter, paying
// then. A computer that loads looks at the schedule once in its turn, which adds its own
// flights (from state.random), as each person's first look in a quarter does; one with nothing
// left to build makes none.
void playComputerTurn(
    eos::state::GameState &state,
    std::size_t player,
    eos::model::RandomSource &rng);

// The level of a computer player, from the weakest to the strongest, a rule the port adds (P14).
// Saved per player.
enum class ComputerLevel : std::uint8_t {
  kNovice,
  kAverage,
  kSkilled,
  kAdvanced,
  kExpert,
};

// Whether computers of every level but Novice work towards the goal of the mission: it has one
// (expert::missionGoal). With the shuttle rule that of Mars Rescue takes about 30 quarters, which
// its time limit allows for (state/Difficulty.hpp).
[[nodiscard]] bool computersSeekGoal(std::size_t mission);

// New Game for the players that will take an Expert's turn (playComputerLevel): draws the habits of
// each, one or two (expert/Strategist.hpp). Clears what every player remembers.
void startExperts(eos::state::GameState &state, eos::model::RandomSource &rng);

// The turn at a level. Novice and any player that is not of type computer are playComputerTurn, and
// so are Average and Skilled without a time limit (mission.quarter_limit 0, and any mission that is
// played on after its end, where Expert plays for points). With L the limit,
// Skilled borrows the whole loan room first while quarter + 2 < L. Average and Skilled then take
// the Novice turn with the same draws, set every module of types 9-26 on their stations to
// research in the last L * 35 / 100 quarters and to commerce before, and set every research
// goal to Enhancements below 5 modules in research, else Breakthroughs.
//
// Expert plays as a person would (expert/Strategist.hpp), through the game's commands: with no
// quarter-one bonus, no 7 % on its cash and no draw from `rng`, towards the mission's goal where
// computersSeekGoal, else for points, up to the time limit or, without one, for 100 quarters. It
// knows the others' modules and charges of the last quarter end. It plays from the state alone, so
// a loaded game goes on in the same way. In a Rebalanced game with Shuttles on it looks at the
// schedule as a person does (the flights that adds are drawn from state.random), places what they
// brought and loads for the coming quarters; in any other game with Shuttles on its turn is that of
// the game with Shuttles off. A turn that fails is played as Skilled and counted
// (ExpertMemory::failed_turns).
//
// Advanced plays as Expert does, with its habits and memory, and so do Average and Skilled where
// computersSeekGoal, but each with less:
//                                       Average  Skilled  Advanced
//   share of the cash for one quarter    50 %     50 %     75 %
//   share of the cargo space             85 %     95 %     95 %
//   takes loans                          no       yes      yes
// The rest of the cash stays in savings (expert::Policy::spend, from quarter 2 on, or 3 where the
// shuttle rule binds). The cargo space is that on the flights of each coming quarter, with
// Shuttles on, rounded up to a ton (expert::Policy::cargo): there it limits a player more than the
// money does. A turn that fails is played as the level's turn above, for Advanced as Skilled, and
// counted in the same way.
void playComputerLevel(
    eos::state::GameState &state,
    std::size_t player,
    ComputerLevel level,
    eos::model::RandomSource &rng);

// A computer takes the turn of a person who is away, after the moves the person made: that of
// level Advanced, by the rules of a person, so with no quarter-one bonus and no 7 % on the cash.
// The player stays a person. A turn that fails leaves the state as it was and is counted
// (ExpertMemory::failed_turns); it is not played at a lower level. Does nothing for a player who
// is not a person. The caller keeps the memory while the person stays away (Game::nextQuarter).
void playStandIn(eos::state::GameState &state, std::size_t player);

// The percentage of a quarter for the status changes of the computer's stations.
[[nodiscard]] std::uint8_t computerStatusOdds(std::uint8_t quarter) noexcept;

// The weight of the modules that are not Inactive in each class group (bit 0 Science Lab to
// bit 4 Construction Base); a group of kClassWeightNeeded sets its bit in the class.
inline constexpr unsigned kClassWeightNeeded = 7;
[[nodiscard]] std::array<unsigned, construction::kClassGroupCount>
classGroupWeights(const eos::model::Station &station) noexcept;

// The class of a modular station from its modules that are not Inactive, as op 41's redraw
// sets it (kb/notes/construction.md R5). Leaves a station with no module, a Cargoliner and
// the advanced classes alone.
void recomputeStationClass(eos::model::Station &station) noexcept;

}  // namespace eos::game::opponents
