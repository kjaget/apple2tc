// Title, New Game Setup, Briefing and Options screens (P11 T8).
#include <algorithm>
#include <cmath>
#include <string>
#include <string_view>

#include "imgui.h"
#include "imgui_internal.h"

#include "../app/GameSession.hpp"
#include "../data/generated/records.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/host/Frame.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/screens/NewGameSetup.hpp"
#include "../frontend/screens/Title.hpp"
#include "../game/queries/News.hpp"
#include "../game/queries/Texts.hpp"
#include "../state/State.hpp"
#include "Require.hpp"

namespace {

using namespace eos::frontend;
namespace app = eos::app;
namespace game = eos::game;

struct Rig {
  eos::imgui::Headless gui;
  app::GameSession session;
  UiState ui;
  std::vector<Intent> emitted; // every intent a screen emitted, in order

  void frame() {
    Intents out;
    gui.frame([&] {
      switch (ui.screen) {
      case Screen::Title:
        drawTitle(ui, out);
        break;
      case Screen::NewGameSetup:
        drawNewGameSetup(ui, out);
        break;
      case Screen::Gameplay:
        drawBriefingModal(session.game(), ui);
        break;
      }
    });
    for (const auto &intent : out.list)
      emitted.push_back(intent);
    if (!out.list.empty())
      afterOutcomes(ui, session.apply(out), session.game());
  }

