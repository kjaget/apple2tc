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
inline constexpr const char *kTechnologyMissing = "Technology level not reached"; // port text
inline constexpr const char *kCannotBePlaced = "This module cannot be placed"; // port text
inline constexpr const char *kTakesCargoOnly = // port text
    "This station takes only delivered cargo";
inline constexpr const char *kInFlight = "Cargoliner in flight"; // port text
inline constexpr const char *kNoPlace = "No such place"; // port text
inline constexpr const char *kEnterAmount = "Enter an amount first."; // port text
inline constexpr const char *kCashShort = "The amount is more than your cash on hand."; // port text

inline bool stationOf(const eos::state::GameState &state, std::size_t player, std::size_t index) {
  return index < state.stations.size() && state.stations[index].owner == player;
}

inline finance::BankAccount account(const eos::model::Player &p) {
  return {p.cash, p.savings, p.loans};
}

inline void putAccount(eos::model::Player &p, const finance::BankAccount &value) {
  p.cash = value.cash;
  p.savings = value.savings;
  p.loans = value.loans;
}

// The construction plans of the state's module definitions.
[[nodiscard]] construction::ModuleCatalogue catalogueOf(const eos::state::GameState &state);

// After a change of the station's grid: sets its class and the players' module counts. False
// when a station has no owner.
[[nodiscard]] bool gridChanged(eos::state::GameState &state, eos::model::Station &station);

// Sets the players' module counts from the stations. False when a station has no owner.
[[nodiscard]] bool countModules(eos::state::GameState &state);

[[nodiscard]] bool
technologyAvailable(const eos::state::GameState &state, std::size_t player, std::size_t module);

// Whether modules may be placed on the station.
[[nodiscard]] CommandCheck buildSite(const eos::model::Station &station);

// Why the construction service refused to place a module; allowed for kNone.
[[nodiscard]] CommandCheck placeRefusal(construction::ConstructionError error);

} // namespace eos::game::commands
