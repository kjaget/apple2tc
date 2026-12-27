// The end of a quarter, of a game and of the program. End this quarter: each page reports, a press
// on a report goes to its page, Enter ends the quarter. Leaving: closing the window and "Main Menu"
// open ConfirmQuit during a game; Cancel and Esc keep playing; without saving leaves; save and go
// leaves only after a saved file, and a cancelled or failed save returns to the game. On the title
// screen a request to quit quits at once. The host's part in saving is answered here by hand.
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

// Where the leaving leads, and how the question for it reads.
struct Way {
  fe::LeaveTo to;
  const char *question, *save, *without;
};
constexpr Way kQuitting{
    fe::LeaveTo::Program,
    "Quit the game?",
    "Save and Quit",
    "Quit without saving"};
constexpr Way kToTitle{
    fe::LeaveTo::Title,
    "Leave this game?",
    "Save and Leave",
    "Leave without saving"};

void ask(UiFixture &f, const Way &way) {
  if (way.to == fe::LeaveTo::Program)
    fe::requestQuit(f.ui);
  else
    fe::requestMainMenu(f.ui);
}

void openQuestion(UiFixture &f, const Way &way) {
  ask(f, way);
  EOS_REQUIRE(f.ui.modal == fe::Modal::ConfirmQuit && f.ui.leaveTo == way.to);
  f.frames(4);
  EOS_REQUIRE(f.drawn(way.question) && f.drawn(way.save));
  EOS_REQUIRE(f.drawn(way.without) && f.drawn("Cancel") && !f.ui.quit);
}

// In the game, which is as it was.
bool playing(const UiFixture &f) {
  return !f.ui.quit && !f.ui.leaveAfterSave && f.ui.screen == fe::Screen::Gameplay &&
      !f.game().state().stations.empty();
}

// Gone where the way leads; on the title screen nothing of the game is left.
bool gone(const UiFixture &f, const Way &way) {
  if (f.ui.leaveAfterSave || f.ui.titleDue)
    return false;
  if (way.to == fe::LeaveTo::Program)
    return f.ui.quit;
  return !f.ui.quit && f.ui.screen == fe::Screen::Title && f.ui.modal == fe::Modal::None &&
      f.game().state().stations.empty() && f.drawn("New Game");
}

void checkLeaving(const Setting &setting, const Way &way) {
  // Cancel keeps playing, and so does Esc; a dialog that was open comes back.
  {
    UiFixture f(setting);
    f.start();
    openQuestion(f, way);
    EOS_REQUIRE(f.click("Cancel") && f.ui.modal == fe::Modal::None && playing(f));
    EOS_REQUIRE(f.click("Encyclopedia") && f.ui.modal == fe::Modal::Encyclopedia);
    openQuestion(f, way);
    EOS_REQUIRE(f.click("Cancel") && f.ui.modal == fe::Modal::Encyclopedia && playing(f));
    f.ui.modal = fe::Modal::News;
    openQuestion(f, way);
    f.key(ImGuiKey_Escape);
    EOS_REQUIRE(f.ui.modal == fe::Modal::News && playing(f));
    f.closeDialogs();
    // A second request while it asks changes nothing.
    openQuestion(f, way);
    ask(f, way);
    EOS_REQUIRE(f.ui.modal == fe::Modal::ConfirmQuit && f.ui.leaveTo == way.to && !f.ui.quit);
    EOS_REQUIRE(f.click(way.without) && saveRequests(f) == 0);
    f.frames(2);
    EOS_REQUIRE(gone(f, way));
  }

  // Save and go asks for the file, and goes only once it is saved.
  {
    UiFixture f(setting);
    f.start();
    openQuestion(f, way);
    EOS_REQUIRE(f.click(way.save));
    EOS_REQUIRE(
        saveRequests(f) == 1 && f.ui.leaveAfterSave && !f.ui.quit && !f.ui.titleDue &&
        f.ui.screen == fe::Screen::Gameplay && !f.game().state().stations.empty() &&
        f.ui.modal == fe::Modal::None);
    fe::saveDialogDone(f.ui, fe::SaveDialog::Saved);
    f.frames(2);
    EOS_REQUIRE(gone(f, way));
  }

  // Cancelled: back in the game, and a later save does not leave it.
  {
    UiFixture f(setting);
    f.start();
    openQuestion(f, way);
    EOS_REQUIRE(f.click(way.save));
    fe::saveDialogDone(f.ui, fe::SaveDialog::Cancelled);
    EOS_REQUIRE(playing(f) && f.ui.modal == fe::Modal::None);
    EOS_REQUIRE(f.ui.status == "Leaving canceled: the game was not saved");
    fe::saveDialogDone(f.ui, fe::SaveDialog::Saved); // an ordinary Save Game
    f.frames(2);
    EOS_REQUIRE(playing(f));
  }

  // So it is when the game's own prompt is left with Esc.
  {
    UiFixture f(setting);
    f.start();
    openQuestion(f, way);
    EOS_REQUIRE(f.click(way.save));
    fe::openFilePrompt(f.ui, true, "/saves", {});
    f.frames(6);
    f.key(ImGuiKey_Escape);
    EOS_REQUIRE(playing(f) && f.ui.modal == fe::Modal::None);
  }

  // A save and go that was never answered is dropped by "Save Game".
  {
    UiFixture f(setting);
    f.start();
    openQuestion(f, way);
    EOS_REQUIRE(f.click(way.save));
    EOS_REQUIRE(f.click("Save Game") && saveRequests(f) == 2 && !f.ui.leaveAfterSave);
    fe::saveDialogDone(f.ui, fe::SaveDialog::Saved);
    f.frames(2);
    EOS_REQUIRE(playing(f));
  }

  // The write failed: back in the game. While the file is asked for, a request to leave or to
  // quit does nothing.
  {
    UiFixture f(setting);
    f.start();
    openQuestion(f, way);
    EOS_REQUIRE(f.click(way.save));
    fe::saveDialogDone(f.ui, fe::SaveDialog::Failed);
    EOS_REQUIRE(playing(f));
    openQuestion(f, way);
    EOS_REQUIRE(f.click(way.save));
    fe::requestQuit(f.ui);
    fe::requestMainMenu(f.ui);
    EOS_REQUIRE(f.click("Main Menu##foot"));
    EOS_REQUIRE(f.ui.modal == fe::Modal::None && f.ui.leaveTo == way.to && !f.ui.quit);
  }
}

void checkQuit(const Setting &setting) {
  // Title and setup screens: nothing to lose, so the request quits at once.
  {
    UiFixture f(setting);
    fe::requestQuit(f.ui);
    EOS_REQUIRE(f.ui.quit && f.ui.modal == fe::Modal::None);
  }

  checkLeaving(setting, kQuitting);
  checkLeaving(setting, kToTitle);

  // The key in the foot asks about the title screen. Closing the window then turns the question
  // into the one about quitting.
  UiFixture f(setting);
  f.start();
  EOS_REQUIRE(f.click("Main Menu##foot") && f.ui.modal == fe::Modal::ConfirmQuit);
  EOS_REQUIRE(f.drawn(kToTitle.question) && !f.drawn(kQuitting.question));
  openQuestion(f, kQuitting);
  EOS_REQUIRE(!f.drawn(kToTitle.question));
  EOS_REQUIRE(f.click(kQuitting.without) && f.ui.quit);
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
