// What all dialogs have in common, on each of them (demo/Pages.cpp): a dialog stands in the middle
// of the screen, behind it nothing can be pressed, Esc closes it, and when its page goes away it
// does not stay behind and block the next one.
#include <cmath>
#include <iostream>
#include <map>

#include "UiFixture.hpp"
#include "demo/Pages.hpp"

namespace {

using namespace eos::checks;

const ImGuiWindow *openDialog() {
  return ImGui::GetTopMostPopupModal();
}

// Returns whether there was something of the page to press beside the dialog.
bool checkDialog(const Setting &setting, const Page &page, const eos::app::GameSession &played) {
  UiFixture f(setting);
  f.applies = false;
  f.session = played;
  const auto open = [&] {
    f.ui = stateOf(page, f.game());
    f.frames(6);
  };
  open();
  const auto modal = f.ui.modal;
  const ImGuiWindow *window = openDialog();
  EOS_REQUIRE(window != nullptr);
  const ImVec2 lo = window->Pos, hi(lo.x + window->Size.x, lo.y + window->Size.y);
  const float width = static_cast<float>(setting.width),
              height = static_cast<float>(setting.height);
  EOS_REQUIRE(lo.x >= 0 && lo.y >= 0 && hi.x <= width && hi.y <= height);
  EOS_REQUIRE(std::fabs(lo.x + hi.x - width) <= 2.0f && std::fabs(lo.y + hi.y - height) <= 2.0f);

  // A key of the page behind it.
  const bool title = f.ui.screen == fe::Screen::Title;
  const ImVec2 behind = f.middleOf(title ? "Quit" : "Probes");
  const bool beside =
      behind.x < lo.x - 40 || behind.x > hi.x + 40 || behind.y < lo.y - 10 || behind.y > hi.y + 10;
  if (beside) {
    const auto tab = f.ui.tab;
    f.clickAt(behind);
    EOS_REQUIRE(
        f.ui.modal == modal && f.ui.tab == tab && f.sent.empty() && f.ui.netRequests.empty() &&
        openDialog() == window);
  }

  // Esc. After a briefing comes the news.
  f.key(ImGuiKey_Escape);
  if (modal == fe::Modal::Briefing) {
    EOS_REQUIRE(f.ui.modal == fe::Modal::News);
    f.frames(3);
    f.key(ImGuiKey_Escape);
  }
  EOS_REQUIRE(f.ui.modal == fe::Modal::None && openDialog() == nullptr);
  f.clickAt(behind);
  EOS_REQUIRE(title ? f.sent.size() == 1 : f.ui.tab == fe::Tab::Probes);

  // The page goes away under it, as when a network game ends.
  open();
  EOS_REQUIRE(openDialog() != nullptr);
  f.ui = fe::UiState();
  f.ui.screen = title ? fe::Screen::Network : fe::Screen::Title;
  f.frames(4);
  EOS_REQUIRE(openDialog() == nullptr);
  EOS_REQUIRE(
      title ? f.click("Back") && f.ui.screen == fe::Screen::Title
            : f.click("New Game") && f.ui.screen == fe::Screen::NewGameSetup);
  return beside;
}

} // namespace

int main() {
  std::map<Demo, eos::app::GameSession> games;
  inEverySetting([&](const Setting &setting) {
    std::size_t dialogs = 0, besides = 0;
    for (const auto &page : pages()) {
      auto made = games.find(page.game);
      if (made == games.end())
        made = games.emplace(page.game, demoGame(page.game)).first;
      if (stateOf(page, made->second.game()).modal == fe::Modal::None)
        continue;
      ++dialogs;
      besides += checkDialog(setting, page, made->second) ? 1 : 0;
    }
    std::cout << "  " << dialogs << " dialogs, " << besides
              << " with something to press beside them\n";
    EOS_REQUIRE(dialogs > 50 && besides > 10); // in a small window most of them cover the page
  });
  std::cout << "ui_dialogs passed\n";
  return 0;
}
