#include "Widgets.hpp"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <stdexcept>

#include "imgui_internal.h"

namespace eos::imgui {

namespace {
Recorder *g_recorder = nullptr;

void recordLastItem(const std::string &label, bool clickable) {
  if (g_recorder) {
    g_recorder->record(label, ImGui::GetItemRectMin(), ImGui::GetItemRectMax(), clickable);
  }
}
} // namespace

void assertFailed(const char *expr, const char *file, int line) {
  throw std::logic_error(
      std::string(file) + ":" + std::to_string(line) + ": ImGui assertion failed: " + expr);
}

void setRecorder(Recorder *recorder) {
  g_recorder = recorder;
}

bool button(const std::string &label, bool enabled, float width) {
  if (!enabled) {
    ImGui::BeginDisabled();
  }
  bool pressed = ImGui::Button(label.c_str(), ImVec2(width, 0.0f));
  recordLastItem(label, enabled);
  if (!enabled) {
    ImGui::EndDisabled();
    return false;
  }
  return pressed;
}

bool selectable(const std::string &label, bool selected, ImVec2 size) {
  bool pressed = ImGui::Selectable(label.c_str(), selected, 0, size);
  recordLastItem(label, true);
  return pressed;
}

bool checkbox(const std::string &label, bool &value) {
  const bool changed = ImGui::Checkbox(label.c_str(), &value);
  recordLastItem(label, true);
  return changed;
}

bool radio(const std::string &label, bool active, bool enabled) {
  if (!enabled)
    ImGui::BeginDisabled();
  const bool pressed = ImGui::RadioButton(label.c_str(), active);
  recordLastItem(label, enabled);
  if (!enabled)
    ImGui::EndDisabled();
  return enabled && pressed;
}

bool swatch(const std::string &label, ImU32 colour, bool chosen) {
  const float side = ImGui::GetFrameHeight();
  const ImVec4 rgba = ImGui::ColorConvertU32ToFloat4(colour);
  const bool pressed = ImGui::ColorButton(
      label.c_str(), rgba, ImGuiColorEditFlags_NoAlpha | ImGuiColorEditFlags_NoTooltip |
                               ImGuiColorEditFlags_NoBorder,
      ImVec2(side, side));
  recordLastItem(label, true);
  const ImVec2 lo = ImGui::GetItemRectMin();
  const ImVec2 hi = ImGui::GetItemRectMax();
  ImDrawList *draw = ImGui::GetWindowDrawList();
  if (chosen) {
    draw->AddRect(lo, hi, IM_COL32(255, 255, 255, 255), 0.0f, 0, 3.0f);
    // A check mark so the choice does not rely on colour alone.
    const float u = side / 10.0f;
    const ImVec2 a(lo.x + 2.5f * u, lo.y + 5.5f * u);
    const ImVec2 b(lo.x + 4.5f * u, lo.y + 7.5f * u);
    const ImVec2 c(lo.x + 7.5f * u, lo.y + 2.5f * u);
    draw->AddPolyline(std::array<ImVec2, 3>{a, b, c}.data(), 3, IM_COL32(0, 0, 0, 255), 0, 2.0f);
  } else {
    draw->AddRect(lo, hi, IM_COL32(90, 90, 90, 255), 0.0f, 0, 1.0f);
  }
  if (ImGui::IsItemHovered()) {
    const auto hash = label.find("##");
    ImGui::SetTooltip("%s", label.substr(0, hash).c_str());
  }
  return pressed;
}

void text(const std::string &label) {
  ImGui::TextUnformatted(label.c_str());
  recordLastItem(label, false);
}

void heading(const std::string &label) {
  ImGui::PushStyleColor(ImGuiCol_Text, IM_COL32(140, 200, 255, 255));
  ImGui::TextUnformatted(label.c_str());
  ImGui::PopStyleColor();
  recordLastItem(label, false);
}

void wrappedText(const std::string &label) {
  ImGui::PushTextWrapPos(0.0f);
  ImGui::TextUnformatted(label.c_str());
  ImGui::PopTextWrapPos();
  recordLastItem(label, false);
}

void valueRow(const std::string &label, const std::string &value) {
  ImGui::TextUnformatted(label.c_str());
  recordLastItem(label, false);
  ImGui::SameLine(ImGui::GetContentRegionAvail().x * 0.5f);
  ImGui::TextUnformatted(value.c_str());
}

void notPorted(const std::string &label) {
  ImGui::TextUnformatted(label.c_str());
  recordLastItem(label, false);
  ImGui::SameLine(ImGui::GetContentRegionAvail().x * 0.5f);
  ImGui::TextUnformatted("--");
  if (ImGui::IsItemHovered()) {
    ImGui::SetTooltip("not ported");
  }
}

int matrix4x4(const std::array<MatrixCell, 16> &cells, int selected) {
  int clicked = -1;
  const ImVec2 size(110.0f, 46.0f);
  for (int i = 0; i < 16; ++i) {
    const MatrixCell &c = cells[i];
    if (i % 4 != 0) {
      ImGui::SameLine();
    }
    ImGui::PushID(i);
    ImGui::PushStyleColor(ImGuiCol_Button, c.colour);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, c.colour);
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, c.colour);
    if (i == selected) {
      ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 2.0f);
    }
    if (ImGui::Button("###cell", size)) {
      clicked = i;
    }
    recordLastItem(c.name, true);
    {
      // Two lines, each centred on its own in the tile (a multi-line button label would
      // line the shorter line up with the longer one).
      const ImVec2 lo = ImGui::GetItemRectMin();
      const ImVec2 hi = ImGui::GetItemRectMax();
      const float lineHeight = ImGui::GetTextLineHeight();
      const float top = lo.y + ((hi.y - lo.y) - 2.0f * lineHeight) * 0.5f;
      const ImU32 ink = ImGui::GetColorU32(ImGuiCol_Text);
      ImDrawList *draw = ImGui::GetWindowDrawList();
      const ImVec2 nameSize = ImGui::CalcTextSize(c.name.c_str());
      const ImVec2 valueSize = ImGui::CalcTextSize(c.value.c_str());
      const ImVec2 namePos(lo.x + ((hi.x - lo.x) - nameSize.x) * 0.5f, top);
      const ImVec2 valuePos(lo.x + ((hi.x - lo.x) - valueSize.x) * 0.5f, top + lineHeight);
      draw->AddText(namePos, ink, c.name.c_str());
      draw->AddText(valuePos, ink, c.value.c_str());
      if (g_recorder) {
        g_recorder->record(
            c.value + "##value" + std::to_string(i),
            valuePos,
            ImVec2(valuePos.x + valueSize.x, valuePos.y + lineHeight),
            false);
      }
    }
    if (c.highlight) {
      ImGui::GetWindowDrawList()->AddRect(
          ImGui::GetItemRectMin(),
          ImGui::GetItemRectMax(),
          IM_COL32(255, 230, 0, 255),
          0.0f,
          0,
          4.0f);
    }
    if (i == selected) {
      ImGui::PopStyleVar();
    }
    ImGui::PopStyleColor(3);
    ImGui::PopID();
  }
  return clicked;
}

