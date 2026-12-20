#include <array>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <optional>
#include <string>
#include <utility>
#include <vector>
#include "Require.hpp"

#include "../a2/A2HostInternal.hpp"
#include "../ports/Presenter.hpp"

extern "C" void init_emulated();

namespace {

struct Sentinel {
  const char* name;
  std::uint64_t text;
  std::uint64_t hires;
};

std::uint64_t hash(const std::uint8_t* bytes, std::size_t size,
                   std::uint64_t value = UINT64_C(14695981039346656037)) {
  for (std::size_t i = 0; i < size; ++i) {
    value ^= bytes[i];
    value *= UINT64_C(1099511628211);
  }
  return value;
}

Sentinel sample(const char* name) {
  const auto& host = eos::a2::A2HostState::instance();
  auto text = hash(host.textPage(0), 0x0400);
  text = hash(host.textPage(1), 0x0400, text);
  auto hires = hash(host.hiresPage(0), 0x2000);
  hires = hash(host.hiresPage(1), 0x2000, hires);
  return {name, text, hires};
}

using eos::ports::MenuItem;
using eos::ports::ScreenId;
using eos::ports::ScreenView;

ScreenView makeView(
    ScreenId screen,
    std::string title,
    std::vector<MenuItem> items,
    std::optional<std::size_t> active) {
  ScreenView view;
  view.screen = screen;
  view.title = std::move(title);
  view.selectableItems = std::move(items);
  view.activeItem = active;
  return view;
}

ScreenView titleMenuView() {
  return makeView(ScreenId::kTitleMenu, "start", {{"New Game", true}, {"Old Game", true}}, 0);
}

ScreenView missionChoiceView() {
  return makeView(
      ScreenId::kMissionChoice,
      "missions",
      {{"Research", true},
       {"Dry Dock", true},
       {"Shuttle!", true},
       {"Mars Rescue", true},
       {"Lunar Base", true},
       {"Space Colony", true},
       {"Search Life", true},
       {"Make M-Disk", false}},
      2);
}

ScreenView playerSetupView() {
  auto view = makeView(
      ScreenId::kPlayerSetup,
      "players",
      {{"Player 1", true}, {"Player 2", true}, {"Player 3", true}, {"Player 4", true}},
      1);
  view.rejection = "route-3A-7-0";
  return view;
}

ScreenView playersMainView() {
  auto view = makeView(
      ScreenId::kPlayerTurn,
      "Players",
      {{"Alice", true}, {"Bob", true}, {"Next Quarter", true}},
      2);
  view.gameStateSummary = "Phase 3 | Alice | Mission 1";
  return view;
}

ScreenView displayQuestionView() {
  auto view = makeView(
      ScreenId::kDisplayMode, "television-question", {{"B & W", true}, {"COLOR", true}}, 0);
  view.textRows = {"COLOR OR BLACK AND WHITE?", "PRESS C OR B"};
  return view;
}

void show(const ScreenView &view) {
  eos::a2::A2HostState::instance().presenter().present(view);
}

// The text page as ASCII rows, trailing spaces cut.  Normal text is shown as
// it is; inverse text shows letters in lower case and a space as '_'.
std::array<std::string, 24> textRows() {
  const auto *page = eos::a2::A2HostState::instance().textPage(0);
  std::array<std::string, 24> rows;
  for (std::size_t row = 0; row < rows.size(); ++row) {
    for (std::size_t column = 0; column < 40; ++column) {
      const auto code = page[(row & 7u) * 0x80u + (row >> 3u) * 0x28u + column];
      char c = static_cast<char>(code & 0x7fu);
      if (code < 0x80) {
        c = static_cast<char>(code | (code < 0x20 ? 0x40 : 0));
        c = c == ' ' ? '_' : (c >= 'A' && c <= 'Z' ? static_cast<char>(c + 'a' - 'A') : c);
      }
      rows[row].push_back(c);
    }
    rows[row].erase(rows[row].find_last_not_of(' ') + 1);
  }
  return rows;
}

using RowText = std::pair<std::size_t, std::string>;

// Every row not listed must be blank.
void requireRows(const char *name, const ScreenView &view, const std::vector<RowText> &expected) {
  show(view);
  auto rows = textRows();
  for (const auto &[row, text] : expected) {
    if (rows[row] != text) {
      std::cerr << name << " row " << row << ": expected '" << text << "' got '" << rows[row]
                << "'\n";
      EOS_REQUIRE(false);
    }
    rows[row].clear();
  }
  for (std::size_t row = 0; row < rows.size(); ++row) {
    if (!rows[row].empty()) {
      std::cerr << name << " row " << row << " should be blank: '" << rows[row] << "'\n";
      EOS_REQUIRE(false);
    }
  }
}

void checkTextPages() {
  const std::string pad(28, ' ');
  requireRows(
      "title menu",
      titleMenuView(),
      {{2, pad + "START"}, {4, pad + "new_game____"}, {5, pad + "OLD GAME"}});
  requireRows(
      "mission choice",
      missionChoiceView(),
      {{2, pad + "MISSIONS"},
       {4, pad + "RESEARCH"},
       {5, pad + "DRY DOCK"},
       {6, pad + "shuttle!____"},
       {7, pad + "MARS RESCUE"},
       {8, pad + "LUNAR BASE"},
       {9, pad + "SPACE COLONY"},
       {10, pad + "SEARCH LIFE"},
       {11, pad + "MAKE M-DISK"}});
  requireRows(
      "player setup",
      playerSetupView(),
      {{2, pad + "PLAYERS"},
       {4, pad + "PLAYER 1"},
       {5, pad + "player_2____"},
       {6, pad + "PLAYER 3"},
       {7, pad + "PLAYER 4"},
       {22, " REJECTED ROUTE-3A-7-0"}});
  requireRows(
      "Players/Main",
      playersMainView(),
      {{2, pad + "PLAYERS"},
       {4, pad + "ALICE"},
       {5, pad + "BOB"},
       {6, pad + "next_quarter"},
       {23, " PHASE 3 ? ALICE ? MISSION 1"}});
}

std::array<Sentinel, 4> capture() {
  init_emulated();
  const auto boot = sample("boot");
  show(titleMenuView());
  const auto title = sample("title");
  show(displayQuestionView());
  const auto display_question = sample("display-question");
  show(playersMainView());
  const auto players_main = sample("Players/Main");
  return {boot, title, display_question, players_main};
}

}  // namespace

