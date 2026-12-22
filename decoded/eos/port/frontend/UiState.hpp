#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "../app/GameSession.hpp"
#include "../game/Game.hpp"
#include "../game/construction/Construction.hpp"
#include "../game/queries/TopBar.hpp"
#include "Intents.hpp"

// All widget state of the front end lives here, so checks set it directly.
// No ImGui.
namespace eos::frontend {

enum class Screen { Title, NewGameSetup, Gameplay };

// F1-F7 in this order.
enum class Tab { Stations, Balance, Commerce, Research, Probes, Standings, Shuttles };

enum class Modal {
  None,
  Options,
  Briefing,
  NewStation,
  LaunchProbe,
  News,
  MissionEnd,
  Encyclopedia,
  ConfirmQuarter, // "End this quarter?": Yes ends the turn, Cancel keeps it
  ConfirmQuit // "Quit Earth Orbit Stations?": Save and Quit, Quit without saving, Cancel
};

enum class SlotType { Human, Computer, Off };

inline constexpr std::size_t kNameLimit = 18; // constants::kPlayerNameLength

struct SetupSlot {
  std::string name;
  SlotType type{SlotType::Off};
  game::PlayerColor color{game::PlayerColor::kAmber};
};

// The New Game form (P11 3.6). A new form has mission 0 and all three rule
// boxes off, which is missionRuleDefaults(0).
struct SetupForm {
  std::size_t mission{0};
  std::array<SetupSlot, 4> slots;
  bool shuttles{false};
  bool sponsors{false};
  bool ads{false};
  std::uint16_t seed{0}; // openNewGame draws a new one; the form shows and edits it
  bool ownTechnologySpread{false}; // testing option; no mission changes it
};

// "Player N" for Human, "Apple N" for Computer, by slot number (1-4); "New
// Player" for Off (P11 3.6).
[[nodiscard]] inline std::string defaultSlotName(std::size_t slot, SlotType type) {
  const auto number = std::to_string(slot + 1);
  switch (type) {
  case SlotType::Human:
    return "Player " + number;
  case SlotType::Computer:
    return "Apple " + number;
  case SlotType::Off:
    break;
  }
  return "New Player";
}

// Slot 1 Human, slots 2-4 Off; colours Amber, Green, Violet, Cyan by slot.
[[nodiscard]] inline SetupForm newSetupForm() {
  SetupForm form;
  for (std::size_t s = 0; s < 4; ++s) {
    form.slots[s].type = s == 0 ? SlotType::Human : SlotType::Off;
    form.slots[s].name = defaultSlotName(s, form.slots[s].type);
    form.slots[s].color = static_cast<game::PlayerColor>(s);
  }
  return form;
}

// Choosing a mission sets the three rule boxes to missionRuleDefaults (D12).
inline void setMission(SetupForm &form, std::size_t mission) {
  form.mission = mission;
  const auto flags = game::missionRuleDefaults(mission);
  form.shuttles = flags.shuttles;
  form.sponsors = flags.sponsors;
  form.ads = flags.ads;
}

// Changing the type renames a slot whose name is still the default of its old type.
inline void setSlotType(SetupForm &form, std::size_t slot, SlotType type) {
  auto &s = form.slots[slot];
  if (s.name == defaultSlotName(slot, s.type))
    s.name = defaultSlotName(slot, type);
  s.type = type;
}

// Keeps printable ASCII, at most 18 characters.
[[nodiscard]] inline std::string sanitizeName(const std::string &name) {
  std::string out;
  for (const char c : name) {
    if (c >= ' ' && c <= '~' && out.size() < kNameLimit)
      out.push_back(c);
  }
  return out;
}

// Start is enabled iff at least one slot is Human and every non-Off slot has a
// name.
[[nodiscard]] inline bool setupStartable(const SetupForm &form) {
  bool human = false;
  for (const auto &s : form.slots) {
    if (s.type == SlotType::Off)
      continue;
    if (sanitizeName(s.name).empty())
      return false;
    human = human || s.type == SlotType::Human;
  }
  return human;
}

[[nodiscard]] inline game::SetupGame setupGameOf(const SetupForm &form) {
  game::SetupGame setup;
  setup.mission = form.mission;
  for (std::size_t s = 0; s < 4; ++s) {
    auto &p = setup.players[s];
    p.color = form.slots[s].color;
    switch (form.slots[s].type) {
    case SlotType::Human:
      p.kind = game::PlayerKind::kHuman;
      p.name = sanitizeName(form.slots[s].name);
      break;
    case SlotType::Computer:
      p.kind = game::PlayerKind::kComputer;
      p.name = sanitizeName(form.slots[s].name);
      break;
    case SlotType::Off:
      p.kind = game::PlayerKind::kEmpty;
      break;
    }
  }
  setup.shuttles = form.shuttles;
  setup.sponsors = form.sponsors;
  setup.ads = form.ads;
  setup.seed = form.seed;
  setup.ownTechnologySpread = form.ownTechnologySpread;
  return setup;
}

struct UiState {
  Screen screen{Screen::Title};
  Tab tab{Tab::Stations};
  Modal modal{Modal::None};
  std::size_t player{0}; // the player the Gameplay screens show (a human slot)
  SetupForm setup{newSetupForm()};

