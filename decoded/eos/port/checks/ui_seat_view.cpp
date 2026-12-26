// What a client gets (P17 3.6) shows on screen as the whole state does (P17 T5): for 4 seeds with
// Shuttles, every tab draws the same texts from the full state and from the seat's view, also
// after the seat's own moves. The drawn triangles are compared, so every text counts.
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <random>
#include <set>
#include <string>

#include "../app/GameSession.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/host/Frame.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/skin/Skin.hpp"
#include "../game/queries/Shuttles.hpp"
#include "../net/SeatView.hpp"
#include "RandomPlay.hpp"
#include "Require.hpp"
#include "imgui.h"

namespace {

using namespace eos::checks;
namespace fe = eos::frontend;
namespace q = eos::game::queries;

constexpr unsigned kSeeds = 4;
constexpr unsigned kQuarters = 4;

// A screen that also keeps the labels of its last frame and a hash of what was drawn.
struct Screen : eos::imgui::Headless {
  Screen() : Headless(1920, 2400) {}

  std::set<std::string> labels;
  std::uint64_t picture{};
  std::size_t vertices{};

  void record(const std::string &label, ImVec2 min, ImVec2 max, bool clickable) override {
    labels.insert(label);
    Headless::record(label, min, max, clickable);
  }

  void draw(const eos::game::Game &game, fe::UiState ui) {
    // Three frames: windows and tables find their sizes.
    for (int i = 0; i < 3; ++i) {
      fe::Intents out;
      labels.clear();
      frame([&] { fe::host::drawFrame(game, ui, out); });
    }
    picture = 0xCBF29CE484222325ULL;
    vertices = 0;
    const ImDrawData *data = ImGui::GetDrawData();
    for (const ImDrawList *list : data->CmdLists) {
      vertices += static_cast<std::size_t>(list->VtxBuffer.Size);
      const auto *bytes = reinterpret_cast<const unsigned char *>(list->VtxBuffer.Data);
      for (std::size_t i = 0; i < static_cast<std::size_t>(list->VtxBuffer.size_in_bytes()); ++i)
        picture = (picture ^ bytes[i]) * 0x100000001B3ULL;
    }
  }
};

struct Compare {
  Screen full;
  // Headless configures the current context: without this the second would set up the first.
  bool cleared = (ImGui::SetCurrentContext(nullptr), true);
  Screen view;
  std::size_t screens{};

  void one(const eos::game::Game &a, const eos::game::Game &b, const fe::UiState &ui) {
    full.draw(a, ui);
    view.draw(b, ui);
    ++screens;
    if (full.labels != view.labels || full.picture != view.picture) {
      std::cerr << "tab " << static_cast<int>(ui.tab) << " seat " << ui.player << " modal "
                << static_cast<int>(ui.modal) << " differs\n";
      for (const auto &label : full.labels) {
        if (view.labels.count(label) == 0)
          std::cerr << "  only the full state: " << label << '\n';
      }
      for (const auto &label : view.labels) {
        if (full.labels.count(label) == 0)
          std::cerr << "  only the view: " << label << '\n';
      }
    }
    EOS_REQUIRE(full.labels == view.labels);
    EOS_REQUIRE(full.vertices > 1000 && full.picture == view.picture);
  }

  // Every tab, the stations and flights of the seat one by one, and the modals over them.
  void all(const eos::game::Game &a, const eos::game::Game &b, std::size_t seat) {
    fe::UiState ui;
    ui.screen = fe::Screen::Gameplay;
    ui.player = seat;
    for (const fe::Tab tab :
         {fe::Tab::Stations,
          fe::Tab::Balance,
          fe::Tab::Commerce,
          fe::Tab::Research,
          fe::Tab::Probes,
          fe::Tab::Standings,
          fe::Tab::Shuttles}) {
      ui.tab = tab;
      one(a, b, ui);
    }
    ui.tab = fe::Tab::Stations;
    const auto &stations = a.state().stations;
    for (std::size_t i = 0; i < stations.size(); ++i) {
      if (stations[i].owner != seat)
        continue;
      ui.station = i;
      one(a, b, ui);
    }
    ui.station = 0;
    ui.tab = fe::Tab::Shuttles;
    for (std::size_t i = 0; i < q::flights(a, seat).size(); ++i) {
      ui.flight = i;
      one(a, b, ui);
    }
    ui.flight = 0;
    ui.tab = fe::Tab::Standings;
    for (const fe::Modal modal :
         {fe::Modal::News,
          fe::Modal::NewStation,
          fe::Modal::Encyclopedia,
          fe::Modal::ConfirmQuarter,
          fe::Modal::Briefing}) {
      ui.modal = modal;
      one(a, b, ui);
    }
    // The dialogs of a station: its type and place, its cargo, its flight.
    ui.tab = fe::Tab::Stations;
    std::size_t own = 0;
    for (std::size_t i = 0; i < stations.size() && own < 2; ++i) {
      if (stations[i].owner != seat)
        continue;
      ++own;
      ui.station = i;
      for (const fe::Modal modal :
           {fe::Modal::ChangeStation, fe::Modal::StationType, fe::Modal::Flight}) {
        ui.modal = modal;
        one(a, b, ui);
      }
    }
  }
};

} // namespace

