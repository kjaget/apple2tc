#pragma once

// What the command files of Game share. Internal to game/.

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>

#include "../Game.hpp"

namespace eos::game::commands {

inline constexpr const char *kNotYourTurn = "Not your turn";
inline constexpr const char *kNoStation =
    "Couldn't find that station in orbit"; // observed (screens.tsv 49)

inline CommandCheck refuse(std::string reason) {
  return {false, std::move(reason)};
}

// A refusal with no text of its own.
inline CommandCheck refused() {
  return refuse(kRefusedText);
}

inline CommandCheck acceptedIf(bool ok) {
  return ok ? CommandCheck{} : refused();
}

inline constexpr const char *kNotEnoughCash = "Not enough cash"; // port text
inline constexpr const char *kNoneReady = "None ready on shuttles"; // port text
inline constexpr const char *kNoPlace = "No such place"; // port text
inline constexpr const char *kEnterAmount = "Enter an amount first."; // port text
inline constexpr const char *kCashShort = "The amount is more than your cash on hand."; // port text

inline bool stationOf(const eos::state::GameState &state, std::size_t player, std::size_t index) {
  return index < state.stations.size() && state.stations[index].owner == player;
}

inline finance::BankAccount account(const eos::model::Player &p) {
  return {p.cash, p.savings(), p.loans()};
}

inline void putAccount(eos::model::Player &p, const finance::BankAccount &value) {
  p.cash = value.cash;
  p.set_savings(value.savings);
  p.set_loans(value.loans);
}

[[nodiscard]] construction::ModulePlan planFor(const eos::state::GameState &state, std::size_t id);

// The construction grid of a saved station; false when the record cannot be one.
[[nodiscard]] bool stationFromState(
    const eos::state::GameState &state,
    const eos::model::Station &saved,
    construction::Station &station);

[[nodiscard]] bool
technologyAvailable(const eos::state::GameState &state, std::size_t player, std::size_t module);

} // namespace eos::game::commands
