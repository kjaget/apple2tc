#include "Headless.hpp"

#include "imgui.h"

namespace eos::imgui {

Headless::Headless(int width, int height) {
  ctx_ = ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.LogFilename = nullptr;
  io.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));
  io.DeltaTime = 1.0f / 60.0f;
  // No renderer backend: ImGuiBackendFlags_RendererHasTextures stays unset, so
  // ImGui builds the atlas itself (legacy path, imgui.h "backends without
  // texture support") and we read the pixels once to finish the build.
  unsigned char *pixels = nullptr;
  int w = 0;
  int h = 0;
  io.Fonts->GetTexDataAsRGBA32(&pixels, &w, &h);
  io.Fonts->SetTexID(static_cast<ImTextureID>(1));
  setRecorder(this);
}

Headless::~Headless() {
  setRecorder(nullptr);
  ImGui::DestroyContext(ctx_);
}

void Headless::frame(const std::function<void()> &body) {
  ImGui::SetCurrentContext(ctx_);
  setRecorder(this);
  current_.clear();
  if (clickStage_ == 2) {
    ImGui::GetIO().AddMouseButtonEvent(0, true);
  } else if (clickStage_ == 3) {
    ImGui::GetIO().AddMouseButtonEvent(0, false);
  }
  if (clickStage_ != 0) {
    clickStage_ = clickStage_ == 3 ? 0 : clickStage_ + 1;
  }
  ImGui::NewFrame();
  try {
    if (body) {
      body();
    }
  } catch (...) {
    ImGui::EndFrame();
    last_ = current_;
    throw;
  }
  ImGui::Render();
  last_ = current_;
  ++frames_;
}

bool Headless::click(const std::string &label) {
  auto it = last_.find(label);
  if (it == last_.end() || !it->second.clickable) {
    return false;
  }
  ImGuiIO &io = ImGui::GetIO();
  ImVec2 mid(
      (it->second.min.x + it->second.max.x) * 0.5f, (it->second.min.y + it->second.max.y) * 0.5f);
  io.AddMousePosEvent(mid.x, mid.y);
  clickStage_ = 1;
  return true;
}

bool Headless::drawn(const std::string &label) const {
  return last_.count(label) != 0;
}

bool Headless::rect(const std::string &label, ImVec2 &min, ImVec2 &max) const {
  const auto it = last_.find(label);
  if (it == last_.end())
    return false;
  min = it->second.min;
  max = it->second.max;
  return true;
}

void Headless::record(const std::string &label, ImVec2 min, ImVec2 max, bool clickable) {
  current_[label] = Item{min, max, clickable};
}

} // namespace eos::imgui