  // Draws a frame, queues a click and runs the three frames it needs.
  bool click(const std::string &label) {
    frame();
    if (!gui.click(label))
      return false;
    for (int i = 0; i < 3; ++i)
      frame();
    return true;
  }
};

template <class T>
std::size_t count(const std::vector<Intent> &list) {
  std::size_t n = 0;
  for (const auto &intent : list)
    n += std::holds_alternative<T>(intent) ? 1 : 0;
  return n;
}

void check_title_and_options() {
  Rig r;
  r.frame();
  for (const char *label : {"Earth Orbit Stations", "New Game", "Load Game", "Options", "Quit"})
    EOS_REQUIRE(r.gui.drawn(label));

  // The buttons share one width (widest label plus padding) and are centered.
  {
    const float expect =
        ImGui::CalcTextSize("Network Game").x + ImGui::GetStyle().FramePadding.x * 2;
    ImVec2 lo, hi;
    for (const char *label : {"New Game", "Load Game", "Options", "Quit"}) {
      EOS_REQUIRE(r.gui.bounds(label, lo, hi));
      EOS_REQUIRE(std::fabs((hi.x - lo.x) - expect) < 1.0f);
      EOS_REQUIRE(std::fabs((lo.x + hi.x) * 0.5f - 640.0f) < 1.0f);
    }
  }

  // Options opens the placeholder modal and Close closes it.
  EOS_REQUIRE(r.click("Options"));
  EOS_REQUIRE(r.ui.modal == Modal::Options);
  r.frame();
  EOS_REQUIRE(r.gui.drawn("Close"));
  {
    ImVec2 lo, hi;
    EOS_REQUIRE(r.gui.bounds("Close", lo, hi));
    EOS_REQUIRE(std::fabs((lo.x + hi.x) * 0.5f - 640.0f) < 1.0f);
  }
  EOS_REQUIRE(r.click("Close"));
  EOS_REQUIRE(r.ui.modal == Modal::None);

  // Load Game emits LoadRequested; the host handles it.
  EOS_REQUIRE(r.click("Load Game"));
  EOS_REQUIRE(count<LoadRequested>(r.emitted) == 1);
  EOS_REQUIRE(r.ui.screen == Screen::Title);

  // Quit emits Quit.
  EOS_REQUIRE(r.click("Quit"));
  EOS_REQUIRE(count<Quit>(r.emitted) == 1);
}

void check_start_and_briefing() {
  Rig r;
  r.frame();
  EOS_REQUIRE(r.click("New Game"));
  EOS_REQUIRE(r.ui.screen == Screen::NewGameSetup);
  r.ui.setup.seed = 0;
  r.frame();
  for (std::size_t m = 0; m < 7; ++m)
    EOS_REQUIRE(r.gui.drawn(std::string(eos::data::kGameStates[m].mission.name_text)));
  EOS_REQUIRE(r.gui.drawn("Research") && r.gui.drawn("Dry Dock") && r.gui.drawn("Shuttle!"));

  // The section headings are headings, not choices: no clickable item has their label, and
  // "Mission" lines up with "Players" (no indent).
  {
    ImVec2 players_lo, players_hi, mission_lo, mission_hi;
    EOS_REQUIRE(r.gui.drawn("Mission") && !r.gui.click("Mission"));
    EOS_REQUIRE(!r.gui.click("Players"));
    EOS_REQUIRE(r.gui.bounds("Players", players_lo, players_hi));
    EOS_REQUIRE(r.gui.bounds("Mission", mission_lo, mission_hi));
    EOS_REQUIRE(std::fabs(mission_lo.x - players_lo.x) < 1.0f);
  }

  // The mission list sits inside the window's content region (padding from the left edge)
  // and lines up with the other left-pane headings.
  {
    const float padding = ImGui::GetStyle().WindowPadding.x;
    ImVec2 players_lo, players_hi, lo, hi;
    EOS_REQUIRE(r.gui.bounds("Players", players_lo, players_hi));
    EOS_REQUIRE(players_lo.x >= padding);
    for (std::size_t m = 0; m < 7; ++m) {
      EOS_REQUIRE(r.gui.bounds(std::string(eos::data::kGameStates[m].mission.name_text), lo, hi));
      EOS_REQUIRE(lo.x >= padding);
      // A selectable reaches half the item spacing left of its text.
      EOS_REQUIRE(std::fabs(lo.x - players_lo.x) <= ImGui::GetStyle().ItemSpacing.x * 0.5f + 1.0f);
      EOS_REQUIRE(hi.x <= 640.0f); // inside the left pane
    }
  }

  // The "You have started..." text and the empty summary lines are gone.
  for (const auto &line : game::queries::missionProfile(r.ui.setup.mission))
    EOS_REQUIRE(!r.gui.drawn(line));
  EOS_REQUIRE(!r.gui.drawn("You have started the Research Mission."));

  // The right pane shows the highlighted mission's briefing, right of the left pane, and
  // follows the selection.
  for (std::size_t m : {std::size_t(0), std::size_t(2), std::size_t(5)}) {
    r.ui.setup.mission = m;
    r.frame();
    const std::string name(eos::data::kGameStates[m].mission.name_text);
    EOS_REQUIRE(r.gui.drawn("Briefing: " + name));
    const auto briefing = game::queries::missionBriefing(m);
    EOS_REQUIRE(!briefing.empty());
    ImVec2 lo, hi;
    for (const auto line : briefing) {
      EOS_REQUIRE(r.gui.drawn(std::string(line)));
      EOS_REQUIRE(r.gui.bounds(std::string(line), lo, hi));
      EOS_REQUIRE(lo.x >= 640.0f);
    }
  }
  r.ui.setup.mission = 0;
  r.frame();
  EOS_REQUIRE(r.gui.drawn("Start"));

  setSlotType(r.ui.setup, 1, eos::game::PlayerKind::kComputer);
  EOS_REQUIRE(r.ui.setup.players[1].name == "Apple 2");
  r.frame();
  EOS_REQUIRE(r.click("Start"));
  EOS_REQUIRE(count<game::SetupGame>(r.emitted) == 1);
  EOS_REQUIRE(r.ui.screen == Screen::Gameplay);
  EOS_REQUIRE(r.ui.modal == Modal::Briefing);
  // The computer starts at Average; the person's level is saved as Novice.
  EOS_REQUIRE(r.session.game().playerSetups()[1].level == game::ComputerLevel::kAverage);
  EOS_REQUIRE(r.session.game().playerSetups()[0].level == game::ComputerLevel::kNovice);
  for (int i = 0; i < 3; ++i) // auto-resize settles over a frame or two
    r.frame();
  const auto letter = game::queries::briefingLetter();
  EOS_REQUIRE(!letter.empty());
  EOS_REQUIRE(r.gui.drawn(std::string(letter.front())));
  EOS_REQUIRE(r.gui.drawn("Begin"));

  // The modal is no wider than its widest text line plus window padding, or
  // than its title and Begin button need, and it is centred on the display.
  ImGuiWindow *modal = ImGui::FindWindowByName("Message from EOS Central");
  EOS_REQUIRE(modal != nullptr);
  const ImGuiStyle &style = ImGui::GetStyle();
  float widest = 0.0f;
  const auto measure = [&widest](std::string_view line) {
    widest = std::max(widest, ImGui::CalcTextSize(line.data(), line.data() + line.size()).x);
  };
  for (const auto line : letter)
    measure(line);
  for (const auto line : game::queries::missionBriefing(r.session.game().mission()))
    measure(line);
  const float chrome = std::max(ImGui::CalcTextSize("Message from EOS Central").x,
                                ImGui::CalcTextSize("Begin").x) +
                       style.FramePadding.x * 2.0f;
  const float pad = style.WindowPadding.x * 2.0f;
  EOS_REQUIRE(std::fabs(modal->SizeFull.x - (std::max(widest, chrome) + pad)) < 1.0f);
  // Height fits the content: the Begin button's bottom plus the bottom padding.
  ImVec2 beginMin;
  ImVec2 beginMax;
  EOS_REQUIRE(r.gui.bounds("Begin", beginMin, beginMax));
  EOS_REQUIRE(std::fabs((modal->Pos.y + modal->SizeFull.y) - (beginMax.y + style.WindowPadding.y)) <
              2.0f);
  const float displayHeight = ImGui::GetIO().DisplaySize.y;
  EOS_REQUIRE(modal->SizeFull.y < displayHeight * 0.9f + 1.0f);
  EOS_REQUIRE(std::fabs(modal->Pos.y + modal->SizeFull.y * 0.5f - displayHeight * 0.5f) < 1.0f);
  const float displayWidth = ImGui::GetIO().DisplaySize.x;
  EOS_REQUIRE(std::fabs(modal->Pos.x + modal->SizeFull.x * 0.5f - displayWidth * 0.5f) < 1.0f);
  ImVec2 textMin;
  ImVec2 textMax;
  EOS_REQUIRE(r.gui.bounds(std::string(letter.front()), textMin, textMax));
  EOS_REQUIRE(textMax.x <= modal->Pos.x + modal->SizeFull.x);

  EOS_REQUIRE(r.click("Begin"));
  EOS_REQUIRE(r.ui.modal == Modal::News);
}

void check_start_disabled() {
  Rig r;
  openNewGame(r.ui);
  setSlotType(r.ui.setup, 0, eos::game::PlayerKind::kEmpty);
  r.frame();
  EOS_REQUIRE(r.gui.drawn("Start"));
  EOS_REQUIRE(!r.gui.click("Start"));
  EOS_REQUIRE(!setupStartable(r.ui.setup));
  // A computer-only table is not startable either.
  setSlotType(r.ui.setup, 1, eos::game::PlayerKind::kComputer);
  r.frame();
  EOS_REQUIRE(!r.gui.click("Start"));
  for (int i = 0; i < 4; ++i)
    r.frame();
  EOS_REQUIRE(count<game::SetupGame>(r.emitted) == 0);
  EOS_REQUIRE(r.ui.screen == Screen::NewGameSetup);
}

void check_mission_rules() {
  Rig r;
  openNewGame(r.ui);
  r.ui.setup.seed = 0;
  r.frame();
  EOS_REQUIRE(r.click("Shuttle!"));
  EOS_REQUIRE(r.ui.setup.mission == 2);
  EOS_REQUIRE(r.ui.setup.shuttles && r.ui.setup.sponsors && r.ui.setup.ads);
  EOS_REQUIRE(r.click("Research"));
  EOS_REQUIRE(r.ui.setup.mission == 0);
  EOS_REQUIRE(!r.ui.setup.shuttles && !r.ui.setup.sponsors && !r.ui.setup.ads);

  // A box the player ticks reaches SetupGame, and the game keeps it.
  EOS_REQUIRE(r.click("Shuttles"));
  EOS_REQUIRE(r.ui.setup.shuttles && !r.ui.setup.ads);
  EOS_REQUIRE(r.click("Start"));
  EOS_REQUIRE(count<game::SetupGame>(r.emitted) == 1);
  const auto &sent = std::get<game::SetupGame>(r.emitted.back());
  EOS_REQUIRE(sent.mission == 0 && sent.shuttles && !sent.sponsors && !sent.ads);
  EOS_REQUIRE(r.session.game().ruleFlags().shuttles);
}

void check_player_rows() {
  Rig r;
  openNewGame(r.ui);
  r.frame();
  const auto type = [](const char *n, int slot) { return std::string(n) + "##type" + std::to_string(slot); };
  const auto colour = [](const char *n, int slot) {
    return std::string(n) + "##colour" + std::to_string(slot);
  };
  const char *types[3] = {"Human", "Computer", "Off"};
  const char *colours[4] = {"Amber", "Green", "Violet", "Cyan"};

  // Every option of every row exists, and the options of one row do not overlap.
  for (int slot = 1; slot <= 4; ++slot) {
    ImVec2 lo, hi, prev_lo, prev_hi;
    for (int t = 0; t < 3; ++t) {
      EOS_REQUIRE(r.gui.bounds(type(types[t], slot), lo, hi));
      if (t != 0)
        EOS_REQUIRE(lo.x >= prev_hi.x);
      prev_lo = lo;
      prev_hi = hi;
    }
  }
  // Slot 1 is Human with name and colours; slots 2-4 are Off with neither.
  EOS_REQUIRE(r.gui.drawn(colour("Cyan", 1)) && r.gui.drawn("##name") == false);
  EOS_REQUIRE(!r.gui.drawn(colour("Green", 2)));

  // Turning slot 2 to Computer shows its colours; slots 1, 3 and 4 do not change.
  EOS_REQUIRE(r.click(type("Computer", 2)));
  EOS_REQUIRE(r.ui.setup.players[1].kind == eos::game::PlayerKind::kComputer);
  EOS_REQUIRE(r.ui.setup.players[0].kind == eos::game::PlayerKind::kHuman);
  EOS_REQUIRE(
      r.ui.setup.players[2].kind == eos::game::PlayerKind::kEmpty &&
      r.ui.setup.players[3].kind == eos::game::PlayerKind::kEmpty);
  for (const char *c : colours)
    EOS_REQUIRE(r.gui.drawn(colour(c, 2)));
  EOS_REQUIRE(!r.gui.drawn(colour("Amber", 3)));

  // A Computer slot shows its level and starts at Average; other slots show none.
  EOS_REQUIRE(r.ui.setup.players[1].level == game::ComputerLevel::kAverage);
  EOS_REQUIRE(!r.gui.drawn("Skilled##level1") && !r.gui.drawn("Skilled##level3"));
  // The five levels stand in one row, from the weakest to the strongest, within the left pane.
  const std::pair<const char *, game::ComputerLevel> levels[] = {
      {"Novice##level2", game::ComputerLevel::kNovice},
      {"Average##level2", game::ComputerLevel::kAverage},
      {"Skilled##level2", game::ComputerLevel::kSkilled},
      {"Advanced##level2", game::ComputerLevel::kAdvanced},
      {"Expert##level2", game::ComputerLevel::kExpert}};
  ImVec2 before, end;
  for (const auto &[button, level] : levels) {
    EOS_REQUIRE(r.click(button));
    EOS_REQUIRE(r.ui.setup.players[1].level == level);
    ImVec2 min, max;
    EOS_REQUIRE(r.gui.bounds(button, min, max));
    if (level != game::ComputerLevel::kNovice)
      EOS_REQUIRE(min.x >= end.x && min.y == before.y);
    before = min;
    end = max;
  }
  EOS_REQUIRE(end.x < 640.0f);

  // Off on slot 2 takes effect and hides its colours, leaving slot 1 as it was.
  EOS_REQUIRE(r.click(type("Off", 2)));
  EOS_REQUIRE(r.ui.setup.players[1].kind == eos::game::PlayerKind::kEmpty);
  EOS_REQUIRE(r.ui.setup.players[0].kind == eos::game::PlayerKind::kHuman);
  for (const char *c : colours) {
    EOS_REQUIRE(!r.gui.drawn(colour(c, 2)));
    EOS_REQUIRE(r.gui.drawn(colour(c, 1)));
  }

  // Colour: exactly one per row; a click changes only its own row.
  EOS_REQUIRE(r.click(type("Human", 3)));
  const auto before1 = r.ui.setup.players[0].color;
  EOS_REQUIRE(r.click(colour("Cyan", 3)));
  EOS_REQUIRE(r.ui.setup.players[2].color == game::PlayerColor::kCyan);
  EOS_REQUIRE(r.ui.setup.players[0].color == before1);
  EOS_REQUIRE(r.click(colour("Green", 3)));
  EOS_REQUIRE(r.ui.setup.players[2].color == game::PlayerColor::kGreen);
  EOS_REQUIRE(r.ui.setup.players[0].color == before1);

  // Slot 1 is now one of two Humans, so it may be turned Off; the last Human may not.
  EOS_REQUIRE(r.click(type("Off", 1)));
  EOS_REQUIRE(r.ui.setup.players[0].kind == eos::game::PlayerKind::kEmpty);
  r.frame();
  EOS_REQUIRE(!r.gui.click(type("Off", 3)));
  EOS_REQUIRE(!r.gui.click(type("Computer", 3)));
  EOS_REQUIRE(r.ui.setup.players[2].kind == eos::game::PlayerKind::kHuman);
  EOS_REQUIRE(setupStartable(r.ui.setup));
}

// The notes below the slots (P14 T9, T10; P15, user decision, 2026-12-23): the mission's goal where
// it has one, in all four combinations of Shuttles and Rebalanced, and with a computer in a slot,
// Shuttles ticked and Rebalanced not, that computers ignore the shuttles. The level reaches the
// game.
void check_expert_notes() {
  const std::string towards = "Computers from Average to Expert work towards this mission's goal.";
  const std::string ignore = "Computers ignore the shuttles and build at once, as in the original.";
  Rig r;
  openNewGame(r.ui);
  r.frame();
  for (const bool computer : {false, true}) {
    if (computer)
      EOS_REQUIRE(r.click("Computer##type2"));
    for (std::size_t mission = 0; mission < 7; ++mission) {
      const bool goal = mission == 1 || (mission >= 3 && mission <= 5);
      EOS_REQUIRE(r.click(std::string(eos::data::kGameStates[mission].mission.name_text)));
      EOS_REQUIRE(r.ui.setup.mission == mission);
      // Each box alone, both and neither: one box changes per step, and four steps end as begun.
      for (int i = 0; i < 4; ++i) {
        r.frame(); // the notes are above the box
        const bool shuttles = r.ui.setup.shuttles;
        const bool rebalanced = r.ui.setup.rebalanced;
        EOS_REQUIRE(r.gui.drawn(towards) == goal);
        EOS_REQUIRE(r.gui.drawn(ignore) == (computer && shuttles && !rebalanced));
        EOS_REQUIRE(
            !r.gui.drawn("With Shuttles on, computers do not work towards this mission's goal."));
        EOS_REQUIRE(!r.gui.drawn("Computers do not work towards this mission's goal."));
        EOS_REQUIRE(r.click(i % 2 == 0 ? "Shuttles" : "Rebalanced rules and modules"));
        EOS_REQUIRE(r.ui.setup.shuttles != shuttles || r.ui.setup.rebalanced != rebalanced);
      }
    }
  }
  EOS_REQUIRE(r.click("Expert##level2"));
  EOS_REQUIRE(r.click("Start"));
  EOS_REQUIRE(r.session.game().playerSetups()[1].level == game::ComputerLevel::kExpert);
  EOS_REQUIRE(r.session.game().state().play.experts[1].habits != 0);
}

// The difficulty (P15 T8): Normal in a new form, a button picks another, the line below says what
// it changes, choosing a mission keeps it, and it reaches the game.
void check_difficulty() {
  struct Case {
    const char *button;
    game::MissionDifficulty difficulty;
    const char *research;
    const char *marsRescue;
  };
  const Case cases[] = {
      {"Easy##difficulty",
       game::MissionDifficulty::kEasy,
       "People start with 400.0, computers with 200.0.",
       "People start with 2000.0, computers with 1000.0. The mission lasts 18 quarters."},
      {"Normal##difficulty",
       game::MissionDifficulty::kNormal,
       "Everybody starts with 200.0.",
       "Everybody starts with 1000.0. The mission lasts 16 quarters."},
      {"Hard##difficulty",
       game::MissionDifficulty::kHard,
       "People start with 150.0, computers with 200.0.",
       "Everybody starts with 1000.0. The mission lasts 14 quarters."}};
  EOS_REQUIRE(newSetupForm().difficulty == game::MissionDifficulty::kNormal);
  for (const auto &c : cases) {
    Rig r;
    openNewGame(r.ui);
    r.ui.setup.seed = 0;
    r.frame();
    EOS_REQUIRE(r.click("Hard##difficulty")); // so that Normal is a change too
    EOS_REQUIRE(r.click(c.button));
    EOS_REQUIRE(r.ui.setup.difficulty == c.difficulty);
    EOS_REQUIRE(r.gui.drawn(c.research));
    EOS_REQUIRE(r.click("Mars Rescue"));
    EOS_REQUIRE(r.ui.setup.difficulty == c.difficulty);
    EOS_REQUIRE(r.gui.drawn(c.marsRescue));
    EOS_REQUIRE(r.click("Start"));
    EOS_REQUIRE(r.session.game().state().play.difficulty == c.difficulty);
  }
}

// The technology growth box (P12 T22): ticked in a new form, a click unticks it, the value
// reaches SetupGame and the game, and choosing a mission keeps it.
void check_testing_box() {
  const std::string label = "Technology growth uses each technology's own spread";
  EOS_REQUIRE(newSetupForm().ownTechnologySpread);
  EOS_REQUIRE(setupGameOf(newSetupForm()).ownTechnologySpread);
  Rig r;
  openNewGame(r.ui);
  r.ui.setup.seed = 0;
  r.frame();
  EOS_REQUIRE(r.gui.drawn("Changed from the original (untick to play as the original)"));
  EOS_REQUIRE(r.click(label));
  EOS_REQUIRE(!r.ui.setup.ownTechnologySpread);
  EOS_REQUIRE(r.click("Shuttle!"));
  EOS_REQUIRE(r.ui.setup.mission == 2 && !r.ui.setup.ownTechnologySpread);
  EOS_REQUIRE(r.click("Research"));
  EOS_REQUIRE(r.ui.setup.mission == 0 && !r.ui.setup.ownTechnologySpread);
  EOS_REQUIRE(r.click("Start"));
  EOS_REQUIRE(count<game::SetupGame>(r.emitted) == 1);
  EOS_REQUIRE(!std::get<game::SetupGame>(r.emitted.back()).ownTechnologySpread);
  EOS_REQUIRE(!r.session.game().state().play.own_technology_spread);
}

// Clicks the seed field and types; AutoSelectAll makes the text replace the old value.
void typeSeed(Rig &r, const char *text) {
  EOS_REQUIRE(r.click("Seed"));
  ImGui::GetIO().AddInputCharactersUTF8(text);
  for (int i = 0; i < 3; ++i)
    r.frame();
}

void check_seed_field() {
  // Each opening from the Title draws a new seed (all 8 equal has probability 2^-112).
  Rig r;
  bool differ = false;
  r.frame();
  EOS_REQUIRE(r.click("New Game"));
  const auto first = r.ui.setup.seed;
  for (int i = 0; i < 7; ++i) {
    EOS_REQUIRE(r.click("Back"));
    EOS_REQUIRE(r.click("New Game"));
    differ = differ || r.ui.setup.seed != first;
  }
  EOS_REQUIRE(differ);
  EOS_REQUIRE(newSetupForm().seed == 0);

  // The field takes digits only and stops at 65535.
  r.frame();
  EOS_REQUIRE(r.gui.drawn("Seed"));
  typeSeed(r, "1234");
  EOS_REQUIRE(r.ui.setup.seed == 1234);
  EOS_REQUIRE(r.click("Research")); // leaves the field
  typeSeed(r, "-4x2");
  EOS_REQUIRE(r.ui.setup.seed == 42);
  EOS_REQUIRE(r.click("Research"));
  typeSeed(r, "65535");
  EOS_REQUIRE(r.ui.setup.seed == 65535);
  EOS_REQUIRE(r.click("Research"));
  typeSeed(r, "70000");
  EOS_REQUIRE(r.ui.setup.seed == 65535);
  EOS_REQUIRE(r.click("Research"));
  typeSeed(r, "99999999999999");
  EOS_REQUIRE(r.ui.setup.seed == 65535);
  EOS_REQUIRE(eos::imgui::parseSeed("") == 0 && eos::imgui::parseSeed("65536") == 65535);
  EOS_REQUIRE(r.click("Research"));
  typeSeed(r, "4711");

  // The form's seed is the game's.
  EOS_REQUIRE(r.click("Start"));
  EOS_REQUIRE(r.ui.screen == Screen::Gameplay);
  EOS_REQUIRE(r.session.game().rngSeed() == 4711);
  EOS_REQUIRE(r.session.game().state().play.seed == 4711);
}

// The same seed gives the same whole game, another seed other dice; save, load and
// Restart keep the seed and the state.
void check_seed_game() {
  const auto start = [](app::GameSession &session, std::uint16_t seed) {
    UiState ui;
    openNewGame(ui);
    ui.setup.seed = seed;
    setSlotType(ui.setup, 1, eos::game::PlayerKind::kComputer);
    Intents out;
    out.list.push_back(setupGameOf(ui.setup));
    const auto outcomes = session.apply(out);
    EOS_REQUIRE(outcomes.size() == 1 && outcomes[0].accepted);
  };
  // Not every pair of seeds ends New Game on different generator states: it draws a
  // varying number of times, so neighbouring seeds often meet (4711 and 4712 do).
  app::GameSession a, same, other;
  start(a, 4711);
  start(same, 4711);
  start(other, 100);
  const auto initial = a.save();
  EOS_REQUIRE(static_cast<bool>(initial));
  EOS_REQUIRE(same.save().blob == initial.blob);
  EOS_REQUIRE(a.game().state().random.state() == same.game().state().random.state());
  EOS_REQUIRE(a.game().state().random.state() != other.game().state().random.state());

  app::GameSession loaded;
  EOS_REQUIRE(loaded.load(initial.blob).accepted);
  EOS_REQUIRE(loaded.game().rngSeed() == 4711);
  EOS_REQUIRE(loaded.save().blob == initial.blob);

  EOS_REQUIRE(a.apply(app::Intent{nextQuarter()}).accepted);
  EOS_REQUIRE(a.save().blob != initial.blob);
  EOS_REQUIRE(a.apply(app::Intent{app::RestartMission{}}).accepted);
  EOS_REQUIRE(a.game().rngSeed() == 4711);
  EOS_REQUIRE(a.save().blob == initial.blob);
}

} // namespace

