#pragma once

#include "Scene.hpp"

namespace eos::ports {

class Presenter {
 public:
  virtual ~Presenter() = default;
  virtual void present(const SceneCommand &command) = 0;
};

class RecordingPresenter final : public Presenter {
 public:
  void present(const SceneCommand &command) override {
    state_.apply(command);
    commands_.push_back(command);
  }

  [[nodiscard]] const SceneState &state() const noexcept { return state_; }
  [[nodiscard]] const std::vector<SceneCommand> &commands() const noexcept {
    return commands_;
  }

 private:
  SceneState state_;
  std::vector<SceneCommand> commands_;
};

}  // namespace eos::ports