int main() {
  eos::skin::setStill(true); // lamps and streams move with the time
  Compare compare;
  std::size_t otherLoads = 0, otherGifts = 0, blankGifts = 0;
  for (unsigned seed = 0; seed < kSeeds; ++seed) {
    SetupGame setup;
    setup.rebalanced = true;
    setup.ownTechnologySpread = true;
    setup.shuttles = true;
    setup.sponsors = true;
    setup.ads = true;
    setup.seed = static_cast<std::uint16_t>(seed);
    setup.mission = seed;
    for (std::size_t p = 0; p < kPlayers; ++p)
      setup.players[p] = {"Seat " + std::to_string(p + 1), PlayerKind::kHuman};
    // Seed 3 has an Expert computer, which keeps a memory.
    if (seed == 3)
      setup.players[3] = {"Apple", PlayerKind::kComputer, {}, ComputerLevel::kExpert};
    Controller game;
    EOS_REQUIRE(game.process(Command{setup}));
    edit(game, seed);
    std::mt19937 random(200 + seed);
    for (unsigned quarter = 0; quarter < kQuarters; ++quarter) {
      if (game.game().phase() == Phase::kMissionEnd)
        break;
      for (std::size_t p = 0; p < kPlayers; ++p)
        randomPlay(game, random, p, 40);
      EOS_REQUIRE(game.process(Command{NextQuarter{}}));
      const GameState &state = game.game().state();
      for (std::size_t seat = 0; seat < kPlayers; ++seat) {
        if (setup.players[seat].kind != PlayerKind::kHuman)
          continue;
        const GameState view = eos::net::seatView(state, seat);
        for (const auto &vehicle : state.vehicles) {
          for (const auto &load : vehicle.loads)
            otherLoads += load.player != seat;
        }
        otherGifts += state.gift_results.size() - view.gift_results.size();
        // The seat's own gifts are complete; one of others names neither its giver nor its level.
        const auto sameGift = [](const auto &x, const auto &y) {
          return x.giver == y.giver && x.recipient == y.recipient && x.kind == y.kind &&
              x.item == y.item && x.amount == y.amount && x.letter == y.letter &&
              x.progress == y.progress && x.arrived == y.arrived;
        };
        std::size_t next = 0;
        for (const auto &gift : state.gift_results) {
          if (gift.giver != seat && gift.recipient != seat)
            continue;
          EOS_REQUIRE(next < view.gift_results.size());
          EOS_REQUIRE(sameGift(gift, view.gift_results[next++]));
        }
        for (; next < view.gift_results.size(); ++next) {
          const auto &gift = view.gift_results[next];
          EOS_REQUIRE(gift.arrived && gift.recipient != seat);
          EOS_REQUIRE(gift.giver == gift.recipient && gift.letter == 0 && gift.progress == 0);
          ++blankGifts;
        }
        Controller full, seen;
        const auto a = eos::state::save(state);
        const auto b = eos::state::save(view);
        EOS_REQUIRE(a && b);
        EOS_REQUIRE(static_cast<bool>(full.load(a.blob)));
        EOS_REQUIRE(static_cast<bool>(seen.load(b.blob)));
        compare.all(full.game(), seen.game(), seat);
        // The seat's own moves: the same commands pass on both, and the screens stay the same.
        unsigned accepted = 0;
        for (unsigned n = 0; n < 3000 && accepted < 20; ++n) {
          const Command command = randomCommand(random, seen.game().state(), seat, true);
          const auto there = seen.process(command);
          const auto here = full.process(command);
          EOS_REQUIRE(there.allowed == here.allowed && there.reason == here.reason);
          accepted += there.allowed;
        }
        compare.all(full.game(), seen.game(), seat);
      }
    }
  }
  std::cout << "ui_seat_view: screens compared " << compare.screens << ", loads of others hidden "
            << otherLoads << ", gift results hidden " << otherGifts << ", without giver and level "
            << blankGifts << '\n';
  EOS_REQUIRE(otherLoads > 0 && otherGifts > 0 && blankGifts > 0);
  // The comparison sees a difference that is on screen.
  {
    SetupGame setup;
    setup.players[0] = {"Seat 1", PlayerKind::kHuman};
    for (std::size_t p = 1; p < kPlayers; ++p)
      setup.players[p].kind = PlayerKind::kEmpty;
    Controller game;
    EOS_REQUIRE(game.process(Command{setup}));
    GameState richer = game.game().state();
    richer.players[0].cash = eos::model::Megacredits::from_ticks_unchecked(123456);
    Controller other;
    EOS_REQUIRE(static_cast<bool>(other.load(eos::state::save(richer).blob)));
    fe::UiState ui;
    ui.screen = fe::Screen::Gameplay;
    ui.tab = fe::Tab::Balance;
    compare.full.draw(game.game(), ui);
    compare.view.draw(other.game(), ui);
    EOS_REQUIRE(compare.full.picture != compare.view.picture);
  }
  std::cout << "ui_seat_view passed\n";
  return 0;
}