// The whole front end, so that the News modal is drawn and Esc is the real key.
struct App {
  eos::imgui::Headless gui{1280, 720};
  app::GameSession session;
  UiState ui;

  void frames(int n) {
    for (int i = 0; i < n; ++i) {
      Intents out;
      gui.frame([&] { host::drawFrame(session.game(), ui, out); });
      if (!out.list.empty())
        afterOutcomes(ui, session.apply(out), session.game());
    }
  }

  bool click(const std::string &label) {
    frames(1);
    if (!gui.click(label))
      return false;
    frames(4);
    return true;
  }

  void esc() {
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, true);
    frames(1);
    ImGui::GetIO().AddKeyEvent(ImGuiKey_Escape, false);
    frames(3);
  }

  void newGame() {
    openNewGame(ui);
    ui.setup.seed = 0;
    frames(2);
    EOS_REQUIRE(click("Start"));
    EOS_REQUIRE(ui.screen == Screen::Gameplay && ui.modal == Modal::Briefing);
    frames(2);
  }

  // The News modal is open at item 1 and drawn.
  void requireNews() {
    frames(2);
    EOS_REQUIRE(ui.modal == Modal::News && ui.newsItem == 0);
    const auto pages = game::queries::newsPages(session.game());
    EOS_REQUIRE(!pages.empty());
    EOS_REQUIRE(gui.drawn(pages.front().quarter) && gui.drawn(pages.front().topic));
    EOS_REQUIRE(!gui.drawn("Begin"));
  }

  void requireNoModal() {
    frames(3);
    EOS_REQUIRE(ui.modal == Modal::None);
    EOS_REQUIRE(!gui.drawn("Exit News") && !gui.drawn("Begin"));
  }
};

