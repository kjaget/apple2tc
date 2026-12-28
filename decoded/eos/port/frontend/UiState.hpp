#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "../app/GameSession.hpp"
#include "../game/Game.hpp"
#include "../game/GameConstants.hpp"
#include "../game/construction/Construction.hpp"
#include "../game/queries/Modules.hpp"
#include "../game/queries/TopBar.hpp"
#include "Intents.hpp"
#include "MoneyEntry.hpp"
#include "NetView.hpp"
#include "Templates.hpp"

// All widget state of the front end lives here, so checks set it directly.
// No ImGui. The functions are in UiState.cpp.
namespace eos::frontend {

enum class Screen { Title, NewGameSetup, Gameplay, Network, Lobby };

// F1-F7 in this order.
enum class Tab { Stations, Balance, Commerce, Research, Probes, Standings, Shuttles };

enum class Modal {
  None,
  Options,
  Briefing,
  NewStation,
  News,
  Encyclopedia,
  ConfirmQuarter, // "End this quarter?": Yes ends the turn, Cancel keeps it
  ConfirmQuit, // "Quit the game?" or "Leave this game?": save and go, go without saving, Cancel
  FilePrompt, // the game's own save and load prompt, when the system has no file dialog
  Players, // a network game: who has ended the quarter
  ConfirmLeave, // "Leave the network game?": Leave, Cancel; the host also Save and Leave
  ChangeStation, // another type or place for a station with nothing delivered
  StationType, // what the modules of a station can make it
  Flight // where a Cargoliner or an Explorer goes
};

// The New Game form is the game::SetupGame that Start sends (P11 3.6); an Off
// slot is PlayerKind::kEmpty. A new form has mission 0 and all three rule boxes
// off, which is missionRuleDefaults(0).

// "Player N" for Human, "Apple N" for Computer, by slot number (1-4); "New
// Player" for Off (P11 3.6).
[[nodiscard]] std::string defaultSlotName(std::size_t slot, game::PlayerKind kind);

// Slot 1 Human, slots 2-4 Off; colours Amber, Green, Violet, Cyan by slot.
[[nodiscard]] game::SetupGame newSetupForm();

// Choosing a mission sets the three rule boxes to missionRuleDefaults (D12).
void setMission(game::SetupGame &form, std::size_t mission);

// Changing the kind renames a slot whose name is still the default of its old kind.
void setSlotType(game::SetupGame &form, std::size_t slot, game::PlayerKind kind);

// Keeps printable ASCII, at most 18 characters.
[[nodiscard]] std::string sanitizeName(const std::string &name);

// Start is enabled iff at least one slot is Human and every non-Off slot has a
// name.
[[nodiscard]] bool setupStartable(const game::SetupGame &form);

// The form as Start sends it: names sanitized, Off slots without a name.
[[nodiscard]] game::SetupGame setupGameOf(const game::SetupGame &form);

// The price field of one commerce module.
class PriceEntry : public MoneyEntry {
public:
  PriceEntry() noexcept : MoneyEntry(Kind::kPrice) {}
};

// What a saved game is, for the list in the prompt.
struct SavedGame {
  struct Who {
    std::string name;
    game::PlayerColor colour{game::PlayerColor::kAmber};
    bool computer{false};
  };
  bool readable{false};
  bool network{false}; // of a network game
  std::size_t mission{0};
  std::string missionName;
  std::string date; // of its quarter: "Spring 1997"
  unsigned quarter{0};
  unsigned limit{0}; // the quarters of the mission; 0: no end
  bool ended{false}; // the mission has ended
  std::vector<Who> players;
  std::string written; // when, "26 Dec 2026, 14:05"
};

// Modal::FilePrompt. The host fills it (openFilePrompt) and does the file I/O.
struct FilePromptState {
  bool saving{false};
  std::string folder;
  std::vector<std::string> files; // the saved games in the folder, by name
  std::vector<SavedGame> games; // what each of them is; empty when the host does not say
  std::string name; // the field; kept for the next prompt
  std::string error; // why the last choice failed
  bool focus{false}; // put the keyboard in the field
  std::optional<std::string> chosen; // the name to save or load; the host takes it
};

// Where leaving a game leads: to the title screen, or out of the program.
enum class LeaveTo { Title, Program };

struct UiState {
  Screen screen{Screen::Title};
  Tab tab{Tab::Stations};
  Modal modal{Modal::None};
  std::size_t player{0}; // the player the Gameplay screens show (a human slot)
  game::SetupGame setup{newSetupForm()}; // openNewGame draws a new seed

