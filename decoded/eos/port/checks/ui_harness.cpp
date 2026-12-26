// Checks the headless ImGui harness and widgets (P11 T1), and what the drawing calls tell it: the
// other ui_ checks find keys and texts by that.
#include <cstdint>
#include <stdexcept>
#include <string>

#include "../frontend/MoneyEntry.hpp"
#include "../frontend/imgui/Headless.hpp"
#include "../frontend/skin/Skin.hpp"
#include "Require.hpp"

namespace {

namespace skin = eos::skin;

// A key that is off is drawn and cannot be pressed. A text is known by its words; one that is cut
// is known as cut, and a figure is never cut.
void checkRecords(eos::imgui::Headless &ui) {
  bool pressed = false, whole = false, cut = true, figure = false;
  const std::string words = "Prefabricated colony structures", number = "201,733.4";
  const auto body = [&] {
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::Begin("w");
    ImDrawList *draw = ImGui::GetWindowDrawList();
    pressed = skin::button("Off", ImVec2(10, 30), ImVec2(90, 60), false) || pressed;
    skin::text(draw, skin::Face::kBody, 20, ImVec2(10, 80), IM_COL32_WHITE, "Lunar ore");
    whole =
        skin::fitText(draw, skin::Face::kBody, 20, ImVec2(10, 100), IM_COL32_WHITE, words, 1000);
    cut = skin::fitText(
        draw, skin::Face::kBody, 20, ImVec2(10, 120), IM_COL32_WHITE, words + "!", 60);
    figure =
        skin::fitText(draw, skin::Face::kFigures, 20, ImVec2(10, 140), IM_COL32_WHITE, number, 20);
    ImGui::End();
  };
  ui.frame(body);
  EOS_REQUIRE(ui.drawn("Off") && !ui.enabled("Off") && !ui.click("Off"));
  for (int i = 0; i < 3; ++i)
    ui.frame(body);
  EOS_REQUIRE(!pressed);
  EOS_REQUIRE(ui.drawn("Lunar ore") && !ui.enabled("Lunar ore"));
  EOS_REQUIRE(whole && ui.drawn(words) && !ui.drawn(words + "##cut"));
  EOS_REQUIRE(!cut && !ui.drawn(words + "!") && ui.drawn(words + "!##cut"));
  EOS_REQUIRE(figure && ui.drawn(number) && !ui.drawn(number + "##cut"));
}

// What has scrolled out of view cannot be pressed, though the page draws it.
void checkScrolled(eos::imgui::Headless &ui) {
  float scroll = 0.0f;
  const auto body = [&] {
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(300, 160));
    ImGui::Begin("list");
    ImGui::SetScrollY(scroll);
    const ImVec2 at = ImGui::GetCursorScreenPos();
    for (int i = 0; i < 10; ++i) {
      const float top = at.y + 40.0f * static_cast<float>(i);
      skin::hit("Row " + std::to_string(i), ImVec2(at.x, top), ImVec2(at.x + 100, top + 36));
    }
    ImGui::End();
  };
  for (int i = 0; i < 3; ++i)
    ui.frame(body);
  EOS_REQUIRE(
      ui.enabled("Row 1") && ui.drawn("Row 8") && !ui.enabled("Row 8") && !ui.click("Row 8"));
  scroll = 280.0f;
  for (int i = 0; i < 3; ++i)
    ui.frame(body);
  EOS_REQUIRE(ui.enabled("Row 8") && !ui.enabled("Row 1"));
}

} // namespace

int main() {
  eos::imgui::Headless ui;
  bool pressedA = false;
  bool pressedB = false;
  auto body = [&] {
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(300, 200));
    ImGui::Begin("w");
    pressedA = skin::button("A", ImVec2(10, 30), ImVec2(90, 60));
    pressedB = skin::button("B", ImVec2(10, 70), ImVec2(90, 100));
    ImGui::End();
  };

  ui.frame(body);
  EOS_REQUIRE(ui.drawn("A"));
  EOS_REQUIRE(ui.drawn("B"));
  EOS_REQUIRE(!ui.drawn("C"));
  EOS_REQUIRE(!pressedA && !pressedB);

  EOS_REQUIRE(ui.enabled("B") && ui.click("B"));
  EOS_REQUIRE(!ui.enabled("C") && !ui.click("C"));
  bool bSeen = false;
  bool aSeen = false;
  for (int i = 0; i < 3; ++i) {
    ui.frame(body);
    bSeen = bSeen || pressedB;
    aSeen = aSeen || pressedA;
  }
  EOS_REQUIRE(bSeen);
  EOS_REQUIRE(!aSeen);
  ui.frame(body);
  EOS_REQUIRE(!pressedA && !pressedB);

  // A forced IM_ASSERT failure is caught as std::logic_error.
  bool caught = false;
  try {
    ui.frame([] { IM_ASSERT(false); });
  } catch (const std::logic_error &) {
    caught = true;
  }
  EOS_REQUIRE(caught);

  // The context survives; 100 frames run.
  const int before = ui.frameCount();
  for (int i = 0; i < 100; ++i) {
    ui.frame(body);
  }
  EOS_REQUIRE(ui.frameCount() == before + 100);

  checkRecords(ui);
  checkScrolled(ui);

  std::int64_t t = 0;
  EOS_REQUIRE(eos::frontend::parseMoney("12.3", t) && t == 123);
  EOS_REQUIRE(eos::frontend::formatMoney(123) == "12.3");
  EOS_REQUIRE(!eos::frontend::parseMoney("1.2.3", t));
  return 0;
}