// Closing the mission briefing opens the first settlement's news (kb/notes/news.md 4.1).
void check_news_after_briefing() {
  { // a new game: Begin; then a restart
    App a;
    a.newGame();
    a.ui.newsItem = 3;
    EOS_REQUIRE(a.click("Begin"));
    a.requireNews();
    EOS_REQUIRE(a.click("Exit News"));
    a.requireNoModal();

    Intents restart;
    restart.list.push_back(RestartMission{});
    afterOutcomes(a.ui, a.session.apply(restart), a.session.game());
    a.frames(2);
    EOS_REQUIRE(a.ui.modal == Modal::Briefing);
    a.ui.newsItem = 3;
    EOS_REQUIRE(a.click("Begin"));
    a.requireNews();
  }
  { // a new game: Esc
    App a;
    a.newGame();
    a.ui.newsItem = 3;
    a.esc();
    a.requireNews();
    a.esc();
    a.requireNoModal();
  }
  { // a load has no briefing and no news
    App a;
    a.newGame();
    afterOutcome(a.ui, a.session.load(a.session.save().blob), a.session.game());
    a.requireNoModal();
  }
  { // an empty news queue: nothing opens
    App a;
    a.newGame();
    eos::state::GameState state;
    EOS_REQUIRE(static_cast<bool>(eos::state::load(state, a.session.save().blob)));
    state.news.clear();
    const auto saved = eos::state::save(state);
    EOS_REQUIRE(static_cast<bool>(saved));
    EOS_REQUIRE(a.session.load(saved.blob).accepted);
    EOS_REQUIRE(game::queries::newsPages(a.session.game()).empty());
    a.ui.modal = Modal::Briefing;
    a.frames(2);
    EOS_REQUIRE(a.click("Begin"));
    a.requireNoModal();
    a.ui.modal = Modal::Briefing;
    a.frames(2);
    a.esc();
    a.requireNoModal();
  }
  { // Quit and then Cancel goes back to the briefing, and closing it opens the news
    App a;
    a.newGame();
    requestQuit(a.ui);
    a.frames(2);
    EOS_REQUIRE(a.ui.modal == Modal::ConfirmQuit);
    EOS_REQUIRE(a.click("Cancel"));
    EOS_REQUIRE(a.ui.modal == Modal::Briefing);
    a.frames(2);
    EOS_REQUIRE(a.click("Begin"));
    a.requireNews();
  }
  { // the Encyclopedia's briefing page opens no news
    App a;
    a.newGame();
    EOS_REQUIRE(a.click("Begin"));
    EOS_REQUIRE(a.click("Exit News"));
    EOS_REQUIRE(a.click("Encyclopedia"));
    a.frames(2);
    EOS_REQUIRE(a.click("Missions"));
    EOS_REQUIRE(a.gui.drawn("Briefing"));
    a.esc();
    a.requireNoModal();
  }
}

int main() {
  check_news_after_briefing();
  check_seed_field();
  check_seed_game();
  check_player_rows();
  check_title_and_options();
  check_start_and_briefing();
  check_start_disabled();
  check_mission_rules();
  check_expert_notes();
  check_difficulty();
  check_testing_box();
  return 0;
}
