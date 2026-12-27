#include "Widgets.hpp"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <vector>

#include "imgui.h"
#include "imgui_internal.h"

namespace eos::imgui {

namespace {
Recorder *g_recorder = nullptr;

void recordField(const std::string &label) {
  record(label, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), true);
}
} // namespace

void assertFailed(const char *expr, const char *file, int line) {
  throw std::logic_error(
      std::string(file) + ":" + std::to_string(line) + ": ImGui assertion failed: " + expr);
}

void setRecorder(Recorder *recorder) {
  g_recorder = recorder;
}

bool recording() {
  return g_recorder != nullptr;
}

void record(const std::string &label, ImVec2 lo, ImVec2 hi, bool clickable) {
  if (g_recorder)
    g_recorder->record(label, lo, hi, clickable);
}

void moneyInput(const std::string &label, frontend::MoneyEntry &entry, float width) {
  char buf[32];
  std::snprintf(buf, sizeof buf, "%s", entry.text().c_str());
  ImGui::SetNextItemWidth(width);
  // While the field is active ImGui shows its own copy of the text, so what is typed stays
  // as typed ("12." is not reformatted) and the entry follows every edit.
  ImGui::InputText(
      ("##" + label).c_str(),
      buf,
      sizeof buf,
      ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_AutoSelectAll);
  recordField(label);
  // Esc ends the edit in this frame; ImGui's own revert is to the text at focus, so it is
  // overwritten. The key does nothing else: the pages ignore it while a field has the input.
  if (ImGui::IsItemDeactivated() && ImGui::IsKeyPressed(ImGuiKey_Escape, false))
    entry.restore();
  else if (entry.text() != buf)
    entry.type(buf);
  entry.setActive(ImGui::IsItemActive());
}

void markBadField(const std::string &label, ImVec2 at, float width) {
  const ImVec2 end(at.x + width, at.y + ImGui::GetFrameHeight());
  ImGui::GetWindowDrawList()->AddRect(at, end, IM_COL32(255, 90, 90, 255), 0.0f, 0, 2.0f);
  record(label + "##bad", at, end, false);
}

std::uint16_t parseSeed(const std::string &text) {
  std::uint32_t value = 0;
  for (const char c : text) {
    if (c < '0' || c > '9')
      break;
    value = std::min<std::uint32_t>(value * 10 + static_cast<std::uint32_t>(c - '0'), 0xFFFF);
  }
  return static_cast<std::uint16_t>(value);
}

namespace {

// Refuses every character but a digit, and rewrites a number above 65535.
int seedCallback(ImGuiInputTextCallbackData *data) {
  if (data->EventFlag == ImGuiInputTextFlags_CallbackCharFilter)
    return data->EventChar >= '0' && data->EventChar <= '9' ? 0 : 1;
  const std::string text(data->Buf, static_cast<std::size_t>(data->BufTextLen));
  const auto value = parseSeed(text);
  if (value == 0xFFFF && text != "65535") {
    data->DeleteChars(0, data->BufTextLen);
    data->InsertChars(0, "65535");
  }
  return 0;
}

int textCallback(ImGuiInputTextCallbackData *data) {
  const auto kind = *static_cast<const TextKind *>(data->UserData);
  ImWchar c = data->EventChar;
  if (c < ' ' || c > '~')
    return 1;
  if (kind == TextKind::kAddress || kind == TextKind::kKey)
    return c == ' ' ? 1 : 0;
  if (kind == TextKind::kCode) {
    if (c >= 'a' && c <= 'z')
      c = static_cast<ImWchar>(c - 'a' + 'A');
    data->EventChar = c;
    return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') ? 0 : 1;
  }
  return 0;
}

// A dot for each character of the field that was just drawn.
void keyDots(std::size_t count, ImU32 colour) {
  const ImVec2 lo = ImGui::GetItemRectMin(), hi = ImGui::GetItemRectMax();
  const float step = ImGui::CalcTextSize("*").x, pad = ImGui::GetStyle().FramePadding.x;
  const ImGuiInputTextState *state =
      ImGui::IsItemActive() ? ImGui::GetInputTextState(ImGui::GetItemID()) : nullptr;
  const float left = lo.x + pad - (state != nullptr ? state->Scroll.x : 0.0f);
  ImDrawList *draw = ImGui::GetWindowDrawList();
  draw->PushClipRect(lo, hi, true);
  for (std::size_t i = 0; i < count; ++i)
    draw->AddCircleFilled(
        ImVec2(left + (static_cast<float>(i) + 0.5f) * step, (lo.y + hi.y) * 0.5f),
        step * 0.34f,
        colour,
        12);
  draw->PopClipRect();
}

} // namespace

bool textField(
    const std::string &label,
    std::string &value,
    std::size_t max,
    TextKind kind,
    float width) {
  std::vector<char> buf(max + 1, 0);
  value.copy(buf.data(), max);
  ImGui::SetNextItemWidth(width);
  // A key: ImGui keeps it from being copied; its stars are not drawn, dots are, at their places.
  const bool secret = kind == TextKind::kKey;
  const ImU32 ink = ImGui::GetColorU32(ImGuiCol_Text);
  ImGuiInputTextFlags flags =
      ImGuiInputTextFlags_CallbackCharFilter | ImGuiInputTextFlags_AutoSelectAll;
  if (secret) {
    flags |= ImGuiInputTextFlags_Password;
    ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(0, 0, 0, 0));
  }
  const bool changed =
      ImGui::InputText(("##" + label).c_str(), buf.data(), buf.size(), flags, textCallback, &kind);
  if (secret) {
    ImGui::PopStyleColor();
    keyDots(std::strlen(buf.data()), ink);
  }
  recordField(label);
  if (changed)
    value = buf.data();
  return changed;
}

bool seedInput(const std::string &label, std::uint16_t &seed, float width) {
  char buf[12];
  std::snprintf(buf, sizeof buf, "%u", static_cast<unsigned>(seed));
  bool changed = false;
  ImGui::SetNextItemWidth(width);
  if (ImGui::InputText(
          ("##" + label).c_str(),
          buf,
          sizeof buf,
          ImGuiInputTextFlags_CallbackCharFilter | ImGuiInputTextFlags_CallbackEdit |
              ImGuiInputTextFlags_AutoSelectAll,
          seedCallback)) {
    const auto parsed = parseSeed(buf);
    changed = parsed != seed;
    seed = parsed;
  }
  recordField(label);
  return changed;
}

} // namespace eos::imgui