  // Selections.
  std::size_t station{0}; // an index into game.state().stations
  std::size_t cell{0}; // 0-143
  std::optional<std::size_t> module; // Station Builder: palette module or placed module's type
  game::construction::Rotation rotation{game::construction::Rotation::kZero};
  // The use a module is placed with (Station Builder "Place as"): one pick for the support
  // modules (state 0 Support, so a new one adds its supply) and one for the commerce
  // modules (Commerce, so a new one earns). Modules with no use take neither.
  game::construction::UseState placeSupportUse{game::construction::UseState::kResearch};
  game::construction::UseState placeUse{game::construction::UseState::kCommerce};
  // The anchor cell the right-click use menu is open for.
  std::optional<std::size_t> useMenuCell;
  std::size_t activity{0};
  // The Commerce and Research cross-highlight: a clicked activity marks the module types
  // that feed it, a clicked module type marks the activities it feeds. None when clear.
  enum class Focus { None, Activity, Module };
  Focus focus{Focus::None};
  std::size_t focusIndex{0}; // an activity index or a module id, by focus
  std::size_t flight{0};
  std::size_t partner{0};
  // Each screen's own picks; `module` is the Station Builder's, `activity` is Commerce and
  // Research's.
  std::optional<std::size_t> tradeModule; // Balance Sheet, Trade Module
  std::size_t tradeTechnology{0}; // Balance Sheet, Trade Technology
  std::optional<std::size_t> loadModule; // Shuttles, Load Module
  std::optional<std::size_t> deliverModule; // station panel, Deliver
  std::size_t adKind{0};
  std::size_t newStationPlanet{2}; // Earth (D14)
  std::size_t newStationBody{0}; // Low Earth
  std::size_t probePlanet{0};
  std::size_t probeBody{0};
  // The station panel's own selections: a Cargoliner destination and a Move target
  // (P11 T15 step 4), so they never change the probe or new-station selection.
  std::size_t cargoPlanet{0};
  std::size_t cargoBody{0};
  std::size_t movePlanet{2}; // Earth, as newStationPlanet
  std::size_t moveLocation{0}; // Low Earth, as newStationBody
  // The Rename station popup of the station list: the station and the text being edited.
  std::size_t renameStation{0};
  std::string renameText;
  bool renameFocus{false};
  std::size_t encyclopediaTopic{0};
  std::size_t encyclopediaEntry{0};
  std::string encyclopediaSearch; // keeps a topic's entries whose name contains it
  // The EOS News item shown (0-based); News opens at the first (op 69, news.md 4.1).
  std::size_t newsItem{0};

  // Amount fields, in ticks (1 tick = 0.1 mcr).
  std::int64_t deposit{0};
  std::int64_t withdraw{0};
  std::int64_t pay{0};
  std::int64_t borrow{0};
  std::int64_t tradeCash{0};

