// A state from a file or a connection is hostile. Field bytes of saved games are changed at
// random (the lengths stay). A load that is refused leaves the game as it was; a state that loads
// is drawn on every tab for every player and in every dialog about it, takes random commands and
// one quarter, and is drawn again with things chosen that may be gone, with no crash and no
// exception.
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <random>
#include <vector>

#include "../frontend/host/Frame.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../game/Controller.hpp"
#include "../game/GameConstants.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"

namespace {

namespace fe = eos::frontend;
using namespace eos::game;
using eos::checks::kPlayers;

constexpr unsigned kBases = 4;
constexpr unsigned kCases = 600;
constexpr unsigned kCommands = 10;
constexpr std::size_t kModules = 40;

Controller start(unsigned seed) {
  SetupGame setup;
  setup.rebalanced = true;
  setup.ownTechnologySpread = true;
  setup.shuttles = seed % 2 != 0;
  setup.sponsors = true;
  setup.ads = true;
  setup.seed = static_cast<std::uint16_t>(seed);
  setup.mission = seed;
  for (auto &player : setup.players)
    player = {"P", PlayerKind::kHuman};
  Controller game;
  EOS_REQUIRE(game.process(Command{setup}));
  return game;
}

// The offsets of bytes of the fields of a saved game: every byte of a short field, some of a long
// one. A save is a header of 8 bytes and then fields, each its length in 4 bytes and its bytes.
std::vector<std::size_t> fieldBytes(const eos::state::Blob &blob) {
  std::vector<std::size_t> bytes;
  for (std::size_t at = 8; at + 4 <= blob.size();) {
    const std::size_t length = blob[at] | blob[at + 1] << 8U | blob[at + 2] << 16U;
    at += 4;
    const std::size_t step = length <= 4 ? 1 : 1 + length / 12;
    for (std::size_t i = 0; i < length && at + i < blob.size(); i += step)
      bytes.push_back(at + i);
    at += length;
  }
  return bytes;
}

// What was chosen while another state was shown: here it may name nothing.
void choose(fe::UiState &ui, std::mt19937 &random) {
  const auto below = [&](std::size_t count) { return static_cast<std::size_t>(random() % count); };
  ui.cell = below(fe::UiState::kNoCell + 1);
  ui.module = below(kModules);
  ui.tradeModule = below(kModules);
  ui.loadModule = below(kModules);
  ui.useMenuCell = below(144);
  ui.activity = below(constants::kTechnologyCount);
  ui.focus = static_cast<fe::UiState::Focus>(below(3));
  ui.focusIndex =
      below(ui.focus == fe::UiState::Focus::Module ? kModules : constants::kTechnologyCount);
  ui.adKind = below(constants::kAdKinds);
  ui.flight = below(20);
  ui.partner = below(kPlayers);
  ui.tradeKind = below(3);
  ui.tradeTechnology = below(constants::kTechnologyCount);
  ui.newStationPlanet = below(constants::kPlanetCount);
  ui.newStationBody = below(8);
  ui.newStationClass = static_cast<std::uint8_t>(below(21));
  ui.probePlanet = below(constants::kPlanetCount);
  ui.probeBody = below(8);
  ui.cargoPlanet = below(constants::kPlanetCount);
  ui.cargoBody = below(8);
  ui.renameStation = below(20);
  ui.encyclopediaTopic = below(5);
  ui.encyclopediaEntry = below(kModules);
  ui.encyclopediaPlace = below(8);
  ui.newsItem = below(20);
}

void draw(eos::imgui::Headless &gui, const Game &game, fe::UiState ui) {
  ui.screen = fe::Screen::Gameplay;
  const auto frame = [&] {
    fe::Intents out;
    gui.frame([&] { fe::host::drawFrame(game, ui, out); });
  };
  constexpr std::size_t kMostStations = 6;
  for (std::size_t p = 0; p < kPlayers; ++p) {
    ui.player = p;
    for (const auto tab :
         {fe::Tab::Stations,
          fe::Tab::Balance,
          fe::Tab::Commerce,
          fe::Tab::Research,
          fe::Tab::Probes,
          fe::Tab::Shuttles,
          fe::Tab::Standings}) {
      ui.tab = tab;
      ui.modal = fe::Modal::None;
      std::size_t stations = 1;
      if (tab == fe::Tab::Stations)
        stations = std::max<std::size_t>(1, std::min(game.state().stations.size(), kMostStations));
      for (std::size_t station = 0; station < stations; ++station) {
        ui.station = station; // the screen may move it to a station of the player
        frame();
      }
    }
  }
  ui.station = 0;
  ui.tab = fe::Tab::Stations;
  for (const auto modal :
       {fe::Modal::News,
        fe::Modal::Briefing,
        fe::Modal::Encyclopedia,
        fe::Modal::ConfirmQuarter,
        fe::Modal::ConfirmQuit,
        fe::Modal::NewStation}) {
    ui.modal = modal;
    frame();
    frame(); // a dialog is seen from its second frame on
  }
  for (const auto modal : {fe::Modal::ChangeStation, fe::Modal::StationType, fe::Modal::Flight}) {
    for (std::size_t station = 0; station < std::min(game.state().stations.size(), kMostStations);
         ++station) {
      ui.station = station;
      ui.modal = modal;
      frame();
      frame();
    }
  }
}

} // namespace

int main() {
  std::vector<eos::state::Blob> bases;
  for (unsigned seed = 0; seed < kBases; ++seed) {
    auto game = start(seed);
    eos::checks::edit(game, seed);
    std::mt19937 random(seed);
    for (unsigned quarter = 0; quarter < 3; ++quarter) {
      for (std::size_t p = 0; p < kPlayers; ++p)
        eos::checks::randomPlay(game, random, p, 15);
      EOS_REQUIRE(game.process(Command{NextQuarter{}}));
    }
    bases.push_back(game.save().blob);
  }

  eos::imgui::Headless gui;
  const auto untouched = start(0);
  const auto before = untouched.save().blob;
  unsigned loaded = 0;
  unsigned quarters = 0;
  for (unsigned i = 0; i < kCases; ++i) {
    std::mt19937 random(i);
    auto blob = bases[i % kBases];
    const auto bytes = fieldBytes(blob);
    for (auto changes = 1 + random() % 4; changes > 0; --changes) {
      const auto at = bytes[random() % bytes.size()];
      blob[at] = static_cast<std::uint8_t>(random() % 3 != 0 ? random() : 255);
    }
    auto game = untouched;
    if (!game.load(blob)) {
      EOS_REQUIRE(game.save().blob == before);
      continue;
    }
    ++loaded;
    std::cerr << "case " << i << '\n'; // the last one named is the one that failed
    draw(gui, game.game(), {});
    for (std::size_t p = 0; p < kPlayers; ++p)
      eos::checks::randomPlay(game, random, p, kCommands);
    quarters += game.process(Command{NextQuarter{}}) ? 1U : 0U;
    fe::UiState ui;
    choose(ui, random);
    draw(gui, game.game(), ui);
  }
  std::cout << "ui_hostile_state: " << kCases << " cases, loaded " << loaded << ", refused "
            << kCases - loaded << ", quarters played " << quarters << '\n';
  EOS_REQUIRE(loaded > 0 && loaded < kCases);
  return 0;
}