  // Selections.
  std::size_t station{0}; // an index into game.state().stations
  // The chosen module of the station, by the cell that it is anchored in (0-143), or none.
  static constexpr std::size_t kNoCell = 144;
  std::size_t cell{kNoCell};
  std::optional<std::size_t> module; // Station Builder: palette module or placed module's type
  game::construction::Rotation rotation{game::construction::Rotation::kZero};
  // The use a module is placed with (Station Builder "Place as"): one pick for the support
  // modules (state 0 Support, so a new one adds its supply) and one for the commerce
  // modules (Commerce, so a new one earns). Modules with no use take neither.
  game::construction::UseState placeSupportUse{game::construction::UseState::kResearch};
  game::construction::UseState placeUse{game::construction::UseState::kCommerce};
  // The anchor cell the right-click use menu is open for.
  std::optional<std::size_t> useMenuCell;
  std::optional<game::queries::ModuleGroup> moduleGroup; // the group the list of modules shows; all
  UseScope useScope{UseScope::kModule}; // what the switch in the inspector changes
  // The tabs at the right of the Stations page.
  enum class StationSide { Modules, Templates };
  StationSide stationSide{StationSide::Modules};
  // The station templates in the order in which they were kept, and what was done to them for the
  // host to keep it (changeTemplates). The host empties `templateChanges` each frame.
  std::vector<StationTemplate> templates;
  std::vector<TemplateChange> templateChanges;
  std::string chosenTemplate; // by its name; empty: none
  std::string templateSought; // the one that the list is to scroll to, once
  std::string templateText; // the field of the dialogs for a name
  bool templateFocus{false};
  std::optional<std::size_t> stationListed; // the one the list has scrolled to
  // The grid of the Stations page is hidden while nobody uses it (screens/StationGrid.cpp).
  struct GridRest {
    float mouseX{-1.0f}, mouseY{-1.0f}; // where the mouse was when it last moved
    double used{0.0}; // when the grid was last used, s
    float shown{1.0f}; // how much of it is to be seen, 0 to 1
    int frame{-2}; // the last one that drew it
    bool resting{false};
    bool woken{false}; // the last click only brought it back
  };
  GridRest gridRest;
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
  std::size_t tradeKind{0}; // what is given: cash, a module, a technology (TradeKind)
  std::optional<std::size_t> loadModule; // Shuttles, Load Module
  std::size_t adKind{0};
  std::size_t newStationPlanet{2}; // Earth (D14)
  std::size_t newStationBody{0}; // Low Earth
  std::uint8_t newStationClass{0}; // Free Form, or an advanced class
  // Set by Launch: the number of stations before it, so that the new one is shown.
  std::optional<std::size_t> stationsBeforeLaunch;
  std::size_t probePlanet{0};
  std::size_t probeBody{0};
  // The flight plan's own selection, so that it never changes that of the probes or of New Station.
  std::size_t cargoPlanet{0};
  std::size_t cargoBody{0};
  // The name dialog of the station list: the station and the text being edited.
  std::size_t renameStation{0};
  std::string renameText;
  bool renameFocus{false};
  std::size_t encyclopediaTopic{0};
  std::size_t encyclopediaEntry{0};
  std::string encyclopediaSearch; // ImGuiTextFilter text over a topic's entry names
  std::size_t encyclopediaPlace{
      0}; // of a world: the place shown, by its number in the list of them
  // The EOS News item shown (0-based); News opens at the first (op 69, news.md 4.1).
  std::size_t newsItem{0};
  double quarterAsked{0.0}; // when Modal::ConfirmQuarter came up, s: the pages report from then on

  // Money fields: the four bank rows and Trade Cash.
  MoneyEntry deposit;
  MoneyEntry withdraw;
  MoneyEntry pay;
  MoneyEntry borrow;
  MoneyEntry tradeCash;
  // Commerce: one price field per module id, from Player::kFirstCommerceType.
  std::array<PriceEntry, game::constants::kCommerceTypeCount> price;

  std::string status; // the bottom bar
  bool gridFocused{false};
  bool quit{false}; // set by the Quit intent; the host closes the window
  // Leaving a game (requestQuit, requestMainMenu). Cancel and Esc bring back the modal that was
  // open. forgetLeave puts the next three back.
  Modal modalBeforeQuit{Modal::None};
  LeaveTo leaveTo{LeaveTo::Title}; // of the question, and of a save that is waited for
  bool leaveAfterSave{false}; // save and go chosen; the file is being asked for
  bool titleDue{false}; // the offline game is left: the screens send BackToTitle
  FilePromptState filePrompt;

