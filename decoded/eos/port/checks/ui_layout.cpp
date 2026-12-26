// On every page, dialog and pop-up (demo/Pages.cpp) nothing that can be pressed lies over another
// thing or is cut off by the edge of what does not scroll, and no text is shortened, but for a name
// of the widest letters: in window sizes from 1024 x 768 up, both views and both sizes of the text.
#include <algorithm>
#include <cfloat>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/host/Frame.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/skin/Skin.hpp"
#include "Require.hpp"
#include "demo/DemoGame.hpp"
#include "demo/Pages.hpp"
#include "imgui.h"
#include "imgui_internal.h"

namespace {

namespace fe = eos::frontend;
namespace skin = eos::skin;

// Collects what can be pressed in a frame, as far as it is to be seen.
class Layout : public eos::imgui::Headless {
public:
  std::set<std::string> found; // what is wrong
  std::size_t keys{0};

  void begin() {
    items_.clear();
    found.clear();
  }

  void record(const std::string &label, ImVec2 lo, ImVec2 hi, bool clickable) override {
    Headless::record(label, lo, hi, clickable);
    if (!clickable) {
      if (label.find("##cut") != std::string::npos && label.rfind("WWWW", 0) != 0)
        found.insert("shortened: " + label);
      return;
    }
    const ImGuiWindow *window = ImGui::GetCurrentWindow();
    const ImRect clip = window->ClipRect;
    const ImRect whole(lo, hi);
    ImRect seen = whole;
    seen.ClipWith(clip);
    if (seen.GetWidth() > 0.0f && seen.GetHeight() > 0.0f)
      items_.push_back({label, seen, (window->RootWindow->Flags & ImGuiWindowFlags_Popup) != 0});
    const bool cut = seen.GetWidth() < whole.GetWidth() - kSlack ||
        seen.GetHeight() < whole.GetHeight() - kSlack;
    if (cut && window->ScrollMax.x <= 0.0f && window->ScrollMax.y <= 0.0f)
      found.insert("cut off: " + label);
  }

  void compare() {
    keys += items_.size();
    for (std::size_t i = 0; i < items_.size(); ++i) {
      for (std::size_t j = i + 1; j < items_.size(); ++j) {
        const Item &a = items_[i], &b = items_[j];
        ImRect common = a.seen;
        common.ClipWith(b.seen);
        // A pop-up lies over the page, and the keys of a lab lie on its card.
        if (a.popup == b.popup && isGoal(a) == isGoal(b) && common.GetWidth() > kSlack &&
            common.GetHeight() > kSlack)
          found.insert("over each other: " + a.label + " and " + b.label);
      }
    }
  }

private:
  static constexpr float kSlack = 1.5f; // px, for rounding
  struct Item {
    std::string label;
    ImRect seen;
    bool popup;
  };
  std::vector<Item> items_;

  static bool isGoal(const Item &item) {
    return item.label.find("##goal") != std::string::npos;
  }
};

struct Setting {
  int width, height;
  skin::View view;
  bool large;
};

std::vector<Setting> settings() {
  constexpr std::pair<int, int> kSizes[] = {
      {1024, 768},
      {1280, 720},
      {1366, 768},
      {1440, 900},
      {1600, 900},
      {1920, 1080},
      {1920, 1200},
      {2560, 1080},
      {2560, 1440},
      {3440, 1440}};
  std::vector<Setting> list;
  for (const auto &[width, height] : kSizes) {
    for (const auto view : {skin::View::kOpen, skin::View::kWhole}) {
      list.push_back({width, height, view, true});
      if (std::min(width / 1920.0f, height / 1080.0f) >=
          0.8f) // smaller ones always have the large text
        list.push_back({width, height, view, false});
    }
  }
  return list;
}

} // namespace

int main() {
  Layout gui;
  skin::setStill(true);
  std::map<eos::checks::Demo, eos::app::GameSession> games;
  std::map<std::string, std::set<std::string>> wrong; // what, and where
  std::size_t seen = 0;
  for (const auto &page : eos::checks::pages()) {
    auto made = games.find(page.game);
    if (made == games.end())
      made = games.emplace(page.game, eos::checks::demoGame(page.game)).first;
    const auto &game = made->second.game();
    for (const auto &setting : settings()) {
      ImGui::GetIO().DisplaySize =
          ImVec2(static_cast<float>(setting.width), static_cast<float>(setting.height));
      skin::setView(setting.view);
      skin::setLargeText(setting.large);
      auto ui = stateOf(page, game);
      const auto frames = [&](int count) {
        for (int i = 0; i < count; ++i) {
          fe::Intents out; // nothing is played
          gui.begin();
          gui.frame([&] { fe::host::drawFrame(game, ui, out); });
        }
      };
      if (!ImGui::GetCurrentContext()->OpenPopupStack.empty()) // of the page before
        ImGui::ClosePopupToLevel(0, false);
      ImGui::GetIO().AddMousePosEvent(-FLT_MAX, -FLT_MAX);
      frames(4);
      for (const auto &press : page.presses) {
        ImVec2 lo, hi;
        EOS_REQUIRE(gui.bounds(press.label, lo, hi));
        ImGui::GetIO().AddMousePosEvent((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f);
        ImGui::GetIO().AddMouseButtonEvent(press.right ? 1 : 0, true);
        frames(2);
        ImGui::GetIO().AddMouseButtonEvent(press.right ? 1 : 0, false);
        frames(5);
        EOS_REQUIRE(!ImGui::GetCurrentContext()->OpenPopupStack.empty());
      }
      gui.compare();
      ++seen;
      const std::string where = page.name + " " + std::to_string(setting.width) + "x" +
          std::to_string(setting.height) + " " + skin::viewName(setting.view) +
          (setting.large ? " large" : "");
      for (const auto &what : gui.found)
        wrong[what].insert(where);
    }
  }
  std::cout << seen << " pages, " << gui.keys << " things to press\n";
  for (const auto &[what, where] : wrong)
    std::cout << where.size() << " times " << what << ", first on " << *where.begin() << "\n";
  EOS_REQUIRE(wrong.empty());
  return 0;
}
