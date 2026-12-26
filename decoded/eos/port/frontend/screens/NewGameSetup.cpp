// The New Game form, which is also the form of a lobby. At the left are the seven missions with
// their patches, in the view the place of the chosen one with its briefing, at the right the
// players and the rules.
#include "NewGameSetup.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <string>
#include <vector>

#include "../../game/GameConstants.hpp"
#include "../../game/opponents/Opponents.hpp"
#include "../../game/queries/Texts.hpp"
#include "../Format.hpp"
#include "../imgui/Widgets.hpp"
#include "../skin/Shell.hpp"
#include "Missions.hpp"
#include "Parts.hpp"
#include "imgui.h"

namespace eos::frontend {

namespace {

using namespace skin;

const char *const kTypeNames[3] = {"Human", "Computer", "Off"};
const char *const kLevelNames[] = {"Novice", "Average", "Skilled", "Advanced", "Expert"};
const char *const kColourNames[4] = {"Amber", "Green", "Violet", "Cyan"};

constexpr const char *kRebalancedHint =
    "New values for 19 modules.\n"
    "Enhancements find as much as Breakthroughs.\n"
    "Technology levels get harder from D on and end at Z 99.\n"
    "Upkeep and prices can fall as well as rise.\n"
    "All players move at the same time: ads and gifts take effect at the end of the quarter, "
    "and everybody has the whole cargo space.\n"
    "A player receives one technology a quarter, up to D 00.\n"
    "Mars Rescue lasts 16 quarters, with Shuttles 32.";

// The slot may leave Human only while another slot is Human, or the table would have no
// Human and Start could never be enabled.
bool mayLeaveHuman(const UiState &ui, std::size_t slot) {
  for (std::size_t other = 0; other < ui.setup.players.size(); ++other)
    if (other != slot && ui.setup.players[other].kind == game::PlayerKind::kHuman)
      return true;
  return false;
}

void nameInput(game::PlayerSetup &player, float width) {
  char buffer[game::constants::kPlayerNameLength + 1];
  std::strncpy(buffer, player.name.c_str(), sizeof buffer - 1);
  buffer[sizeof buffer - 1] = 0;
  ImGui::SetNextItemWidth(width);
  if (ImGui::InputText("##name", buffer, sizeof buffer))
    player.name = sanitizeName(buffer);
}

void missionRow(UiState &ui, std::size_t mission, const Box &box) {
  const auto &c = colours();
  const auto &form = ui.setup;
  const bool on = form.mission == mission;
  // A mission that is chosen brings its own rules.
  const auto facts = game::queries::missionFacts(
      mission,
      form.difficulty,
      form.rebalanced,
      on ? form.shuttles : game::missionRuleDefaults(mission).shuttles);
  const auto state = hit(facts.name, box.lo, box.hi);
  if (state.pressed && !on)
    setMission(ui, mission);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  piece(draw, on ? Piece::kCardOn : Piece::kCard, box.lo, box.hi);
  if (state.hovered && !on)
    draw->AddRectFilled(
        ImVec2(box.lo.x + 2, box.lo.y + 2),
        ImVec2(box.hi.x - 2, box.hi.y - 2),
        fade(c.accent, 0.08f),
        px(4));
  const float patch = box.h() - px(14), x = box.lo.x + px(16) + patch + px(16), y = box.mid().y;
  missionPatch(draw, mission, ImVec2(box.lo.x + px(16) + patch * 0.5f, y), patch / scale());
  fitText(
      draw,
      Face::kHead,
      24,
      ImVec2(x, y - px(13)),
      on ? c.accent : c.glass,
      facts.name,
      box.hi.x - x - px(12));
  fitText(
      draw,
      Face::kBody,
      18,
      ImVec2(x, y + px(15)),
      c.glassDim,
      missionLine(facts),
      box.hi.x - x - px(12));
}

void missionsConsole(UiState &ui, const Scene &scene) {
  const auto &c = colours();
  auto &form = ui.setup;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const std::string line =
      game::queries::difficultyLine(form.mission, form.difficulty, form.rebalanced, form.shuttles);
  const float in = px(14), room = scene.left.w() - 2 * in - px(4);
  const int lines = std::max(1, wrapped(nullptr, Face::kBody, 18, ImVec2(), 0, line, room, 0));
  const float low = px(48 + 40 + 16) + static_cast<float>(lines) * px(23) + px(10);
  const Box missions{scene.left.lo, ImVec2(scene.left.hi.x, scene.left.hi.y - low - scene.gap)};
  const Box difficulty{ImVec2(scene.left.lo.x, scene.left.hi.y - low), scene.left.hi};
  float y = scenePart(scene, missions, "Mission", Icon::kFlag);
  const float space = missions.hi.y - y - px(12), gap = px(8);
  const float high = std::min(
      px(100),
      std::floor(
          (space - gap * static_cast<float>(kMissions - 1)) / static_cast<float>(kMissions)));
  for (std::size_t m = 0; m < kMissions; ++m, y += high + gap)
    missionRow(ui, m, {ImVec2(missions.lo.x + in, y), ImVec2(missions.hi.x - in, y + high)});

  y = scenePart(scene, difficulty, "Difficulty", Icon::kStandings);
  const float third = (difficulty.w() - 2 * in - 2 * px(6)) / 3;
  constexpr ImU32 kLights[] = {skin::kEarnLight, skin::kBreakLight, IM_COL32(255, 104, 84, 255)};
  for (std::size_t d = 0; d < 3; ++d) {
    const auto level = static_cast<game::MissionDifficulty>(d);
    const float x = difficulty.lo.x + in + static_cast<float>(d) * (third + px(6));
    if (segment(
            std::string(game::queries::difficultyName(level)) + "##difficulty",
            ImVec2(x, y),
            ImVec2(x + third, y + px(40)),
            form.difficulty == level,
            kLights[d],
            true,
            19))
      form.difficulty = level;
  }
  wrapped(
      draw,
      Face::kBody,
      18,
      ImVec2(difficulty.lo.x + in + px(2), y + px(40 + 18)),
      c.dim,
      line,
      room,
      px(23));
}

// How high the card of a slot is. `tight`: in a small window with many computers.
float slotHeight(const game::PlayerSetup &player, bool tight) {
  if (tight)
    return px(
        player.kind == game::PlayerKind::kEmpty       ? 40
            : player.kind == game::PlayerKind::kHuman ? 76
                                                      : 108);
  return px(
      player.kind == game::PlayerKind::kEmpty       ? 46
          : player.kind == game::PlayerKind::kHuman ? 86
                                                    : 122);
}

void slotCard(UiState &ui, std::size_t slot, const Box &box, bool tight) {
  const auto &c = colours();
  auto &player = ui.setup.players[slot];
  const std::string id = std::to_string(slot + 1);
  const bool off = player.kind == game::PlayerKind::kEmpty;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  ImGui::PushID(static_cast<int>(slot));
  piece(draw, Piece::kCard, box.lo, box.hi);
  const ImU32 light = off ? fade(c.glassDim, 0.4f) : playerColour(player.color);
  if (!off) // the player's colour along the edge
    draw->AddRectFilled(
        ImVec2(box.lo.x + px(3), box.lo.y + px(5)),
        ImVec2(box.lo.x + px(7), box.hi.y - px(5)),
        light);
  const float in = px(16), left = box.lo.x + in, right = box.hi.x - px(12);
  float y = box.lo.y + px(tight ? 20 : 23);
  text(draw, Face::kFigures, 26, ImVec2(left + px(10), y), off ? c.glassDim : c.glass, id, 0.5f);

  // Who sits here.
  constexpr Icon kMarks[] = {Icon::kCrew, Icon::kChip, Icon::kNone};
  constexpr float kParts[] = {0.36f, 0.42f, 0.22f};
  const float from = left + px(34), gap = px(5), all = right - from - 2 * gap;
  float x = from;
  for (std::size_t t = 0; t < 3; ++t) {
    const auto kind = static_cast<game::PlayerKind>(t);
    const float wide = std::floor(all * kParts[t]);
    const bool allowed = kind == game::PlayerKind::kHuman ||
        player.kind != game::PlayerKind::kHuman || mayLeaveHuman(ui, slot);
    if (segment(
            std::string(kTypeNames[t]) + "##type" + id,
            ImVec2(x, y - px(16)),
            ImVec2(x + wide, y + px(16)),
            player.kind == kind,
            kind == game::PlayerKind::kEmpty ? kOffLight : c.accent,
            allowed,
            18,
            kMarks[t]) &&
        player.kind != kind)
      setSlotType(ui.setup, slot, kind);
    x += wide + gap;
  }
  if (!off) {
    y += px(tight ? 36 : 40);
    const float dot = px(32), space = px(6), colours4 = 4 * dot + 3 * space;
    ImGui::SetCursorScreenPos(ImVec2(left, std::round(y - ImGui::GetFrameHeight() * 0.5f)));
    {
      const FieldRim rim;
      nameInput(player, right - left - colours4 - px(12));
    }
    for (std::size_t k = 0; k < 4; ++k) {
      const auto colour = static_cast<game::PlayerColor>(k);
      const float a = right - colours4 + static_cast<float>(k) * (dot + space);
      const Box one{ImVec2(a, y - dot * 0.5f), ImVec2(a + dot, y + dot * 0.5f)};
      const auto state = hit(std::string(kColourNames[k]) + "##colour" + id, one.lo, one.hi);
      if (state.pressed)
        player.color = colour;
      const bool chosen = player.color == colour;
      piece(draw, Piece::kTrack, one.lo, one.hi);
      if (chosen || state.hovered)
        draw->AddRect(
            one.lo,
            one.hi,
            chosen ? c.glass : fade(c.glass, 0.5f),
            px(3),
            0,
            std::max(1.0f, px(2)));
      lamp(
          draw,
          one.mid(),
          chosen ? 21 : 15,
          chosen ? playerColour(colour) : fade(playerColour(colour), 0.75f));
      if (state.hovered)
        ImGui::SetTooltip("%s", kColourNames[k]);
    }
  }
  if (player.kind == game::PlayerKind::kComputer) {
    // The levels as a meter: lit up to the one that plays.
    y += px(tight ? 33 : 37);
    const float step = px(4), part = (right - left - 4 * step) / 5;
    const auto chosen = static_cast<std::size_t>(player.level);
    for (std::size_t l = 0; l < std::size(kLevelNames); ++l) {
      const float a = left + static_cast<float>(l) * (part + step),
                  tall = px(20 + 2 * static_cast<float>(l));
      const Box one{ImVec2(a, y + px(14) - tall), ImVec2(a + part, y + px(14))};
      const ImU32 warm =
          lerp(kEarnLight, IM_COL32(255, 104, 84, 255), static_cast<float>(l) / 4.0f);
      if (l < chosen) {
        const auto state = hit(std::string(kLevelNames[l]) + "##level" + id, one.lo, one.hi);
        piece(draw, Piece::kSeg, one.lo, one.hi);
        draw->AddRectFilled(
            ImVec2(one.lo.x + 2, one.lo.y + 2),
            ImVec2(one.hi.x - 2, one.hi.y - 2),
            fade(warm, state.hovered ? 0.55f : 0.34f));
        fitText(
            draw, Face::kBold, 16, one.mid(), c.glass, upper(kLevelNames[l]), part - px(6), 0.5f);
        if (state.pressed)
          player.level = static_cast<game::ComputerLevel>(l);
      } else if (segment(
                     std::string(kLevelNames[l]) + "##level" + id,
                     one.lo,
                     one.hi,
                     l == chosen,
                     warm,
                     true,
                     16)) {
        player.level = static_cast<game::ComputerLevel>(l);
      }
    }
  }
  ImGui::PopID();
}

// How high the rules are: with what each of them does, or without it.
float rulesHeight(const UiState &ui, bool wordy) {
  const float rows = wordy ? (ui.lobbyForm ? 3.0f : 5.0f) * 50.0f
      : ui.lobbyForm       ? 40.0f
                           : 40.0f + 2 * 32.0f;
  return px(48 + rows + (ui.lobbyForm ? 96.0f : 32.0f) + 40 + 14);
}

// `spare` pixels more than that are there to be used.
void rulesPart(UiState &ui, const Scene &scene, const Box &box, bool wordy, float spare) {
  const auto &c = colours();
  auto &form = ui.setup;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  float y = scenePart(scene, box, "Rules", Icon::kGear);
  const float in = px(14), left = box.lo.x + in, right = box.hi.x - in;
  const float loose = std::min(px(9), spare / 9.0f);
  if (wordy) {
    const auto row = [&](const char *label, const char *title, const char *note, bool &value) {
      toggle(label, title, note, ImVec2(left, y), ImVec2(right, y + px(48)), value);
      y += px(50) + loose;
    };
    row("Shuttles",
        "Shuttles",
        "Modules fly up. Load them a quarter or more ahead.",
        form.shuttles);
    row("Sponsors", "Sponsors", "Where you lead, a company pays for your labs.", form.sponsors);
    row("Ads", "Ads", "Win customers from the others with advertising.", form.ads);
  } else {
    const float gap = px(6), third = (right - left - 2 * gap) / 3;
    const auto one = [&](int i, const char *label, bool &value) {
      const float x = left + static_cast<float>(i) * (third + gap);
      toggle(label, label, {}, ImVec2(x, y), ImVec2(x + third, y + px(36)), value);
    };
    one(0, "Shuttles", form.shuttles);
    one(1, "Sponsors", form.sponsors);
    one(2, "Ads", form.ads);
    y += px(40) + loose;
  }

  y += loose;
  if (ui.lobbyForm) {
    y += px(6);
    text(draw, Face::kBold, 17, ImVec2(left + px(2), y + px(9)), c.ink, "TURN TIMER", 0, 0.5f);
    y += px(24);
    const float gap = px(5), part = (right - left - 5 * gap) / 6;
    int i = 0;
    for (const int minutes : {0, 2, 5, 10, 15, 30}) {
      const std::string label =
          minutes == 0 ? std::string("Off") : std::to_string(minutes) + " min";
      const float x = left + static_cast<float>(i++) * (part + gap);
      if (segment(
              label + "##timer",
              ImVec2(x, y),
              ImVec2(x + part, y + px(34)),
              ui.net.timerMinutes == minutes,
              c.accent,
              true,
              17))
        ui.net.timerMinutes = minutes;
    }
    y += px(34 + 18) + loose;
    fitText(
        draw,
        Face::kBody,
        18,
        ImVec2(left + px(2), y),
        c.dim,
        "Network games use the rebalanced rules.",
        right - left);
    y += px(14) + loose;
  } else {
    const char *const title = "CHANGED FROM THE ORIGINAL";
    y += px(4);
    const float w = width(Face::kBold, 17, title, 0.5f);
    text(draw, Face::kBold, 17, ImVec2(left + px(2), y + px(9)), c.ink, title, 0, 0.5f);
    fitText(
        draw,
        Face::kBody,
        17,
        ImVec2(left + px(14) + w, y + px(9)),
        c.dim,
        "Switch off to play as the original.",
        right - left - w - px(14));
    y += px(22) + loose * 0.5f;
    const float high = px(wordy ? 48 : 30);
    toggle(
        "Technology growth uses each technology's own spread",
        "Own growth for each technology",
        wordy ? "Off, all of them grow in the steps of Energy." : "",
        ImVec2(left, y),
        ImVec2(right, y + high),
        form.ownTechnologySpread);
    y += high + px(2) + loose;
    toggle(
        "Rebalanced rules and modules",
        "Rebalanced rules and modules",
        wordy ? "New values for 19 modules, equal turns for all." : "",
        ImVec2(left, y),
        ImVec2(right, y + high),
        form.rebalanced);
    if (ImGui::IsItemHovered())
      ImGui::SetTooltip("%s", kRebalancedHint);
    y += high + px(6) + loose;
  }

  // The seed: games with the same one meet the same chances.
  const float mid = y + px(20), field = px(110), key = px(40),
              word = width(Face::kBold, 19, "Seed");
  icon(draw, Icon::kSeed, ImVec2(left + px(14), mid), 24, c.dim);
  text(draw, Face::kBold, 19, ImVec2(left + px(36), mid), c.ink, "Seed");
  fitText(
      draw,
      Face::kBody,
      17,
      ImVec2(left + px(36 + 12) + word, mid),
      c.dim,
      "The same seed, the same luck.",
      right - left - field - key - word - px(36 + 12 + 14));
  ImGui::SetCursorScreenPos(
      ImVec2(right - key - px(6) - field, std::round(mid - ImGui::GetFrameHeight() * 0.5f)));
  imgui::seedInput("Seed", form.seed, field);
  if (button(
          "##newSeed",
          ImVec2(right - key, mid - px(18)),
          ImVec2(right, mid + px(18)),
          true,
          Icon::kRotate,
          18))
    form.seed = hostSeed();
  if (ImGui::IsItemHovered())
    ImGui::SetTooltip("Another seed");
}

void playersConsole(UiState &ui, const Scene &scene) {
  const auto &players = ui.setup.players;
  const float gap = px(8);
  // The cards take what they need, and the rules say as much as there is room for below them.
  const auto cards = [&](bool tight) {
    float high = px(48 + 14) + 3 * gap;
    for (const auto &player : players)
      high += slotHeight(player, tight);
    return high;
  };
  const float all = scene.right.h() - scene.gap;
  const bool tight = all - cards(false) < rulesHeight(ui, false);
  const float free = all - cards(tight);
  const bool wordy = free >= rulesHeight(ui, true);
  const float rules = std::min(free, rulesHeight(ui, wordy) + px(72));
  const Box upper{scene.right.lo, ImVec2(scene.right.hi.x, scene.right.hi.y - rules - scene.gap)};
  float y = scenePart(scene, upper, "Players", Icon::kCrew);
  for (std::size_t slot = 0; slot < players.size(); ++slot) {
    const float tall = slotHeight(players[slot], tight);
    slotCard(
        ui, slot, {ImVec2(upper.lo.x + px(14), y), ImVec2(upper.hi.x - px(14), y + tall)}, tight);
    y += tall + gap;
  }
  rulesPart(
      ui,
      scene,
      {ImVec2(upper.lo.x, upper.hi.y + scene.gap), scene.right.hi},
      wordy,
      rules - rulesHeight(ui, wordy));
}

void missionView(const UiState &ui, const Scene &scene, const game::queries::MissionFacts &facts) {
  const auto &c = colours();
  const auto &form = ui.setup;
  ImDrawList *draw = ImGui::GetWindowDrawList();
  const Box &view = scene.view;

  // What is to be done, on a sheet of glass at the foot.
  const float in = px(20), side = px(16), step = px(27);
  const Box wide{ImVec2(view.lo.x + side, 0), ImVec2(view.hi.x - side, 0)};
  const float room = wide.w() - 2 * in;
  const auto briefing =
      game::queries::missionBriefing(form.mission, form.rebalanced, form.difficulty, form.shuttles);
  struct Note {
    Icon mark;
    const char *words;
  };
  std::vector<Note> notes;
  if (game::opponents::computersSeekGoal(form.mission))
    notes.push_back(
        {Icon::kChip, "Computers from Average to Expert work towards this mission's goal."});
  const bool computers = std::any_of(form.players.begin(), form.players.end(), [](const auto &p) {
    return p.kind == game::PlayerKind::kComputer;
  });
  if (computers && form.shuttles && !form.rebalanced)
    notes.push_back(
        {Icon::kShuttle, "Computers ignore the shuttles and build at once, as in the original."});
  float words = 0;
  for (const auto &line : briefing)
    words +=
        static_cast<float>(wrapped(nullptr, Face::kBody, 21, ImVec2(), 0, line, room, 0)) * step +
        px(7);
  for (const auto &note : notes)
    words += static_cast<float>(
                 wrapped(nullptr, Face::kBody, 18, ImVec2(), 0, note.words, room - px(30), 0)) *
            px(23) +
        px(4);
  const Box plate{
      ImVec2(wide.lo.x, view.hi.y - side - px(16 + 24 + 14 + 62 + 16) - words),
      ImVec2(wide.hi.x, view.hi.y - side)};

  missionObject(
      draw,
      form.mission,
      {ImVec2(view.lo.x + px(20), scene.head.hi.y + px(10)),
       ImVec2(view.hi.x - px(20), plate.lo.y - px(14))});
  glass(draw, plate);
  float y = plate.lo.y + px(16 + 10);
  text(draw, Face::kBold, 18, ImVec2(plate.lo.x + in, y), c.accent, "BRIEFING", 0, 2.0f);
  y += px(29);
  for (const auto &line : briefing) {
    y += static_cast<float>(wrapped(
             draw, Face::kBody, 21, ImVec2(plate.lo.x + in, y), c.glass, line, room, step)) *
            step +
        px(7);
  }
  for (const auto &note : notes) {
    icon(draw, note.mark, ImVec2(plate.lo.x + in + px(9), y), 19, c.glassDim);
    y += static_cast<float>(wrapped(
             draw,
             Face::kBody,
             18,
             ImVec2(plate.lo.x + in + px(28), y),
             c.glassDim,
             note.words,
             room - px(30),
             px(23))) *
            px(23) +
        px(4);
  }
  missionFigures(
      draw,
      facts,
      {ImVec2(plate.lo.x + in, plate.hi.y - px(16 + 62)),
       ImVec2(plate.hi.x - in, plate.hi.y - px(16))});

  // The name, beside its patch.
  sceneHead(scene);
  const float patch = scene.head.h() + px(24), left = scene.head.lo.x + px(14);
  missionPatch(
      draw,
      form.mission,
      ImVec2(left + patch * 0.5f, scene.head.lo.y + px(8) + patch * 0.5f),
      patch / scale());
  const float x = left + patch + px(18), mid = scene.head.lo.y + scene.head.h() * 0.5f;
  fitText(
      draw,
      Face::kHead,
      42,
      ImVec2(x, mid - px(10)),
      IM_COL32_WHITE,
      facts.name,
      scene.head.hi.x - x - px(12),
      0,
      1.0f);
  text(
      draw,
      Face::kBody,
      21,
      ImVec2(x, mid + px(25)),
      scene.consoles ? c.glassDim : c.dim,
      missionWhere(form.mission));
}

} // namespace

void drawNewGameSetup(UiState &ui, Intents &out) {
  const auto &form = ui.setup;
  const auto facts =
      game::queries::missionFacts(form.mission, form.difficulty, form.rebalanced, form.shuttles);
  const bool startable = setupStartable(form);
  const bool narrow = ImGui::GetIO().DisplaySize.x < px(1800);

  const auto bar = beginBar(
      ui.lobbyForm ? "Host a new game" : "New Game",
      "Choose a mission, the players and the rules.",
      "Back");
  if (bar.back)
    ui.screen = ui.lobbyForm ? Screen::Network : Screen::Title;
  float right = bar.free.hi.x;
  const float start = px(narrow ? 214 : 240), cash = px(narrow ? 212 : 236),
              when = px(narrow ? 262 : 292);
  const float a = bar.free.lo.y, b = bar.free.hi.y;
  if (primary(
          ui.lobbyForm ? "Open lobby" : "Start",
          ImVec2(right - start, a),
          ImVec2(right, b),
          startable,
          ui.lobbyForm ? Icon::kDish : Icon::kShuttle)) {
    if (ui.lobbyForm)
      ui.netRequests.push_back(OpenLobby{setupGameOf(form), ui.net.timerMinutes});
    else
      out.list.push_back(setupGameOf(form));
  }
  // What the two displays of the game will show when it begins.
  ImDrawList *draw = ImGui::GetWindowDrawList();
  right -= start + px(12);
  if (right - cash - px(10) - when > bar.free.lo.x) {
    cashDisplay(
        draw,
        ImVec2(right - cash, a),
        ImVec2(right, b),
        facts.people.format(),
        {},
        false,
        "at the start");
    right -= cash + px(10);
    dateDisplay(
        draw,
        ImVec2(right - when, a),
        ImVec2(right, b),
        date(game::queries::dateOf(1)),
        1,
        facts.quarters,
        false);
  }
  endBar();

  const Scene scene = beginScene(
      "##newgame", missionPlace(form.mission), narrow ? 400 : 440, narrow ? 440 : 480, 112);
  missionView(ui, scene, facts);
  sceneSides(scene);
  missionsConsole(ui, scene);
  playersConsole(ui, scene);
  endScene();

  const Box foot = beginFoot(true);
  if (!startable) {
    const auto &c = colours();
    const bool human = std::any_of(form.players.begin(), form.players.end(), [](const auto &p) {
      return p.kind == game::PlayerKind::kHuman;
    });
    draw = ImGui::GetWindowDrawList();
    icon(draw, Icon::kAlert, ImVec2(foot.lo.x + px(8), foot.mid().y), 20, c.warn);
    fitText(
        draw,
        Face::kBody,
        20,
        ImVec2(foot.lo.x + px(28), foot.mid().y),
        c.ink,
        human ? "Every player needs a name." : "At least one player must be Human.",
        foot.w() - px(40));
  }
  endFoot();
}

} // namespace eos::frontend
