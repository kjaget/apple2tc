// Checks the headless ImGui harness and widgets (P11 T1).
#include <stdexcept>

#include "../frontend/imgui/Headless.hpp"
#include "../frontend/imgui/Widgets.hpp"
#include "Require.hpp"

int main() {
  eos::imgui::Headless ui;
  bool pressedA = false;
  bool pressedB = false;
  auto body = [&] {
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::Begin("w");
    pressedA = eos::imgui::button("A");
    pressedB = eos::imgui::button("B");
    ImGui::End();
  };

  ui.frame(body);
  EOS_REQUIRE(ui.drawn("A"));
  EOS_REQUIRE(ui.drawn("B"));
  EOS_REQUIRE(!ui.drawn("C"));
  EOS_REQUIRE(!pressedA && !pressedB);

  EOS_REQUIRE(ui.click("B"));
  EOS_REQUIRE(!ui.click("C"));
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

  std::int64_t t = 0;
  EOS_REQUIRE(eos::frontend::parseMoney("12.3", t) && t == 123);
  EOS_REQUIRE(eos::frontend::formatMoney(123) == "12.3");
  EOS_REQUIRE(!eos::frontend::parseMoney("1.2.3", t));
  return 0;
}
