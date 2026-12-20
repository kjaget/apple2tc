#include "Session.hpp"

#include <type_traits>
#include <utility>
#include <variant>

namespace eos::app {
namespace {

// Sound parameters of the port's two cues. evidence: none. kb/notes/
// presentation.md section 4 describes the original sounds (op 06 `count d1
// d2` and the television-question tune at $46FE) but gives neither these
// values nor which screen plays which; they come from the first host
// implementation. See kb/notes/port-gaps.md, row "host sound parameters".
constexpr ports::Tone kOpeningSound{128, 1, 176};
constexpr ports::Tune kSelectionSound{73, 76};

constexpr const char *kOldGameRoute = "route-5B-7-1";
constexpr const char *kGameCommandRoute = "game-command";
constexpr const char *kSaveRoute = "save-game";
constexpr const char *kRestartRoute = "restart-game";

}  // namespace

Session::Session(HostPorts ports) : ports_(ports) {}

bool Session::savedBlob(state::Blob &blob) const {
  if (!ports_.storage.read(blob).ok) {
    return false;
  }
  game::Game probe;
  return static_cast<bool>(probe.restore(blob));
}

void Session::present() {
  ports_.presenter.present(application_.view());
}

void Session::reset() {
  controller_ = {};
  state::Blob blob;
  const bool hasSave = savedBlob(blob);
  application_.reset(hasSave);
  present();
}

void Session::tick(ports::ClockNow now) {
  handle(application_.tick(static_cast<ui::Clock>(now.count())));
}

void Session::input(const ports::InputEvent &event) {
  handle(application_.input(event));
}

void Session::handle(const std::vector<ui::UiCommand> &commands) {
  for (const auto &command : commands) {
    std::visit(
        [this](const auto &value) {
          using T = std::decay_t<decltype(value)>;
          if constexpr (std::is_same_v<T, ui::GameUiCommand>) {
            ports_.audio.play(kSelectionSound);
            if (const auto *title =
                    std::get_if<game::ChooseTitle>(&value.command);
                title && title->choice == game::TitleChoice::kOldGame) {
              if (!loadGame()) {
                application_.commandRejected(
                    ui::RejectionReason::kUnsupportedOldGame, kOldGameRoute);
              }
            } else if (!controller_.process(value.command)) {
              application_.commandRejected(ui::RejectionReason::kInvalidRoute,
                                           kGameCommandRoute);
            }
          } else {
            std::visit(
                [this](const auto &event) {
                  using E = std::decay_t<decltype(event)>;
                  if constexpr (std::is_same_v<E, ui::ScreenChanged>) {
                    if (event.screen == ui::ScreenId::kOpening) {
                      ports_.audio.play(kOpeningSound);
                    }
                  } else if constexpr (std::is_same_v<
                                           E, ui::SelectionChanged>) {
                    ports_.audio.play(kSelectionSound);
                  } else if constexpr (std::is_same_v<E, ui::SaveRequested>) {
                    if (!save()) {
                      application_.commandRejected(ui::RejectionReason::kInvalidRoute, kSaveRoute);
                    }
                  } else if constexpr (std::is_same_v<E, ui::RestartRequested>) {
                    if (!restart()) {
                      application_.commandRejected(
                          ui::RejectionReason::kInvalidRoute, kRestartRoute);
                    }
                  }
                },
                value);
          }
        },
        command);
  }
  if (!commands.empty()) {
    present();
  }
}

bool Session::save() {
  const auto saved = controller_.save();
  return static_cast<bool>(saved) && ports_.storage.write(saved.blob).ok;
}

bool Session::loadGame() {
  state::Blob blob;
  if (!savedBlob(blob)) {
    return false;
  }
  if (!controller_.load(blob)) {
    return false;
  }
  application_.syncFromGame();
  return true;
}

bool Session::load() {
  const bool loaded = loadGame();
  if (loaded) {
    present();
  }
  return loaded;
}

bool Session::restart() {
  if (!controller_.restart()) {
    return false;
  }
  application_.syncFromGame();
  present();
  return true;
}

state::SaveResult Session::checkpoint() const {
  return controller_.save();
}

state::LoadResult Session::restore(const state::Blob &blob) {
  const auto result = controller_.load(blob);
  if (result) {
    application_.syncFromGame();
    present();
  }
  return result;
}

}  // namespace eos::app