  std::string status; // the bottom bar
  bool gridFocused{false};
  bool quit{false}; // set by the Quit intent; the host closes the window
  // Quit confirmation (requestQuit). Cancel and Esc bring back the modal that was open.
  Modal modalBeforeQuit{Modal::None};
  bool quitAfterSave{false}; // Save and Quit chosen; the save dialog is open
};

inline void setMission(UiState &ui, std::size_t mission) {
  setMission(ui.setup, mission);
}

// The Shuttles tab exists only when the game's Shuttles rule is on (D12).
[[nodiscard]] inline bool shuttlesTabShown(const game::Game &game) {
  return game.ruleFlags().shuttles;
}

// F1-F7 (index 0-6). F7 does nothing when the Shuttles tab is not shown.
// Returns true when the tab changed.
inline bool selectTab(UiState &ui, std::size_t function, const game::Game &game) {
  if (function > 6 || (function == 6 && !shuttlesTabShown(game)))
    return false;
  ui.tab = static_cast<Tab>(function);
  return true;
}

// Esc: closes the top (only) modal. Returns true when one was open.
inline bool closeTopModal(UiState &ui) {
  if (ui.modal == Modal::None)
    return false;
  if (ui.modal == Modal::ConfirmQuit) {
    ui.modal = ui.modalBeforeQuit;
    ui.modalBeforeQuit = Modal::None;
    return true;
  }
  ui.modal = Modal::None;
  return true;
}

// Any exit path (window close, SDL quit, Alt+F4) calls this. With a game in progress (the
// Gameplay screen) it opens the ConfirmQuit modal; on the Title and New Game screens there
// is nothing to lose, so it quits at once. While a Save and Quit dialog is open it does
// nothing, and an open ConfirmQuit stays as it is.
inline void requestQuit(UiState &ui) {
  if (ui.screen != Screen::Gameplay) {
    ui.quit = true;
    return;
  }
  if (ui.quitAfterSave || ui.modal == Modal::ConfirmQuit)
    return;
  ui.modalBeforeQuit = ui.modal;
  ui.modal = Modal::ConfirmQuit;
}

// "Save and Quit" was pressed in the ConfirmQuit modal: the host opens the save dialog
// (the caller pushes SaveRequested) and the quit waits for saveDialogDone.
inline void beginSaveAndQuit(UiState &ui) {
  ui.modal = Modal::None;
  ui.modalBeforeQuit = Modal::None;
  ui.quitAfterSave = true;
}

// "Quit without saving".
inline void quitWithoutSaving(UiState &ui) {
  ui.modal = Modal::None;
  ui.modalBeforeQuit = Modal::None;
  ui.quit = true;
}

// How a save dialog ended.
enum class SaveDialog { Saved, Failed, Cancelled };

// The host calls this when a save dialog ends. A pending Save and Quit quits only after
// Saved; a cancelled dialog or a failed write returns to the game.
inline void saveDialogDone(UiState &ui, SaveDialog result) {
  if (!ui.quitAfterSave)
    return;
  ui.quitAfterSave = false;
  if (result == SaveDialog::Saved)
    ui.quit = true;
  else if (result == SaveDialog::Cancelled)
    ui.status = "Quit cancelled: the game was not saved";
}

namespace detail {

inline void enterGameplay(UiState &ui, const game::Game &game, Modal modal) {
  const auto humans = game::queries::topBar(game, 0).humanPlayers;
  ui.screen = Screen::Gameplay;
  ui.tab = Tab::Stations;
  ui.modal = modal;
  ui.player = humans.empty() ? 0 : humans.front();
  ui.station = 0;
  ui.cell = 0;
  ui.module.reset();
  ui.tradeModule.reset();
  ui.tradeTechnology = 0;
  ui.loadModule.reset();
  ui.deliverModule.reset();
  ui.partner = 0;
}

inline std::string joinStatus(const std::vector<std::string> &reasons) {
  std::string text;
  for (const auto &reason : reasons) {
    if (!text.empty())
      text += "; ";
    text += reason;
  }
  return text;
}

} // namespace detail

// The transition table of P11 3.5. `game` is the game after the intent.
inline void afterOutcome(UiState &ui, const app::Outcome &outcome, const game::Game &game) {
  using app::IntentKind;
  if (outcome.kind == IntentKind::kSave || outcome.kind == IntentKind::kLoadRequested)
    return; // save and load wait for the host
  if (!outcome.accepted) {
    ui.status = outcome.reason;
    return;
  }
  ui.status = outcome.reason; // empty, or a note such as a placed module not activated
  switch (outcome.kind) {
  case IntentKind::kSetup:
    detail::enterGameplay(ui, game, Modal::Briefing);
    break;
  case IntentKind::kLoad:
    detail::enterGameplay(ui, game, Modal::None);
    break;
  case IntentKind::kRestart:
    detail::enterGameplay(ui, game, Modal::Briefing);
    break;
  case IntentKind::kNextQuarter:
    // 69 02 after Next Quarter (kb/notes/news.md 4.1): the news from item 1.
    ui.modal = game.phase() == game::Phase::kMissionEnd ? Modal::MissionEnd : Modal::News;
    ui.newsItem = 0;
    if (game.phase() == game::Phase::kMissionEnd)
      ui.tab = Tab::Standings;
    break;
  case IntentKind::kTitle:
    ui.screen = Screen::Title;
    ui.modal = Modal::None;
    break;
  case IntentKind::kQuit:
    ui.quit = true;
    break;
  case IntentKind::kCommand:
  case IntentKind::kSave:
  case IntentKind::kLoadRequested:
    break;
  }
}

// Applies afterOutcome for every outcome of a list. The status line joins the
// reasons of all refusals (each refused use change names its station).
inline void
afterOutcomes(UiState &ui, const std::vector<app::Outcome> &outcomes, const game::Game &game) {
  std::vector<std::string> refused;
  for (const auto &outcome : outcomes) {
    afterOutcome(ui, outcome, game);
    if (!outcome.accepted)
      refused.push_back(outcome.reason);
  }
  if (!refused.empty())
    ui.status = detail::joinStatus(refused);
}

// A seed from the host, the only random value the port takes from outside the game.
[[nodiscard]] inline std::uint16_t hostSeed() {
  std::random_device device;
  return static_cast<std::uint16_t>(device());
}

// Title -> New Game: opens the form with the defaults and a new random seed.
inline void openNewGame(UiState &ui) {
  ui.setup = newSetupForm();
  setMission(ui, 0);
  ui.setup.seed = hostSeed();
  ui.screen = Screen::NewGameSetup;
  ui.status.clear();
}

// Title -> Options.
inline void openOptions(UiState &ui) {
  ui.modal = Modal::Options;
}

} // namespace eos::frontend
