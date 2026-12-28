#pragma once

#include <cstddef>
#include <functional>
#include <iostream>
#include <string>
#include <utility>
#include <variant>
#include <vector>

#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/host/Frame.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/skin/Skin.hpp"
#include "../game/queries/News.hpp"
#include "../state/State.hpp"
#include "Require.hpp"
#include "demo/DemoGame.hpp"
#include "imgui.h"
#include "imgui_internal.h"

// The whole front end and a game, without a window: what the ui_ checks press and type on.
namespace eos::checks {

namespace fe = eos::frontend;
namespace q = eos::game::queries;

// How the pages are seen. The look is the one that EOS_CHECK_LOOK names (Headless).
struct Setting {
  skin::View view{skin::View::kOpen};
  int width{1920}, height{1080};
};

// Runs `check` in both views, in a large window and in a small one, whose text is larger.
template <typename Check>
void inEverySetting(Check check) {
  for (const auto view : {skin::View::kOpen, skin::View::kWhole}) {
    for (const auto &[width, height] : {std::pair(1920, 1080), std::pair(1280, 720)}) {
      std::cout << skin::viewName(view) << ", " << width << " x " << height
                << std::endl; // before it may fail
      check(Setting{view, width, height});
    }
  }
}

// The shapes of `corners` corners that the last frame drew in just this colour.
inline std::vector<std::vector<ImVec2>> drawnIn(ImU32 colour, std::size_t corners) {
  std::vector<std::vector<ImVec2>> shapes;
  const ImDrawData *data = ImGui::GetDrawData();
  EOS_REQUIRE(data != nullptr);
  for (int list = 0; list < data->CmdListsCount; ++list) {
    std::vector<ImVec2> points;
    for (const auto &vertex : data->CmdLists[list]->VtxBuffer) {
      if (vertex.col == colour)
        points.push_back(vertex.pos);
    }
    EOS_REQUIRE(points.size() % corners == 0);
    for (auto at = points.begin(); at != points.end(); at += static_cast<std::ptrdiff_t>(corners))
      shapes.emplace_back(at, at + static_cast<std::ptrdiff_t>(corners));
  }
  return shapes;
}

class UiFixture {
public:
  struct Sent {
    app::Intent intent;
    bool accepted;
  };

  app::GameSession session;
  fe::UiState ui;
  imgui::Headless headless;
  std::vector<Sent> sent; // all that the pages asked for
  bool applies{true}; // false, as in a network game: what they ask for is not done at once

  // The title screen.
  explicit UiFixture(const Setting &setting = {}) : headless(setting.width, setting.height) {
    skin::setView(setting.view);
    skin::setLargeText(false);
    frames(2);
  }

  const game::Game &game() const {
    return session.game();
  }

  // A new game: mission 0, seed 0, slot 1 Human, slot 2 Computer and the defaults of that mission,
  // but for what `change` does to the form. Its briefing and its news are closed again.
  void start(const std::function<void(fe::UiState &)> &change = {}) {
    if (ui.screen == fe::Screen::Gameplay)
      send(fe::BackToTitle{});
    fe::openNewGame(ui);
    ui.setup.seed = 0;
    fe::setMission(ui, 0);
    fe::setSlotType(ui.setup, 1, game::PlayerKind::kComputer);
    if (change)
      change(ui);
    send(fe::setupGameOf(ui.setup));
    EOS_REQUIRE(ui.screen == fe::Screen::Gameplay && ui.modal == fe::Modal::Briefing);
    closeDialogs();
  }

  // A game after some play.
  void start(Demo demo) {
    load(demoGame(demo).save().blob);
  }

  void load(const state::Blob &blob) {
    const auto outcome = session.load(blob);
    EOS_REQUIRE(outcome.accepted);
    fe::afterOutcome(ui, outcome, game());
    closeDialogs();
  }

  // Changes the game as it would be saved. What the front end shows stays as it is.
  template <typename Change>
  void edit(Change change) {
    state::GameState state;
    EOS_REQUIRE(static_cast<bool>(state::load(state, session.save().blob)));
    change(state);
    const auto saved = state::save(state);
    EOS_REQUIRE(static_cast<bool>(saved));
    EOS_REQUIRE(session.load(saved.blob).accepted);
    frames(2);
  }

  // Applies intents as the program does. Returns whether all were accepted.
  bool apply(const fe::Intents &intents) {
    if (intents.list.empty())
      return true;
    const auto outcomes = session.apply(intents);
    bool all = true;
    for (const auto &outcome : outcomes)
      all = all && outcome.accepted;
    fe::afterOutcomes(ui, outcomes, game());
    return all;
  }
  void send(app::Intent intent) {
    fe::Intents one;
    one.list.push_back(std::move(intent));
    const bool accepted = apply(one);
    if (!accepted)
      std::cerr << "refused: " << ui.status << '\n';
    EOS_REQUIRE(accepted);
  }

