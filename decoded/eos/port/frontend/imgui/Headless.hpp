#pragma once

#include <functional>
#include <map>
#include <set>
#include <string>

#include "Widgets.hpp"

struct ImGuiContext;

namespace eos::imgui {

// A Dear ImGui context with no platform or renderer backend, for checks.
class Headless : public Recorder {
public:
  explicit Headless(int width = 1280, int height = 720);
  ~Headless() override;
  Headless(const Headless &) = delete;
  Headless &operator=(const Headless &) = delete;

  // NewFrame, body, Render. No GPU.
  void frame(const std::function<void()> &body);

  // Queues a left click on the widget with this label drawn in the last frame:
  // the pointer moves in the next frame, the button goes down in the frame
  // after and is released in the third, where a button reports pressed. Returns false
  // (and queues nothing) when no clickable widget has that label.
  bool click(const std::string &label);

  // True when a labelled widget or text line was submitted in the last frame.
  bool drawn(const std::string &label) const;

  // The screen rectangle of a labelled item drawn in the last frame. False when absent.
  bool bounds(const std::string &label, ImVec2 &min, ImVec2 &max) const;

  int frameCount() const {
    return frames_;
  }

  void record(const std::string &label, ImVec2 min, ImVec2 max, bool clickable) override;

private:
  struct Item {
    ImVec2 min, max;
    bool clickable;
  };
  ImGuiContext *ctx_ = nullptr;
  std::map<std::string, Item> last_;
  std::map<std::string, Item> current_;
  int frames_ = 0;
  // 0 idle. A click sets 1; the frame that sees 1 only moves on, the frame that sees 2 presses
  // the button and the frame that sees 3 releases it (Headless::frame).
  int clickStage_ = 0;
};

} // namespace eos::imgui