void markTableRow(const std::string &label, bool marked) {
  if (!marked)
    return;
  ImGui::TableSetBgColor(ImGuiTableBgTarget_RowBg1, IM_COL32(255, 230, 0, 80));
  const ImGuiTable *table = ImGui::GetCurrentTable();
  if (g_recorder && table) {
    g_recorder->record(
        label + "##markedRow",
        ImVec2(table->WorkRect.Min.x, table->RowPosY1),
        ImVec2(table->WorkRect.Max.x, table->RowPosY2),
        false);
  }
}

std::string formatMoney(std::int64_t ticks) {
  const bool neg = ticks < 0;
  const std::uint64_t m =
      neg ? static_cast<std::uint64_t>(-(ticks + 1)) + 1U : static_cast<std::uint64_t>(ticks);
  char buf[32];
  std::snprintf(
      buf,
      sizeof buf,
      "%s%llu.%llu",
      neg ? "-" : "",
      static_cast<unsigned long long>(m / 10),
      static_cast<unsigned long long>(m % 10));
  return buf;
}

bool parseMoney(const std::string &s, std::int64_t &ticks) {
  if (s.empty()) {
    return false;
  }
  std::size_t i = 0;
  bool neg = false;
  if (s[0] == '-') {
    neg = true;
    i = 1;
  }
  std::int64_t whole = 0;
  std::size_t digits = 0;
  for (; i < s.size() && s[i] >= '0' && s[i] <= '9'; ++i, ++digits) {
    if (whole > 100000000000LL) {
      return false;
    }
    whole = whole * 10 + (s[i] - '0');
  }
  std::int64_t frac = 0;
  if (i < s.size() && s[i] == '.') {
    ++i;
    if (i < s.size() && s[i] >= '0' && s[i] <= '9') {
      frac = s[i] - '0';
      ++i;
      ++digits;
    }
  }
  if (digits == 0 || i != s.size()) {
    return false;
  }
  ticks = (whole * 10 + frac) * (neg ? -1 : 1);
  return true;
}

bool moneyInput(const std::string &label, std::int64_t &ticks) {
  char buf[32];
  std::snprintf(buf, sizeof buf, "%s", formatMoney(ticks).c_str());
  bool changed = false;
  // While the field is active ImGui shows its own copy of the text, so what is typed stays
  // as typed ("12." is not reformatted) and the value follows every edit.
  if (ImGui::InputText(
          label.c_str(),
          buf,
          sizeof buf,
          ImGuiInputTextFlags_CharsDecimal | ImGuiInputTextFlags_AutoSelectAll)) {
    std::int64_t parsed = 0;
    if (parseMoney(buf, parsed) && parsed != ticks) {
      ticks = parsed;
      changed = true;
    }
  }
  recordLastItem(label, true);
  return changed;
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

} // namespace

bool seedInput(const std::string &label, std::uint16_t &seed) {
  char buf[12];
  std::snprintf(buf, sizeof buf, "%u", static_cast<unsigned>(seed));
  bool changed = false;
  ImGui::SetNextItemWidth(ImGui::CalcTextSize("000000000").x);
  if (ImGui::InputText(
          label.c_str(),
          buf,
          sizeof buf,
          ImGuiInputTextFlags_CallbackCharFilter | ImGuiInputTextFlags_CallbackEdit |
              ImGuiInputTextFlags_AutoSelectAll,
          seedCallback)) {
    const auto parsed = parseSeed(buf);
    changed = parsed != seed;
    seed = parsed;
  }
  recordLastItem(label, true);
  return changed;
}

} // namespace eos::imgui