  // Places the module on the station at the first cell that the game allows, and returns the cell.
  std::size_t place(std::size_t station, std::size_t module) {
    std::string reason;
    for (unsigned turn = 0; turn < 4; ++turn) {
      for (std::size_t cell = 0; cell < 144; ++cell) {
        const auto rotation = static_cast<game::construction::Rotation>(turn);
        auto command = fe::place(0, station, cell / 12, cell % 12, module, rotation, false);
        const auto answer = game().checkPlaceModule(std::get<game::PlaceModule>(command));
        reason = answer.reason;
        if (!answer.allowed)
          continue;
        send(std::move(command));
        return cell;
      }
    }
    std::cerr << "no place for module " << module << " on station " << station << ": " << reason
              << '\n';
    EOS_REQUIRE(false);
    return 0;
  }

  void closeDialogs() {
    while (ui.modal != fe::Modal::None)
      EOS_REQUIRE(fe::closeTopModal(ui, game()));
    frames(2);
  }

  // One frame; what the pages ask for is done.
  void frame() {
    fe::Intents out;
    headless.frame([&] { fe::host::drawFrame(game(), ui, out); });
    const std::size_t first = sent.size();
    for (const auto &intent : out.list)
      sent.push_back({intent, false});
    if (out.list.empty() || !applies)
      return;
    const auto outcomes = session.apply(out);
    for (std::size_t i = 0; i < outcomes.size(); ++i)
      sent[first + i].accepted = outcomes[i].accepted;
    fe::afterOutcomes(ui, outcomes, game());
  }
  void frames(int count) {
    for (int i = 0; i < count; ++i)
      frame();
  }

  bool drawn(const std::string &label) const {
    return headless.drawn(label);
  }

  // One more frame, and all that is drawn in it, also what has the same label.
  struct Item {
    std::string label;
    ImVec2 lo, hi;
    bool clickable;
  };
  std::vector<Item> items() {
    struct Collector : imgui::Recorder {
      imgui::Recorder *next{};
      std::vector<Item> found;
      void record(const std::string &label, ImVec2 lo, ImVec2 hi, bool clickable) override {
        found.push_back({label, lo, hi, clickable});
        next->record(label, lo, hi, clickable);
      }
    } collector;
    collector.next = &headless;
    fe::Intents none;
    headless.frame([&] {
      imgui::setRecorder(&collector);
      fe::host::drawFrame(game(), ui, none);
    });
    EOS_REQUIRE(none.list.empty());
    return collector.found;
  }
  // Whether it is there and can be pressed.
  bool enabled(const std::string &label) const {
    return headless.enabled(label);
  }

  // Whether a tip is shown at the mouse.
  bool tip() const {
    for (const ImGuiWindow *window : ImGui::GetCurrentContext()->Windows) {
      if (window->WasActive && (window->Flags & ImGuiWindowFlags_Tooltip) != 0)
        return true;
    }
    return false;
  }

  // Whether the News is open at this item: with its quarter, where it comes from, its topic and all
  // its sentences, which begin with a capital letter here.
  bool newsShown(std::size_t item) const {
    const auto pages = q::newsPages(game());
    if (ui.modal != fe::Modal::News || ui.newsItem != item || item >= pages.size())
      return false;
    const auto &page = pages[item];
    const std::string topic = page.topic.substr(page.topic.find(':') + 1);
    bool all = drawn(skin::upper(page.quarter.substr(0, page.quarter.find(" - ")))) &&
        drawn(page.from) && drawn(skin::upper(q::tidyNewsLine(topic)));
    for (std::string line : page.lines) {
      if (!line.empty())
        line[0] = skin::upper(line.substr(0, 1))[0];
      all = all && drawn(line);
    }
    return all && drawn(std::to_string(item + 1) + " of " + std::to_string(pages.size()));
  }

  // Presses what has this label; false when nothing to press has it. A press takes three frames,
  // and a dialog that opens by it some more to find its size.
  bool click(const std::string &label) {
    if (!headless.click(label))
      return false;
    frames(6);
    return true;
  }
  // The mouse at a place, and a press there with the left button (0) or the right one (1).
  void pointAt(ImVec2 at) {
    ImGui::GetIO().AddMousePosEvent(at.x, at.y);
    frames(2);
  }
  void clickAt(ImVec2 at, int button = 0) {
    pointAt(at);
    ImGui::GetIO().AddMouseButtonEvent(button, true);
    frames(2);
    ImGui::GetIO().AddMouseButtonEvent(button, false);
    frames(6);
  }
  // The middle of what is drawn with this label, also when it cannot be pressed.
  ImVec2 middleOf(const std::string &label) const {
    ImVec2 lo, hi;
    EOS_REQUIRE(headless.bounds(label, lo, hi));
    return ImVec2((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f);
  }
  void pointAt(const std::string &label) {
    pointAt(middleOf(label));
  }
  void rightClick(const std::string &label) {
    clickAt(middleOf(label), 1);
  }

  void key(ImGuiKey code) {
    ImGui::GetIO().AddKeyEvent(code, true);
    frames(1);
    ImGui::GetIO().AddKeyEvent(code, false);
    frames(4);
  }
  // Into the field that has the keyboard, one character at a time; no Enter.
  void type(const std::string &characters) {
    for (const char c : characters) {
      const char one[2] = {c, '\0'};
      ImGui::GetIO().AddInputCharactersUTF8(one);
      frames(2);
    }
  }
};

} // namespace eos::checks
