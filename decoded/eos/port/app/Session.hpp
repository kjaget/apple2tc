#pragma once

#include "../game/Controller.hpp"
#include "../ports/Audio.hpp"
#include "../ports/Clock.hpp"
#include "../ports/Input.hpp"
#include "../ports/Presenter.hpp"
#include "../ports/SaveStorage.hpp"
#include "../state/State.hpp"
#include "../ui/Application.hpp"

namespace eos::app {

// The ports a host supplies besides its clock and key source. The references
// must outlive the Session.
struct HostPorts {
  ports::Presenter &presenter;
  ports::Audio &audio;
  ports::SaveStorage &storage;
};

// Owns the game controller and the application (navigation) and connects
// them to the host ports. It knows no host: time arrives through tick() and
// keys through input().
class Session {
 public:
  explicit Session(HostPorts ports);
  Session(const Session &) = delete;
  Session &operator=(const Session &) = delete;

  void reset();  // cold start; presents boot
  void tick(ports::ClockNow now);  // UI time only
  void input(const ports::InputEvent &event);
  [[nodiscard]] bool save();
  [[nodiscard]] bool load();  // Old Game
  [[nodiscard]] bool restart();
  [[nodiscard]] state::SaveResult checkpoint() const;
  [[nodiscard]] state::LoadResult restore(const state::Blob &blob);
  [[nodiscard]] const game::Controller &controller() const noexcept {
    return controller_;
  }
  [[nodiscard]] const ui::Application &application() const noexcept {
    return application_;
  }
  // Direct access for host checks and for a game-state change made outside
  // the UI path; call syncFromGame() on the application after changing it.
  [[nodiscard]] game::Controller &mutableController() noexcept {
    return controller_;
  }
  [[nodiscard]] ui::Application &mutableApplication() noexcept {
    return application_;
  }

 private:
  void handle(const std::vector<ui::UiCommand> &commands);
  void present();
  [[nodiscard]] bool savedBlob(state::Blob &blob) const;
  [[nodiscard]] bool loadGame();

  HostPorts ports_;
  game::Controller controller_;
  ui::Application application_{controller_.game()};
};

}  // namespace eos::app
