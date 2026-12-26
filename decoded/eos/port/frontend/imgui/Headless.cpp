#include "Headless.hpp"

#include <cstdlib>
#include <string>

#include "../skin/Skin.hpp"
#include "imgui.h"
#include "imgui_internal.h"

namespace eos::imgui {

namespace {

// What a renderer does with the textures of a frame, without one.
void takeTextures() {
  for (ImTextureData *texture : ImGui::GetPlatformIO().Textures) {
    if (texture->Status == ImTextureStatus_WantCreate ||
        texture->Status == ImTextureStatus_WantUpdates) {
      texture->SetTexID(static_cast<ImTextureID>(1));
      texture->SetStatus(ImTextureStatus_OK);
    } else if (texture->Status == ImTextureStatus_WantDestroy) {
      texture->SetTexID(ImTextureID_Invalid);
      texture->SetStatus(ImTextureStatus_Destroyed);
    }
  }
}

// ImGui's own clipboard functions are those of Windows there: a check would overwrite what the
// user has copied, and two checks at the same time would get in each other's way.
std::string &clipboard(ImGuiContext *ctx) {
  return *static_cast<std::string *>(ImGui::GetPlatformIO(ctx).Platform_ClipboardUserData);
}
const char *clipboardText(ImGuiContext *ctx) {
  return clipboard(ctx).c_str();
}
void setClipboardText(ImGuiContext *ctx, const char *text) {
  clipboard(ctx) = text;
}

} // namespace

Headless::Headless(int width, int height) {
  ctx_ = ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.LogFilename = nullptr;
  ImGuiPlatformIO &platform = ImGui::GetPlatformIO();
  platform.Platform_GetClipboardTextFn = clipboardText;
  platform.Platform_SetClipboardTextFn = setClipboardText;
  platform.Platform_ClipboardUserData = &clipboard_;
  io.DisplaySize = ImVec2(static_cast<float>(width), static_cast<float>(height));
  io.DeltaTime = 1.0f / 60.0f;
  io.BackendFlags |= ImGuiBackendFlags_RendererHasTextures; // takeTextures() stands for it
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // as the program has it (host/Main.cpp)
  // EOS_CHECK_LOOK names the look a check runs in, "Flight Deck" or "Mission Control".
  const char *wanted = std::getenv("EOS_CHECK_LOOK");
  skin::setLook(skin::lookNamed(wanted != nullptr ? wanted : "", skin::Look::kMissionControl));
  skin::loadFonts();
  skin::applyStyle();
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
  skin::loadFonts(); // another context may have set its own
  skin::beginFrame();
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
  takeTextures();
  last_ = current_;
  ++frames_;
}

bool Headless::click(const std::string &label) {
  if (!enabled(label))
    return false;
  const auto it = last_.find(label);
  ImGuiIO &io = ImGui::GetIO();
  ImVec2 mid(
      (it->second.min.x + it->second.max.x) * 0.5f, (it->second.min.y + it->second.max.y) * 0.5f);
  io.AddMousePosEvent(mid.x, mid.y);
  clickStage_ = 1;
  return true;
}

bool Headless::enabled(const std::string &label) const {
  const auto it = last_.find(label);
  return it != last_.end() && it->second.clickable;
}

bool Headless::drawn(const std::string &label) const {
  return last_.count(label) != 0;
}

bool Headless::bounds(const std::string &label, ImVec2 &min, ImVec2 &max) const {
  auto it = last_.find(label);
  if (it == last_.end())
    return false;
  min = it->second.min;
  max = it->second.max;
  return true;
}

void Headless::record(const std::string &label, ImVec2 min, ImVec2 max, bool clickable) {
  // What has scrolled out of view cannot be pressed.
  const ImGuiWindow *window = ImGui::GetCurrentWindowRead();
  if (window != nullptr &&
      !window->ClipRect.Contains(ImVec2((min.x + max.x) * 0.5f, (min.y + max.y) * 0.5f)))
    clickable = false;
  Item &item = current_[label];
  if (clickable || !item.clickable) // a text on a key can have the words of its label
    item = Item{min, max, clickable};
}

} // namespace eos::imgui
