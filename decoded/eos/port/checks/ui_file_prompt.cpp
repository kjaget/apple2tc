// The game's own save and load dialog (no system file dialog): a typed name and a listed file are
// chosen, two presses on a saved game load it, an existing file is named as an overwrite and Enter
// alone does not take it, Cancel and Esc choose nothing and end a pending Save and Quit. The host's
// part (folder, file I/O) is played here by hand.
#include <iostream>
#include <string>
#include <vector>

#include "UiFixture.hpp"

namespace {

using namespace eos::checks;

void open(
    UiFixture &f,
    bool saving,
    const std::vector<std::string> &files,
    const std::vector<fe::SavedGame> &games = {}) {
  fe::openFilePrompt(f.ui, saving, "/saves", files, games);
  f.frames(4);
  EOS_REQUIRE(f.ui.modal == fe::Modal::FilePrompt && f.drawn("File name"));
}

void checkSave(const Setting &setting) {
  // The default name, then an existing one.
  {
    UiFixture f(setting);
    f.start();
    open(f, true, {"a.eos", "b.eos"});
    EOS_REQUIRE(f.drawn("/saves") && f.drawn("a.eos##file"));
    EOS_REQUIRE(f.enabled("Save##filePrompt") && !f.drawn("Overwrite##filePrompt"));
    f.key(ImGuiKey_Enter);
    EOS_REQUIRE(f.ui.filePrompt.chosen == "game.eos");
    f.ui.filePrompt.chosen.reset();
    EOS_REQUIRE(
        f.click("b.eos##file") && f.ui.filePrompt.name == "b.eos" && !f.ui.filePrompt.chosen);
    EOS_REQUIRE(
        f.drawn("This replaces the saved game of that name.") && !f.drawn("Save##filePrompt"));
    EOS_REQUIRE(
        f.click("b.eos##file") && !f.ui.filePrompt.chosen); // two presses load, they never save
    EOS_REQUIRE(f.click("Overwrite##filePrompt") && f.ui.filePrompt.chosen == "b.eos");
  }
  // A typed name; without its suffix it is the same file, and Enter alone does not overwrite it.
  {
    UiFixture f(setting);
    f.start();
    open(f, true, {"a.eos"});
    EOS_REQUIRE(f.click("File name"));
    f.key(ImGuiKey_End);
    for (std::size_t i = f.ui.filePrompt.name.size(); i > 0; --i)
      f.key(ImGuiKey_Backspace);
    EOS_REQUIRE(f.ui.filePrompt.name.empty() && !f.enabled("Save##filePrompt"));
    f.type("a");
    EOS_REQUIRE(f.ui.filePrompt.name == "a" && f.drawn("Overwrite##filePrompt"));
    f.key(ImGuiKey_Enter);
    EOS_REQUIRE(!f.ui.filePrompt.chosen && f.ui.modal == fe::Modal::FilePrompt);
    f.key(ImGuiKey_Escape);
    EOS_REQUIRE(f.ui.modal == fe::Modal::None && !f.ui.filePrompt.chosen);
  }
  // Cancel ends a pending save and go.
  {
    UiFixture f(setting);
    f.start();
    fe::beginSaveAndLeave(f.ui);
    open(f, true, {});
    EOS_REQUIRE(f.drawn("No saved games here") && f.click("Cancel##filePrompt"));
    EOS_REQUIRE(f.ui.modal == fe::Modal::None && !f.ui.leaveAfterSave && !f.ui.quit);
  }
}

// From the title screen: nothing to load without a name.
void checkLoad(const Setting &setting) {
  UiFixture f(setting);
  std::vector<fe::SavedGame> games(3);
  games[0].readable = games[2].readable = true;
  games[0].missionName = "Research";
  games[0].date = "Winter 1997";
  games[0].quarter = 4;
  games[0].limit = 12;
  games[2].missionName = "Lunar Base";
  games[2].network = games[2].ended = true;
  games[2].quarter = 9;
  open(f, false, {"a.eos", "bad.eos", "c.eos"}, games);
  EOS_REQUIRE(f.drawn("Load##filePrompt") && !f.enabled("Load##filePrompt"));
  EOS_REQUIRE(
      f.drawn("Research, Winter 1997, quarter 4 of 12") &&
      f.drawn("Lunar Base, network game, ended after 9 quarters"));
  EOS_REQUIRE(f.drawn("bad.eos") && f.drawn("Cannot be read"));
  f.key(ImGuiKey_Enter);
  EOS_REQUIRE(!f.ui.filePrompt.chosen);
  EOS_REQUIRE(
      f.click("a.eos##file") && f.click("Load##filePrompt") && f.ui.filePrompt.chosen == "a.eos");
  // One press chooses, two load.
  f.ui.filePrompt.chosen.reset();
  f.frames(40);
  EOS_REQUIRE(f.click("c.eos##file") && f.ui.filePrompt.name == "c.eos" && !f.ui.filePrompt.chosen);
  f.frames(40); // too long for the second of a pair
  EOS_REQUIRE(f.click("a.eos##file") && !f.ui.filePrompt.chosen);
  EOS_REQUIRE(f.click("a.eos##file") && f.ui.filePrompt.chosen == "a.eos");
  // What went wrong is told, and the dialog stays.
  f.ui.filePrompt.chosen.reset();
  f.ui.filePrompt.error = "The file is damaged.";
  f.frames(2);
  EOS_REQUIRE(f.drawn("The file is damaged.") && f.ui.modal == fe::Modal::FilePrompt);
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkSave(setting);
    checkLoad(setting);
  });
  std::cout << "ui_file_prompt passed\n";
  return 0;
}
