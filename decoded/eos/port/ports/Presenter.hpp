#pragma once

#include <vector>

#include "View.hpp"

namespace eos::ports {

class Presenter {
 public:
  virtual ~Presenter() = default;
  virtual void present(const ScreenView &view) = 0;
};

class RecordingPresenter final : public Presenter {
 public:
  void present(const ScreenView &view) override { views_.push_back(view); }

  [[nodiscard]] const std::vector<ScreenView> &views() const noexcept {
    return views_;
  }

 private:
  std::vector<ScreenView> views_;
};

}  // namespace eos::ports
