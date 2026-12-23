// The game's own save and load prompt (no system file dialog): a typed name and a listed file
// are chosen, an existing file is named as an overwrite and Enter alone does not take it,
// Cancel and Esc choose nothing and end a pending Save and Quit. The host's part (folder,
// file I/O) is played here by hand.
#include "../app/GameSession.hpp"
#include "../frontend/Intents.hpp"
#include "../frontend/UiState.hpp"
#include "../frontend/host/Frame.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "Require.hpp"

namespace {

namespace fe = eos::frontend;

struct Rig {
  eos::app::GameSession session;
  fe::UiState ui;
  eos::imgui::Headless gui{1280, 720};

  void frames(int n) {
    for (int i = 0; i < n; ++i) {
      fe::Intents out;
      gui.frame([&] { fe::host::drawFrame(session.game(), ui, out); });
      if (!out.list.empty())
        fe::afterOutcomes(ui, session.apply(out), session.game());
    }
  }
  bool click(const std::string &label) {
    frames(1);
    if (!gui.click(label))
      return false;
    frames(4);
    return true;
  }
  void key(ImGuiKey code) {
    ImGui::GetIO().AddKeyEvent(code, true);
    frames(2);
    ImGui::GetIO().AddKeyEvent(code, false);
    frames(2);
  }
  void startGame() {
    fe::openNewGame(ui);
    ui.setup.seed = 0;
    frames(2);
    EOS_REQUIRE(click("Start") && click("Begin"));
    EOS_REQUIRE(fe::closeTopModal(ui, session.game()));
    frames(2);
  }
};

} // namespace

int main() {
  // Save: the default name, then an existing one.
  {
    Rig r;
    r.startGame();
    fe::openFilePrompt(r.ui, true, "/saves", {"a.eos", "b.eos"});
    r.frames(3);
    EOS_REQUIRE(r.gui.drawn("/saves") && r.gui.drawn("a.eos##file"));
    EOS_REQUIRE(r.gui.drawn("Save##filePrompt") && !r.gui.drawn("Overwrite##filePrompt"));
    r.key(ImGuiKey_Enter);
    EOS_REQUIRE(r.ui.filePrompt.chosen == "game.eos");
    r.ui.filePrompt.chosen.reset();
    EOS_REQUIRE(r.click("b.eos##file"));
    EOS_REQUIRE(r.ui.filePrompt.name == "b.eos" && !r.ui.filePrompt.chosen);
    EOS_REQUIRE(r.gui.drawn("Overwrite##filePrompt"));
    EOS_REQUIRE(r.click("Overwrite##filePrompt"));
    EOS_REQUIRE(r.ui.filePrompt.chosen == "b.eos");
  }

  // A name without its suffix is the same file, and Enter alone does not overwrite it.
  {
    Rig r;
    r.startGame();
    r.ui.filePrompt.name = "a";
    fe::openFilePrompt(r.ui, true, "/saves", {"a.eos"});
    r.frames(3);
    EOS_REQUIRE(r.gui.drawn("Overwrite##filePrompt"));
    r.key(ImGuiKey_Enter);
    EOS_REQUIRE(!r.ui.filePrompt.chosen && r.ui.modal == fe::Modal::FilePrompt);
    r.key(ImGuiKey_Escape);
    EOS_REQUIRE(r.ui.modal == fe::Modal::None && !r.ui.filePrompt.chosen);
  }

  // Cancel ends a pending Save and Quit.
  {
    Rig r;
    r.startGame();
    fe::beginSaveAndQuit(r.ui);
    fe::openFilePrompt(r.ui, true, "/saves", {});
    r.frames(3);
    EOS_REQUIRE(r.click("Cancel##filePrompt"));
    EOS_REQUIRE(r.ui.modal == fe::Modal::None && !r.ui.quitAfterSave && !r.ui.quit);
  }

  // Load, from the title screen: nothing to load without a name.
  {
    Rig r;
    fe::openFilePrompt(r.ui, false, "/saves", {"a.eos"});
    r.frames(3);
    EOS_REQUIRE(r.gui.drawn("Load##filePrompt"));
    r.key(ImGuiKey_Enter);
    EOS_REQUIRE(!r.ui.filePrompt.chosen);
    EOS_REQUIRE(r.click("a.eos##file") && r.click("Load##filePrompt"));
    EOS_REQUIRE(r.ui.filePrompt.chosen == "a.eos");
  }
  return 0;
}
