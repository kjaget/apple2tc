// The end of a quarter and of the program. End this quarter: each page reports, a press on a report
// goes to its page, Enter ends the quarter. Quit: any request to leave during a game opens
// ConfirmQuit; Cancel and Esc keep playing; Quit without saving quits; Save and Quit quits only
// after a saved file, and a cancelled or failed save returns to the game. On the title screen a
// request quits at once. The host's part in saving is answered here by hand.
#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>
#include <utility>
#include <variant>

#include "../game/queries/TopBar.hpp"
#include "UiFixture.hpp"

namespace {

using namespace eos::checks;

void checkQuarter(const Setting &setting) {
  {
    UiFixture f(setting);
    f.start();
    EOS_REQUIRE(f.click("Next Quarter") && f.drawn("Stations##report"));
    EOS_REQUIRE(!f.drawn("Shuttles##report")); // without the rule
  }
  UiFixture f(setting);
  const auto quarter = [&] { return q::topBar(f.game(), 0).quarter; };
  f.start([](fe::UiState &ui) { ui.setup.shuttles = true; });
  const auto was = quarter();
  const std::pair<const char *, fe::Tab> kReports[] = {
      {"Balance", fe::Tab::Balance},
      {"Commerce", fe::Tab::Commerce},
      {"Research", fe::Tab::Research},
      {"Probes", fe::Tab::Probes},
      {"Standings", fe::Tab::Standings},
      {"Shuttles", fe::Tab::Shuttles},
      {"Stations", fe::Tab::Stations}};
  for (const auto &[name, tab] : kReports) {
    EOS_REQUIRE(
        f.click("Next Quarter") && f.ui.modal == fe::Modal::ConfirmQuarter &&
        f.drawn("End this quarter?"));
    EOS_REQUIRE(
        f.click(std::string(name) + "##report") && f.ui.modal == fe::Modal::None &&
        f.ui.tab == tab && quarter() == was);
  }
  // The pages report one after the other, each time that it is asked.
  const auto told = [&] {
    const auto items = f.items();
    return std::count_if(items.begin(), items.end(), [](const auto &item) {
      return item.label == "GO" || item.label == "HOLD";
    });
  };
  for (int time = 0; time < 2; ++time) {
    EOS_REQUIRE(f.click("Next Quarter") && told() < 7);
    f.frames(60);
    EOS_REQUIRE(told() == 7 && f.click("Cancel"));
  }
  EOS_REQUIRE(
      f.click("Next Quarter") && f.click("Cancel") && f.ui.modal == fe::Modal::None &&
      quarter() == was);
  EOS_REQUIRE(f.click("Next Quarter"));
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(f.ui.modal == fe::Modal::None && quarter() == was);
  EOS_REQUIRE(
      f.click("Next Quarter") && f.click("Yes") && quarter() == was + 1 &&
      f.ui.modal == fe::Modal::News);
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(f.ui.modal == fe::Modal::None && f.click("Next Quarter"));
  f.key(ImGuiKey_Enter);
  EOS_REQUIRE(quarter() == was + 2 && f.ui.modal == fe::Modal::News);

  // With the keyboard from key to key, Enter presses the one that is reached: here Cancel, which
  // comes after the seven reports.
  f.key(ImGuiKey_Escape);
  EOS_REQUIRE(f.click("Next Quarter") && !ImGui::GetIO().NavVisible);
  for (int i = 0; i < 8; ++i)
    f.key(ImGuiKey_Tab);
  EOS_REQUIRE(ImGui::GetIO().NavVisible && f.ui.modal == fe::Modal::ConfirmQuarter);
  f.key(ImGuiKey_Enter);
  EOS_REQUIRE(
      f.ui.modal == fe::Modal::None && f.ui.tab == fe::Tab::Stations && quarter() == was + 2);
}

std::size_t saveRequests(const UiFixture &f) {
  return static_cast<std::size_t>(std::count_if(f.sent.begin(), f.sent.end(), [](const auto &one) {
    return std::holds_alternative<fe::SaveRequested>(one.intent);
  }));
}

void openQuit(UiFixture &f) {
  fe::requestQuit(f.ui);
  EOS_REQUIRE(f.ui.modal == fe::Modal::ConfirmQuit);
  f.frames(4);
  EOS_REQUIRE(f.drawn("Quit the game?") && f.drawn("Save and Quit"));
  EOS_REQUIRE(f.drawn("Quit without saving") && f.drawn("Cancel") && !f.ui.quit);
}

void checkQuit(const Setting &setting) {
  // Title and setup screens: nothing to lose, so the request quits at once.
  {
    UiFixture f(setting);
    fe::requestQuit(f.ui);
    EOS_REQUIRE(f.ui.quit && f.ui.modal == fe::Modal::None);
  }

  // Cancel keeps playing, and so does Esc; a dialog that was open comes back.
  {
    UiFixture f(setting);
    f.start();
    openQuit(f);
    EOS_REQUIRE(f.click("Cancel") && f.ui.modal == fe::Modal::None && !f.ui.quit);
    EOS_REQUIRE(f.click("Encyclopedia") && f.ui.modal == fe::Modal::Encyclopedia);
    openQuit(f);
    EOS_REQUIRE(f.click("Cancel") && f.ui.modal == fe::Modal::Encyclopedia && !f.ui.quit);
    f.ui.modal = fe::Modal::News;
    openQuit(f);
    f.key(ImGuiKey_Escape);
    EOS_REQUIRE(f.ui.modal == fe::Modal::News && !f.ui.quit);
    f.closeDialogs();
    // A second request while it asks changes nothing.
    openQuit(f);
    fe::requestQuit(f.ui);
    EOS_REQUIRE(f.ui.modal == fe::Modal::ConfirmQuit && !f.ui.quit);
    EOS_REQUIRE(f.click("Quit without saving") && f.ui.quit && saveRequests(f) == 0);
  }

  // Save and Quit asks for the file, and quits only once it is saved.
  {
    UiFixture f(setting);
    f.start();
    openQuit(f);
    EOS_REQUIRE(f.click("Save and Quit"));
    EOS_REQUIRE(
        saveRequests(f) == 1 && f.ui.quitAfterSave && !f.ui.quit && f.ui.modal == fe::Modal::None);
    fe::saveDialogDone(f.ui, fe::SaveDialog::Saved);
    EOS_REQUIRE(f.ui.quit && !f.ui.quitAfterSave);
  }

  // Cancelled: back in the game, and a later save does not quit.
  {
    UiFixture f(setting);
    f.start();
    openQuit(f);
    EOS_REQUIRE(f.click("Save and Quit"));
    fe::saveDialogDone(f.ui, fe::SaveDialog::Cancelled);
    EOS_REQUIRE(!f.ui.quit && !f.ui.quitAfterSave && f.ui.modal == fe::Modal::None);
    fe::saveDialogDone(f.ui, fe::SaveDialog::Saved); // an ordinary Save Game
    EOS_REQUIRE(!f.ui.quit);
    f.frames(2);
  }

  // The write failed: back in the game. A request to quit while the file is asked for is ignored.
  {
    UiFixture f(setting);
    f.start();
    openQuit(f);
    EOS_REQUIRE(f.click("Save and Quit"));
    fe::saveDialogDone(f.ui, fe::SaveDialog::Failed);
    EOS_REQUIRE(!f.ui.quit && !f.ui.quitAfterSave);
    openQuit(f);
    EOS_REQUIRE(f.click("Save and Quit"));
    fe::requestQuit(f.ui);
    EOS_REQUIRE(f.ui.modal == fe::Modal::None && !f.ui.quit);
  }
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkQuarter(setting);
    checkQuit(setting);
  });
  std::cout << "ui_quit passed\n";
  return 0;
}