  // Network games (P17 3.8).
  NetView net;
  std::vector<NetRequest> netRequests; // NetPlay empties it each frame
  bool lobbyForm{false}; // the New Game form is for a lobby
};

void setMission(UiState &ui, std::size_t mission);

// Nothing is chosen on the Stations page any more: no module, no place and no template.
void clearStationChoice(UiState &ui);

// Changes the list of templates, here and by the host in its file. The chosen one stays chosen
// under its new name.
void changeTemplates(UiState &ui, TemplateChange change);

// Puts the money and price fields back to new ones, so no typed or bad text reaches another
// game or player.
void resetMoneyEntries(UiState &ui);

// A join code as typed: capital letters and digits, at most 6.
[[nodiscard]] std::string sanitizeCode(const std::string &code);

// Network -> "Host a new game": the New Game form for a lobby, the first slot under one's name.
void openLobbyForm(UiState &ui);

// Title -> "Network Game": the Network screen; asks for the search of games.
void openNetwork(UiState &ui);

// Asks "Leave the network game?"; asked again, LeaveTo::Program wins. Does nothing while the file
// of a Save and Leave is asked for.
void confirmLeave(UiState &ui, LeaveTo to);
// "Leave" in that modal.
void leaveNetworkGame(UiState &ui);

// A network turn has started: `before` is the game shown until now, `after` the new one.
// New game and restart open the briefing, next quarter the News (Standings at the mission's
// end), catching up nothing. The selected station is kept by its id.
void afterTurnStart(
    UiState &ui,
    TurnStartWhy why,
    const game::Game &before,
    const game::Game &after);

// The Shuttles tab exists only when the game's Shuttles rule is on (D12).
[[nodiscard]] bool shuttlesTabShown(const game::Game &game);

// F1-F7 (index 0-6). F7 does nothing when the Shuttles tab is not shown.
// Returns true when the tab changed.
bool selectTab(UiState &ui, std::size_t function, const game::Game &game);

// Closes the mission briefing (the Begin button and Esc): the News modal opens at item 1,
// as after Next Quarter. Without news nothing opens. The original shows the first
// settlement's news only from the View menu (kb/notes/news.md 4.1).
void closeBriefing(UiState &ui, const game::Game &game);

// Esc: closes the top (only) modal. Returns true when one was open. Closing the briefing
// is closeBriefing, so it leaves the News modal open.
bool closeTopModal(UiState &ui, const game::Game &game);

// Any exit path (window close, SDL quit, Alt+F4) calls this. With a game in progress (the
// Gameplay screen) it opens ConfirmQuit, in a network game ConfirmLeave; on the Title and New
// Game screens there is nothing to lose, so it quits at once. An open question about the title
// screen becomes the one about quitting. While the file of a save and go is asked for, it does
// nothing.
void requestQuit(UiState &ui);

// "Main Menu" in a game: the same question, on the way to the title screen.
void requestMainMenu(UiState &ui);

// "Save and Quit" or "Save and Leave" was pressed: the host opens the save dialog (the caller
// pushes SaveRequested) and the leaving waits for saveDialogDone.
void beginSaveAndLeave(UiState &ui);

// "Quit without saving" or "Leave without saving", offline.
void leaveWithoutSaving(UiState &ui);

// A pending question or save and go is dropped.
void forgetLeave(UiState &ui);

// How a save dialog ended.
enum class SaveDialog { Saved, Failed, Cancelled };

// The host calls this when a save dialog ends. A pending save and go goes only after Saved; a
// cancelled dialog or a failed write returns to the game.
void saveDialogDone(UiState &ui, SaveDialog result);

// Opens the FilePrompt modal, for a save or a load.
void openFilePrompt(
    UiState &ui,
    bool saving,
    std::string folder,
    std::vector<std::string> files,
    std::vector<SavedGame> games = {});

// Cancel and Esc in the prompt; a pending save and go is cancelled too.
void cancelFilePrompt(UiState &ui);

// The transition table of P11 3.5. `game` is the game after the intent.
void afterOutcome(UiState &ui, const app::Outcome &outcome, const game::Game &game);

// Applies afterOutcome for every outcome of a list. The status line joins the
// reasons of all refusals (each refused use change names its station).
void afterOutcomes(UiState &ui, const std::vector<app::Outcome> &outcomes, const game::Game &game);

// A seed from the host, the only random value the port takes from outside the game.
[[nodiscard]] std::uint16_t hostSeed();

// Title -> New Game: opens the form with the defaults and a new random seed.
void openNewGame(UiState &ui);

// Title -> Options.
void openOptions(UiState &ui);

} // namespace eos::frontend
