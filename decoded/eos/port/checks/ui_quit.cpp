// The quit confirmation: any exit request during a game opens ConfirmQuit; Cancel and Esc
// keep playing; Quit without saving quits; Save and Quit quits only after a saved file,
// and a cancelled or failed save dialog returns to the game. On the Title screen a quit
// request quits at once. The host's dialog is answered here by hand.
#include <variant>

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
  int saveRequests{0};

  void frame() {
    fe::Intents out;
    gui.frame([&] { fe::host::drawFrame(session.game(), ui, out); });
    if (out.list.empty())
      return;
    const auto outcomes = session.apply(out);
    for (const auto &intent : out.list)
      saveRequests += std::holds_alternative<fe::SaveRequested>(intent) ? 1 : 0;
    fe::afterOutcomes(ui, outcomes, session.game());
  }
  void frames(int n) {
    for (int i = 0; i < n; ++i)
      frame();
  }
  bool click(const std::string &label) {
    frame();
    if (!gui.click(label))
      return false;
    frames(4);
    return true;
  }
  void startGame() {
    fe::openNewGame(ui);
    ui.setup.seed = 0;
    frames(2);
    EOS_REQUIRE(click("Start"));
    EOS_REQUIRE(ui.screen == fe::Screen::Gameplay);
    EOS_REQUIRE(click("Begin"));
    EOS_REQUIRE(ui.modal == fe::Modal::News);
    EOS_REQUIRE(fe::closeTopModal(ui, session.game()));
    frames(2);
  }
  void openQuit() {
    fe::requestQuit(ui);
    EOS_REQUIRE(ui.modal == fe::Modal::ConfirmQuit);
    frames(2);
    EOS_REQUIRE(gui.drawn("Quit Earth Orbit Stations?"));
    EOS_REQUIRE(gui.drawn("Save and Quit"));
    EOS_REQUIRE(gui.drawn("Quit without saving"));
    EOS_REQUIRE(gui.drawn("Cancel"));
  }
};

} // namespace

int main() {
  // Title and setup screens: nothing to lose, so the request quits at once.
  {
    Rig r;
    r.frames(2);
    fe::requestQuit(r.ui);
    EOS_REQUIRE(r.ui.quit && r.ui.modal == fe::Modal::None);
  }

  // Cancel keeps playing, and so does Esc; an open modal (News) comes back.
  {
    Rig r;
    r.startGame();
    r.openQuit();
    EOS_REQUIRE(!r.ui.quit);
    EOS_REQUIRE(r.click("Cancel"));
    EOS_REQUIRE(r.ui.modal == fe::Modal::None && !r.ui.quit);
    r.ui.modal = fe::Modal::News;
    r.openQuit();
    EOS_REQUIRE(fe::closeTopModal(r.ui, r.session.game())); // what Esc does
    EOS_REQUIRE(r.ui.modal == fe::Modal::News && !r.ui.quit);
    r.ui.modal = fe::Modal::None;
    // A second request while the modal is open changes nothing.
    r.openQuit();
    fe::requestQuit(r.ui);
    EOS_REQUIRE(r.ui.modal == fe::Modal::ConfirmQuit && !r.ui.quit);
  }

  // Quit without saving.
  {
    Rig r;
    r.startGame();
    r.openQuit();
    EOS_REQUIRE(r.click("Quit without saving"));
    EOS_REQUIRE(r.ui.quit && r.saveRequests == 0);
  }

  // Save and Quit: the dialog is asked for; quits only once the save succeeded.
  {
    Rig r;
    r.startGame();
    r.openQuit();
    EOS_REQUIRE(r.click("Save and Quit"));
    EOS_REQUIRE(r.saveRequests == 1 && r.ui.quitAfterSave && !r.ui.quit);
    EOS_REQUIRE(r.ui.modal == fe::Modal::None);
    fe::saveDialogDone(r.ui, fe::SaveDialog::Saved);
    EOS_REQUIRE(r.ui.quit && !r.ui.quitAfterSave);
  }

  // Save and Quit, dialog cancelled: back in the game, and a later save does not quit.
  {
    Rig r;
    r.startGame();
    r.openQuit();
    EOS_REQUIRE(r.click("Save and Quit"));
    fe::saveDialogDone(r.ui, fe::SaveDialog::Cancelled);
    EOS_REQUIRE(!r.ui.quit && !r.ui.quitAfterSave && r.ui.modal == fe::Modal::None);
    fe::saveDialogDone(r.ui, fe::SaveDialog::Saved); // an ordinary Save Game
    EOS_REQUIRE(!r.ui.quit);
    r.frames(2);
  }

  // Save and Quit, write failed: back in the game.
  {
    Rig r;
    r.startGame();
    r.openQuit();
    EOS_REQUIRE(r.click("Save and Quit"));
    fe::saveDialogDone(r.ui, fe::SaveDialog::Failed);
    EOS_REQUIRE(!r.ui.quit && !r.ui.quitAfterSave);
    // A quit request while a Save and Quit dialog is open is ignored.
    r.openQuit();
    EOS_REQUIRE(r.click("Save and Quit"));
    fe::requestQuit(r.ui);
    EOS_REQUIRE(r.ui.modal == fe::Modal::None);
  }
  return 0;
}
