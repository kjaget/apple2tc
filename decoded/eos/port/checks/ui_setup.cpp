// The title, the New Game form, the briefing and the news that follow (P11 T8).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <iterator>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "../data/generated/records.hpp"
#include "../frontend/imgui/Widgets.hpp"
#include "../game/GameConstants.hpp"
#include "../game/queries/News.hpp"
#include "../game/queries/Texts.hpp"
#include "UiFixture.hpp"

namespace {

namespace fe = eos::frontend;
namespace app = eos::app;
namespace game = eos::game;
namespace q = eos::game::queries;
using eos::checks::Setting;
using eos::checks::UiFixture;
using game::ComputerLevel;
using game::MissionDifficulty;
using game::PlayerColor;
using game::PlayerKind;

constexpr std::size_t kMissions = 7;
const char *const kTypes[] = {"Human", "Computer", "Off"};
const char *const kColours[] = {"Amber", "Green", "Violet", "Cyan"};
const char *const kLevels[] = {"Novice", "Average", "Skilled", "Advanced", "Expert"};
const std::string kGrowth = "Technology growth uses each technology's own spread";
const std::string kRebalanced = "Rebalanced rules and modules";

std::string missionName(std::size_t mission) {
  return std::string(eos::data::kGameStates[mission].mission.name_text);
}
std::string type(const char *name, int slot) {
  return std::string(name) + "##type" + std::to_string(slot);
}
std::string colour(const char *name, int slot) {
  return std::string(name) + "##colour" + std::to_string(slot);
}
std::string level(const char *name, int slot) {
  return std::string(name) + "##level" + std::to_string(slot);
}

template <class T>
std::size_t count(const UiFixture &f) {
  return static_cast<std::size_t>(std::count_if(f.sent.begin(), f.sent.end(), [](const auto &one) {
    return std::holds_alternative<T>(one.intent);
  }));
}

struct Rect {
  ImVec2 lo, hi;
};
Rect at(const UiFixture &f, const std::string &label) {
  Rect r;
  EOS_REQUIRE(f.headless.bounds(label, r.lo, r.hi));
  return r;
}

// The form as New Game on the title opens it, but for the seed.
void openForm(UiFixture &f) {
  EOS_REQUIRE(f.click("New Game") && f.ui.screen == fe::Screen::NewGameSetup);
  f.ui.setup.seed = 0;
  f.frames(2);
}

// A new game with its briefing still open.
void newGame(UiFixture &f) {
  openForm(f);
  EOS_REQUIRE(f.click("Start"));
  EOS_REQUIRE(f.ui.screen == fe::Screen::Gameplay && f.ui.modal == fe::Modal::Briefing);
}

void checkTitle(const Setting &setting) {
  UiFixture f(setting);
  EOS_REQUIRE(f.drawn(eos::skin::kName.text) && f.drawn(eos::skin::kName.tag));
  // The keys share one width and one edge, stand one below the other and are all on the screen.
  Rect before{};
  for (const char *label : {"New Game", "Load Game", "Network Game", "Options", "Quit"}) {
    EOS_REQUIRE(f.enabled(label));
    const Rect key = at(f, label);
    EOS_REQUIRE(
        key.lo.x >= 0 && key.hi.x <= static_cast<float>(setting.width) &&
        key.hi.y <= static_cast<float>(setting.height));
    EOS_REQUIRE(key.lo.y > before.hi.y);
    if (before.hi.x > 0)
      EOS_REQUIRE(
          std::fabs(key.lo.x - before.lo.x) < 1.0f && std::fabs(key.hi.x - before.hi.x) < 1.0f);
    before = key;
  }

  EOS_REQUIRE(f.click("Options") && f.ui.modal == fe::Modal::Options && f.enabled("Close"));
  // A dialog stands in the middle, and what is behind it cannot be pressed.
  EOS_REQUIRE(!f.click("Options") || f.ui.modal == fe::Modal::Options);
  EOS_REQUIRE(f.click("Close") && f.ui.modal == fe::Modal::None);

  // The program does what Load Game and Quit ask for.
  EOS_REQUIRE(
      f.click("Load Game") && count<fe::LoadRequested>(f) == 1 && f.ui.screen == fe::Screen::Title);
  EOS_REQUIRE(f.click("Quit") && count<fe::Quit>(f) == 1 && f.sent.size() == 2);
}

// The missions, and the briefing of the chosen one.
void checkMissions(const Setting &setting) {
  UiFixture f(setting);
  openForm(f);
  for (const char *heading : {"MISSION", "DIFFICULTY", "RULES", "PLAYERS"})
    EOS_REQUIRE(f.drawn(heading) && !f.enabled(heading));
  EOS_REQUIRE(
      missionName(0) == "Research" && missionName(1) == "Dry Dock" && missionName(2) == "Shuttle!");
  // One below the other, between their heading and the next one, and left of the players.
  float edge = at(f, "MISSION").hi.y;
  for (std::size_t m = 0; m < kMissions; ++m) {
    EOS_REQUIRE(f.enabled(missionName(m)));
    const Rect row = at(f, missionName(m));
    EOS_REQUIRE(row.lo.y >= edge && row.lo.x >= 0 && row.hi.x < at(f, "PLAYERS").lo.x);
    EOS_REQUIRE(row.lo.x == at(f, missionName(0)).lo.x && row.hi.x == at(f, missionName(0)).hi.x);
    edge = row.hi.y;
  }
  EOS_REQUIRE(edge < at(f, "DIFFICULTY").lo.y);

  for (const std::size_t m :
       {std::size_t{1},
        std::size_t{2},
        std::size_t{3},
        std::size_t{4},
        std::size_t{5},
        std::size_t{6},
        std::size_t{0}}) {
    EOS_REQUIRE(f.click(missionName(m)) && f.ui.setup.mission == m);
    const auto &form = f.ui.setup;
    // The briefing stands between the two sides.
    const auto lines = q::missionBriefing(m, form.rebalanced, form.difficulty, form.shuttles);
    EOS_REQUIRE(!lines.empty());
    for (const auto &line : lines) {
      EOS_REQUIRE(f.drawn(line));
      EOS_REQUIRE(
          at(f, line).lo.x >= at(f, missionName(m)).hi.x &&
          at(f, line).hi.x <= at(f, "PLAYERS").lo.x);
    }
    for (std::size_t other = 0; other < kMissions; ++other) {
      if (other != m)
        EOS_REQUIRE(!f.drawn(
            q::missionBriefing(other, form.rebalanced, form.difficulty, form.shuttles).front()));
    }
    // What it takes, and how long.
    const auto facts = q::missionFacts(m, form.difficulty, form.rebalanced, form.shuttles);
    const unsigned goal = facts.missionGoal != 0 ? facts.missionGoal : facts.techGoal;
    EOS_REQUIRE(
        f.drawn("GOAL") && f.drawn(goal != 0 ? std::to_string(goal) + " points" : "Most points"));
    EOS_REQUIRE(
        f.drawn("LENGTH") &&
        f.drawn(facts.quarters != 0 ? std::to_string(facts.quarters) + " quarters" : "No limit"));
    EOS_REQUIRE(f.drawn("ENDS") && f.drawn(facts.people.format()));
    // The original's summary of the finished form is not repeated here.
    EOS_REQUIRE(!f.drawn("You have started the " + missionName(m) + " Mission."));
    for (const auto &line : q::missionProfile(m))
      EOS_REQUIRE(!f.drawn(line));
  }
}

// Start, and the letter with the mission after it.
void checkStart(const Setting &setting) {
  UiFixture f(setting);
  openForm(f);
  EOS_REQUIRE(
      f.enabled("Start") && f.click(type("Computer", 2)) &&
      f.ui.setup.players[1].name == "Apple 2");
  EOS_REQUIRE(
      f.click("Start") && count<game::SetupGame>(f) == 1 && f.sent.size() == 1 &&
      f.sent.back().accepted);
  EOS_REQUIRE(f.ui.screen == fe::Screen::Gameplay && f.ui.modal == fe::Modal::Briefing);
  // The computer starts at Average; the person's level is saved as Novice.
  EOS_REQUIRE(f.game().playerSetups()[1].level == ComputerLevel::kAverage);
  EOS_REQUIRE(f.game().playerSetups()[0].level == ComputerLevel::kNovice);

  // The letter: the game's lines run together to paragraphs, each of them whole, then who writes.
  const auto letter = q::briefingLetter();
  EOS_REQUIRE(letter.size() > 2);
  std::vector<std::string> paragraphs(1);
  for (std::size_t i = 0; i + 2 < letter.size(); ++i) {
    std::string line(letter[i]);
    while (!line.empty() && line.back() == ' ')
      line.pop_back();
    paragraphs.back() += (paragraphs.back().empty() ? "" : " ") + line;
    if (!line.empty() && line.back() == '.')
      paragraphs.emplace_back();
  }
  if (paragraphs.back().empty())
    paragraphs.pop_back();
  EOS_REQUIRE(paragraphs.size() > 1 && f.drawn("MESSAGE FROM EOS CENTRAL"));
  float edge = at(f, "EARTH ORBIT STATIONS").hi.y;
  paragraphs.emplace_back(letter[letter.size() - 2]);
  paragraphs.emplace_back(letter.back());
  for (const auto &paragraph : paragraphs) {
    EOS_REQUIRE(f.drawn(paragraph) && at(f, paragraph).lo.y >= edge);
    edge = at(f, paragraph).hi.y;
  }
  EOS_REQUIRE(edge < static_cast<float>(setting.height));
  // The mission beside it, down to the key.
  const auto &play = f.game().state().play;
  EOS_REQUIRE(f.enabled("Begin"));
  edge = 0;
  for (const auto &line : q::missionBriefing(0, play.rebalanced, play.difficulty, play.shuttles)) {
    EOS_REQUIRE(
        f.drawn(line) && at(f, line).lo.y >= edge &&
        at(f, line).lo.x > at(f, paragraphs.front()).hi.x);
    edge = at(f, line).hi.y;
  }
  EOS_REQUIRE(edge < at(f, "Begin").lo.y);
  EOS_REQUIRE(f.click("Begin") && f.ui.modal == fe::Modal::News);
}

// Start needs a person, and a name for everybody.
void checkStartOff(const Setting &setting) {
  UiFixture f(setting);
  openForm(f);
  EOS_REQUIRE(!f.drawn("At least one player must be Human."));
  fe::setSlotType(f.ui.setup, 0, PlayerKind::kEmpty);
  f.frames(2);
  EOS_REQUIRE(f.drawn("Start") && !f.enabled("Start") && !fe::setupStartable(f.ui.setup));
  EOS_REQUIRE(f.drawn("At least one player must be Human."));
  // Only computers cannot begin either.
  EOS_REQUIRE(f.click(type("Computer", 2)) && f.drawn("Start") && !f.enabled("Start"));
  EOS_REQUIRE(f.drawn("At least one player must be Human."));
  EOS_REQUIRE(
      f.click(type("Human", 1)) && f.enabled("Start") &&
      !f.drawn("At least one player must be Human."));
  f.ui.setup.players[0].name.clear();
  f.frames(2);
  EOS_REQUIRE(!f.enabled("Start") && f.drawn("Every player needs a name."));

  // The name that is typed is the player's, cut where the game has no more room.
  const Rect kind = at(f, type("Human", 1)), dot = at(f, colour("Amber", 1));
  f.clickAt(ImVec2(kind.lo.x, (dot.lo.y + dot.hi.y) * 0.5f));
  f.type("Ada of the Orbit Works");
  EOS_REQUIRE(
      f.ui.setup.players[0].name ==
      std::string("Ada of the Orbit Works").substr(0, game::constants::kPlayerNameLength));
  EOS_REQUIRE(f.enabled("Start") && !f.drawn("Every player needs a name.") && f.sent.empty());
  EOS_REQUIRE(f.click("Start") && f.game().playerSetups()[0].name == f.ui.setup.players[0].name);
}

// A mission brings its own rules, and a rule that is changed is in the game.
void checkRules(const Setting &setting) {
  UiFixture f(setting);
  openForm(f);
  const auto &form = f.ui.setup;
  EOS_REQUIRE(
      f.click("Shuttle!") && form.mission == 2 && form.shuttles && form.sponsors && form.ads);
  EOS_REQUIRE(
      f.click("Research") && form.mission == 0 && !form.shuttles && !form.sponsors && !form.ads);
  EOS_REQUIRE(f.click("Shuttles") && form.shuttles && !form.sponsors && !form.ads);
  EOS_REQUIRE(f.click("Start") && count<game::SetupGame>(f) == 1);
  const auto &sent = std::get<game::SetupGame>(f.sent.back().intent);
  EOS_REQUIRE(sent.mission == 0 && sent.shuttles && !sent.sponsors && !sent.ads);
  EOS_REQUIRE(f.game().ruleFlags().shuttles);
}

// The four places at the table.
void checkPlayers(const Setting &setting) {
  UiFixture f(setting);
  openForm(f);
  const auto &players = f.ui.setup.players;
  // The kinds of each stand side by side, and the places one below the other.
  float edge = at(f, "PLAYERS").hi.y;
  for (int slot = 1; slot <= 4; ++slot) {
    float x = 0;
    for (const char *name : kTypes) {
      const Rect key = at(f, type(name, slot));
      EOS_REQUIRE(key.lo.x >= x && key.lo.y >= edge);
      x = key.hi.x;
    }
    edge = at(f, type("Off", slot)).hi.y;
  }
  // Slot 1 is Human, with colours; the others are Off, without.
  EOS_REQUIRE(players[0].kind == PlayerKind::kHuman && f.enabled(colour("Cyan", 1)));
  EOS_REQUIRE(
      !f.drawn(colour("Green", 2)) && !f.enabled(type("Off", 1)) &&
      !f.enabled(type("Computer", 1)));

  // A computer in slot 2 changes no other slot.
  EOS_REQUIRE(f.click(type("Computer", 2)) && players[1].kind == PlayerKind::kComputer);
  EOS_REQUIRE(
      players[0].kind == PlayerKind::kHuman && players[2].kind == PlayerKind::kEmpty &&
      players[3].kind == PlayerKind::kEmpty);
  for (const char *name : kColours)
    EOS_REQUIRE(f.enabled(colour(name, 2)) && !f.drawn(colour(name, 3)));

  // It has a level, at first Average; nobody else has one. The five stand in one row, from the
  // weakest to the strongest, on the screen.
  EOS_REQUIRE(players[1].level == ComputerLevel::kAverage);
  EOS_REQUIRE(!f.drawn(level("Skilled", 1)) && !f.drawn(level("Skilled", 3)));
  Rect before{};
  for (std::size_t l = 0; l < std::size(kLevels); ++l) {
    EOS_REQUIRE(f.click(level(kLevels[l], 2)) && players[1].level == static_cast<ComputerLevel>(l));
    const Rect key = at(f, level(kLevels[l], 2));
    if (l != 0)
      EOS_REQUIRE(key.lo.x >= before.hi.x && key.hi.y == before.hi.y);
    before = key;
  }
  EOS_REQUIRE(before.hi.x <= static_cast<float>(setting.width));
  // Back over the ones below it as well.
  EOS_REQUIRE(f.click(level("Novice", 2)) && players[1].level == ComputerLevel::kNovice);

  EOS_REQUIRE(
      f.click(type("Off", 2)) && players[1].kind == PlayerKind::kEmpty &&
      players[0].kind == PlayerKind::kHuman);
  for (const char *name : kColours)
    EOS_REQUIRE(!f.drawn(colour(name, 2)) && f.enabled(colour(name, 1)));
  EOS_REQUIRE(!f.drawn(level("Novice", 2)));

  // A colour is that of its own place only.
  EOS_REQUIRE(f.click(type("Human", 3)));
  const auto first = players[0].color;
  for (std::size_t k = 0; k < std::size(kColours); ++k)
    EOS_REQUIRE(
        f.click(colour(kColours[k], 3)) && players[2].color == static_cast<PlayerColor>(k) &&
        players[0].color == first);

  // Now slot 1 is one of two and can leave; the last person cannot.
  EOS_REQUIRE(f.click(type("Off", 1)) && players[0].kind == PlayerKind::kEmpty);
  EOS_REQUIRE(
      !f.enabled(type("Off", 3)) && !f.enabled(type("Computer", 3)) && f.enabled(type("Human", 3)));
  EOS_REQUIRE(
      players[2].kind == PlayerKind::kHuman && fe::setupStartable(f.ui.setup) &&
      f.enabled("Start"));
}

// The notes below the briefing (P14 T9, T10; P15, user decision, 2026-12-23): the mission's goal
// where it has one, in all four combinations of Shuttles and Rebalanced; and with a computer in a
// slot, Shuttles on and Rebalanced off, that computers ignore the shuttles. The level reaches the
// game.
void checkNotes(const Setting &setting) {
  const std::string towards = "Computers from Average to Expert work towards this mission's goal.";
  const std::string ignore = "Computers ignore the shuttles and build at once, as in the original.";
  UiFixture f(setting);
  openForm(f);
  const auto &form = f.ui.setup;
  for (const bool computer : {false, true}) {
    if (computer)
      EOS_REQUIRE(f.click(type("Computer", 2)));
    for (std::size_t mission = 0; mission < kMissions; ++mission) {
      const bool goal = mission == 1 || (mission >= 3 && mission <= 5);
      EOS_REQUIRE(f.click(missionName(mission)) && form.mission == mission);
      // Each rule alone, both and neither: one changes per step, and four steps end as begun.
      for (int i = 0; i < 4; ++i) {
        const bool shuttles = form.shuttles, rebalanced = form.rebalanced;
        EOS_REQUIRE(f.drawn(towards) == goal);
        EOS_REQUIRE(f.drawn(ignore) == (computer && shuttles && !rebalanced));
        EOS_REQUIRE(
            !f.drawn("With Shuttles on, computers do not work towards this mission's goal."));
        EOS_REQUIRE(!f.drawn("Computers do not work towards this mission's goal."));
        EOS_REQUIRE(f.click(i % 2 == 0 ? "Shuttles" : kRebalanced));
        EOS_REQUIRE(
            (form.shuttles != shuttles) == (i % 2 == 0) &&
            (form.rebalanced != rebalanced) == (i % 2 == 1));
      }
    }
  }
  EOS_REQUIRE(f.click(level("Expert", 2)) && f.click("Start"));
  EOS_REQUIRE(
      f.game().playerSetups()[1].level == ComputerLevel::kExpert &&
      f.game().state().play.experts[1].habits != 0);
}

// The difficulty (P15 T8): Normal in a new form; the line below says what it changes; another
// mission keeps it; it is in the game.
void checkDifficulty(const Setting &setting) {
  struct Case {
    const char *key;
    MissionDifficulty difficulty;
    const char *research, *marsRescue;
  };
  const Case cases[] = {
      {"Easy##difficulty",
       MissionDifficulty::kEasy,
       "People start with 400.0, computers with 200.0.",
       "People start with 2000.0, computers with 1000.0. The mission lasts 18 quarters."},
      {"Normal##difficulty",
       MissionDifficulty::kNormal,
       "Everybody starts with 200.0.",
       "Everybody starts with 1000.0. The mission lasts 16 quarters."},
      {"Hard##difficulty",
       MissionDifficulty::kHard,
       "People start with 150.0, computers with 200.0.",
       "Everybody starts with 1000.0. The mission lasts 14 quarters."}};
  EOS_REQUIRE(fe::newSetupForm().difficulty == MissionDifficulty::kNormal);
  for (const auto &c : cases) {
    UiFixture f(setting);
    openForm(f);
    EOS_REQUIRE(f.click("Hard##difficulty")); // so that Normal is a change too
    EOS_REQUIRE(f.click(c.key) && f.ui.setup.difficulty == c.difficulty && f.drawn(c.research));
    EOS_REQUIRE(
        f.click("Mars Rescue") && f.ui.setup.difficulty == c.difficulty && f.drawn(c.marsRescue));
    EOS_REQUIRE(f.click("Start") && f.game().state().play.difficulty == c.difficulty);
  }
}

// The two changes from the original: on in a new form (P12 T22), another mission keeps them, and
// they are in the game.
void checkChanges(const Setting &setting) {
  const auto fresh = fe::newSetupForm();
  EOS_REQUIRE(fresh.ownTechnologySpread && fe::setupGameOf(fresh).ownTechnologySpread);
  EOS_REQUIRE(fresh.rebalanced && fe::setupGameOf(fresh).rebalanced);
  UiFixture f(setting);
  openForm(f);
  const auto &form = f.ui.setup;
  EOS_REQUIRE(
      f.drawn("CHANGED FROM THE ORIGINAL") && f.drawn("Switch off to play as the original.") &&
      f.drawn("Own growth for each technology"));
  EOS_REQUIRE(f.click(kGrowth) && !form.ownTechnologySpread && form.rebalanced);
  EOS_REQUIRE(f.click("Shuttle!") && form.mission == 2 && !form.ownTechnologySpread);
  EOS_REQUIRE(f.click("Research") && form.mission == 0 && !form.ownTechnologySpread);
  EOS_REQUIRE(f.click(kRebalanced) && !form.rebalanced && !form.ownTechnologySpread);
  f.pointAt(kRebalanced); // what it changes is in its tip
  f.frames(3);
  EOS_REQUIRE(f.tip());
  EOS_REQUIRE(f.click("Start") && count<game::SetupGame>(f) == 1);
  const auto &sent = std::get<game::SetupGame>(f.sent.back().intent);
  EOS_REQUIRE(!sent.ownTechnologySpread && !sent.rebalanced);
  EOS_REQUIRE(!f.game().state().play.own_technology_spread && !f.game().state().play.rebalanced);
}

// All of the form at once: what is pressed there is in the game that begins.
void checkWholeForm(const Setting &setting) {
  UiFixture f(setting);
  openForm(f);
  const auto &form = f.ui.setup;
  EOS_REQUIRE(
      f.click("Easy##difficulty") && f.click(type("Computer", 2)) && f.click(type("Computer", 4)));
  EOS_REQUIRE(f.click(level("Novice", 2)) && f.click(level("Advanced", 4)));
  const bool violet = form.players[0].color == PlayerColor::kViolet;
  EOS_REQUIRE(f.click(colour(violet ? "Cyan" : "Violet", 1)));
  for (const std::string &rule :
       {std::string("Shuttles"), std::string("Sponsors"), std::string("Ads"), kGrowth, kRebalanced})
    EOS_REQUIRE(f.click(rule));
  EOS_REQUIRE(
      form.shuttles && form.sponsors && form.ads && !form.ownTechnologySpread && !form.rebalanced);
  EOS_REQUIRE(f.click("Ads") && !form.ads); // off again
  EOS_REQUIRE(f.click("##newSeed") && form.seed != 0);
  const auto seed = form.seed;

  EOS_REQUIRE(f.click("Start") && f.ui.modal == fe::Modal::Briefing);
  const auto &play = f.game().state().play;
  EOS_REQUIRE(
      f.game().mission() == 0 && play.difficulty == MissionDifficulty::kEasy && play.seed == seed);
  EOS_REQUIRE(
      play.shuttles && play.sponsors && !play.ads && !play.own_technology_spread &&
      !play.rebalanced);
  const auto &setups = f.game().playerSetups();
  EOS_REQUIRE(
      setups[0].kind == PlayerKind::kHuman &&
      setups[0].color == (violet ? PlayerColor::kCyan : PlayerColor::kViolet));
  EOS_REQUIRE(setups[1].kind == PlayerKind::kComputer && setups[1].level == ComputerLevel::kNovice);
  EOS_REQUIRE(setups[2].kind == PlayerKind::kEmpty);
  EOS_REQUIRE(
      setups[3].kind == PlayerKind::kComputer && setups[3].level == ComputerLevel::kAdvanced);
}

// A press into the field marks what is there, so that the text takes its place.
void typeSeed(UiFixture &f, const char *characters) {
  EOS_REQUIRE(f.click("Seed"));
  ImGui::GetIO().AddInputCharactersUTF8(characters);
  f.frames(3);
}

void checkSeedField(const Setting &setting) {
  // Each opening from the title draws a new seed (all 8 equal has the probability 2^-112).
  UiFixture f(setting);
  bool differ = false;
  EOS_REQUIRE(f.click("New Game"));
  const auto &form = f.ui.setup;
  const auto first = form.seed;
  for (int i = 0; i < 7; ++i) {
    EOS_REQUIRE(f.click("Back") && f.ui.screen == fe::Screen::Title && f.click("New Game"));
    differ = differ || form.seed != first;
  }
  EOS_REQUIRE(differ && fe::newSetupForm().seed == 0);

  // The field takes digits only and stops at 65535.
  const std::pair<const char *, std::uint16_t> cases[] = {
      {"1234", 1234},
      {"-4x2", 42},
      {"65535", 65535},
      {"70000", 65535},
      {"99999999999999", 65535},
      {"4711", 4711}};
  for (const auto &[characters, seed] : cases) {
    typeSeed(f, characters);
    EOS_REQUIRE(form.seed == seed);
    if (seed != 4711)
      EOS_REQUIRE(f.click("Research") && form.seed == seed); // leaves the field
  }
  EOS_REQUIRE(eos::imgui::parseSeed("") == 0 && eos::imgui::parseSeed("65536") == 65535);

  // The form's seed is the game's.
  EOS_REQUIRE(f.click("Start") && f.ui.screen == fe::Screen::Gameplay);
  EOS_REQUIRE(f.game().rngSeed() == 4711 && f.game().state().play.seed == 4711);
}

// The same seed gives the same whole game, another seed other dice; save, load and
// Restart keep the seed and the state.
void checkSeedGame() {
  const auto start = [](app::GameSession &session, std::uint16_t seed) {
    fe::UiState ui;
    fe::openNewGame(ui);
    ui.setup.seed = seed;
    fe::setSlotType(ui.setup, 1, PlayerKind::kComputer);
    fe::Intents out;
    out.list.push_back(fe::setupGameOf(ui.setup));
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

  EOS_REQUIRE(a.apply(app::Intent{fe::nextQuarter()}).accepted);
  EOS_REQUIRE(a.save().blob != initial.blob);
  EOS_REQUIRE(a.apply(app::Intent{app::RestartMission{}}).accepted);
  EOS_REQUIRE(a.game().rngSeed() == 4711);
  EOS_REQUIRE(a.save().blob == initial.blob);
}

// Closing the briefing opens the first settlement's news (kb/notes/news.md 4.1), at their first
// item whatever was read before.
void checkNewsAfterBriefing(const Setting &setting) {
  const auto nothingOpen = [](UiFixture &f) {
    f.frames(3);
    return f.ui.modal == fe::Modal::None && !f.drawn("Exit News") && !f.drawn("Begin");
  };
  const auto news = [](UiFixture &f) { return f.newsShown(0) && !f.drawn("Begin"); };
  { // a new game: Begin; then a restart
    UiFixture f(setting);
    newGame(f);
    f.ui.newsItem = 3;
    EOS_REQUIRE(f.click("Begin") && news(f));
    EOS_REQUIRE(f.click("Exit News") && nothingOpen(f));
    f.send(fe::RestartMission{});
    f.frames(6);
    EOS_REQUIRE(f.ui.modal == fe::Modal::Briefing);
    f.ui.newsItem = 3;
    EOS_REQUIRE(f.click("Begin") && news(f));
  }
  { // a new game: Esc
    UiFixture f(setting);
    newGame(f);
    f.ui.newsItem = 3;
    f.key(ImGuiKey_Escape);
    f.frames(3);
    EOS_REQUIRE(news(f));
    f.key(ImGuiKey_Escape);
    EOS_REQUIRE(nothingOpen(f));
  }
  { // a load has no briefing and no news
    UiFixture f(setting);
    newGame(f);
    fe::afterOutcome(f.ui, f.session.load(f.session.save().blob), f.game());
    EOS_REQUIRE(nothingOpen(f));
  }
  { // no news: nothing opens
    UiFixture f(setting);
    newGame(f);
    f.edit([](eos::state::GameState &state) { state.news.clear(); });
    EOS_REQUIRE(q::newsPages(f.game()).empty() && f.ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(f.click("Begin") && nothingOpen(f));
    f.ui.modal = fe::Modal::Briefing;
    f.frames(6);
    EOS_REQUIRE(f.drawn("Begin"));
    f.key(ImGuiKey_Escape);
    EOS_REQUIRE(nothingOpen(f));
  }
  { // Quit and then Cancel goes back to the briefing, and closing it opens the news
    UiFixture f(setting);
    newGame(f);
    fe::requestQuit(f.ui);
    f.frames(6);
    EOS_REQUIRE(f.ui.modal == fe::Modal::ConfirmQuit);
    EOS_REQUIRE(f.click("Cancel") && f.ui.modal == fe::Modal::Briefing);
    EOS_REQUIRE(f.click("Begin") && news(f));
  }
  { // the Encyclopedia's briefing page opens no news
    UiFixture f(setting);
    newGame(f);
    EOS_REQUIRE(
        f.click("Begin") && f.click("Exit News") && f.click("Encyclopedia") && f.click("Missions"));
    const auto &play = f.game().state().play;
    EOS_REQUIRE(
        f.drawn(q::missionBriefing(0, play.rebalanced, play.difficulty, play.shuttles).front()));
    f.key(ImGuiKey_Escape);
    EOS_REQUIRE(nothingOpen(f));
  }
}

} // namespace

int main() {
  checkSeedGame();
  eos::checks::inEverySetting([](const Setting &setting) {
    checkTitle(setting);
    checkMissions(setting);
    checkStart(setting);
    checkStartOff(setting);
    checkRules(setting);
    checkPlayers(setting);
    checkNotes(setting);
    checkDifficulty(setting);
    checkChanges(setting);
    checkWholeForm(setting);
    checkSeedField(setting);
    checkNewsAfterBriefing(setting);
  });
  std::cout << "ui_setup passed\n";
  return 0;
}