int main(int argc, char** argv) {
  const auto observed = capture();
  if (argc > 1 && std::strcmp(argv[1], "--print-sentinels") == 0) {
    for (const auto& value : observed) {
      std::cout << value.name << " text=0x" << std::hex << value.text
                << " hires=0x" << value.hires << '\n';
    }
    return 0;
  }

  // Golden values cover the startup page and semantic text screens.
  constexpr std::array<Sentinel, 4> expected{{
      {"boot", UINT64_C(0xd8bd48971806c325), UINT64_C(0x10ffb366714160a3)},
      {"title", UINT64_C(0x333e1676740ce91c), UINT64_C(0x10ffb366714160a3)},
      {"display-question", UINT64_C(0x6250e847fe976215), UINT64_C(0x10ffb366714160a3)},
      {"Players/Main", UINT64_C(0x3f78dee8a2ace808), UINT64_C(0x10ffb366714160a3)},
  }};
  for (std::size_t i = 0; i < expected.size(); ++i) {
    EOS_REQUIRE(std::strcmp(observed[i].name, expected[i].name) == 0);
    EOS_REQUIRE(observed[i].text == expected[i].text);
    EOS_REQUIRE(observed[i].hires == expected[i].hires);
  }
  checkTextPages();
  const auto repeated = capture();
  for (std::size_t i = 0; i < expected.size(); ++i) {
    EOS_REQUIRE(repeated[i].text == observed[i].text);
    EOS_REQUIRE(repeated[i].hires == observed[i].hires);
  }
  std::cout
      << "visual sentinels passed: boot, title, display question, Players/Main; text rows: title menu, mission choice, player setup, Players/Main\n";
}
