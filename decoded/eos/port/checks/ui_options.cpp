// How the game looks: the look, the view and the size of the text, in the options and by the keys
// F8, F10 and F11, on every screen.
#include <iostream>
#include <string>

#include "UiFixture.hpp"

namespace {

using namespace eos::checks;
namespace skin = eos::skin;

void checkDialog(const Setting &setting) {
  UiFixture f(setting);
  const skin::Look first = skin::look();
  const bool small = skin::smallWindow();
  EOS_REQUIRE(small == (setting.width < 1536));
  for (const bool playing : {false, true}) {
    if (playing)
      f.start();
    EOS_REQUIRE(f.click("Options") && f.ui.modal == fe::Modal::Options);
    EOS_REQUIRE(
        f.click("Flight Deck##look") && skin::look() == skin::Look::kFlightDeck &&
        skin::chosenLook() == skin::look());
    EOS_REQUIRE(
        f.click("Mission Control##look") && skin::look() == skin::Look::kMissionControl &&
        skin::chosenLook() == skin::look());
    EOS_REQUIRE(f.click("Whole screen##view") && skin::view() == skin::View::kWhole);
    EOS_REQUIRE(f.click("Open##view") && skin::view() == skin::View::kOpen);
    // In a small window the text is always large, and there is nothing to choose.
    EOS_REQUIRE(
        f.enabled("Large##text") == !small &&
        f.drawn("In a small window the text is always large.") == small);
    if (small) {
      EOS_REQUIRE(
          !f.enabled("Normal##text") && f.drawn("Large##text##on") && skin::largeText() &&
          !skin::largeChosen());
    } else {
      const float normal = skin::scale();
      EOS_REQUIRE(
          f.drawn("Normal##text##on") && f.click("Large##text") && f.drawn("Large##text##on") &&
          skin::largeChosen());
      EOS_REQUIRE(
          skin::scale() > normal * 1.15f && f.click("Normal##text") && !skin::largeText() &&
          skin::scale() == normal);
    }
    EOS_REQUIRE(f.click("Close") && f.ui.modal == fe::Modal::None && f.click("Options"));
    f.key(ImGuiKey_Escape);
    EOS_REQUIRE(f.ui.modal == fe::Modal::None && f.sent.empty());
  }
  skin::setLook(first);
}

void checkKeys(const Setting &setting) {
  UiFixture f(setting);
  const skin::Look first = skin::look(),
                   other = first == skin::Look::kFlightDeck ? skin::Look::kMissionControl
                                                            : skin::Look::kFlightDeck;
  const bool small = skin::smallWindow();
  const auto check = [&] {
    // Twice each, so that all is as before.
    for (const auto view :
         {setting.view == skin::View::kOpen ? skin::View::kWhole : skin::View::kOpen,
          setting.view}) {
      f.key(ImGuiKey_F8);
      EOS_REQUIRE(skin::view() == view);
    }
    for (const auto look : {other, first}) {
      f.key(ImGuiKey_F10);
      EOS_REQUIRE(skin::look() == look && skin::chosenLook() == look);
    }
    for (const bool large : {true, false}) {
      f.key(ImGuiKey_F11);
      EOS_REQUIRE(
          skin::largeChosen() == (large && !small) && skin::largeText() == (large || small));
    }
  };
  EOS_REQUIRE(f.ui.screen == fe::Screen::Title);
  check();
  f.ui.screen = fe::Screen::NewGameSetup;
  f.frames(2);
  check();
  f.ui.screen = fe::Screen::Network;
  f.frames(2);
  check();
  f.ui.screen = fe::Screen::Lobby;
  f.frames(2);
  check();
  f.ui.screen = fe::Screen::Title;
  f.start();
  // The foot of the game tells of the keys.
  const std::string text = small ? "" : "     F11 Text: Normal";
  const auto keys = [&](skin::View view, skin::Look look) {
    return std::string("F8 View: ") + skin::viewName(view) +
        "     F10 Look: " + skin::lookName(look) + text;
  };
  EOS_REQUIRE(f.drawn(keys(setting.view, first)));
  f.key(ImGuiKey_F10);
  EOS_REQUIRE(f.drawn(keys(setting.view, other)));
  f.key(ImGuiKey_F10);
  for (const char *page : {"Stations", "Balance", "Commerce", "Research", "Probes", "Standings"}) {
    EOS_REQUIRE(f.click(page));
    check();
  }
  EOS_REQUIRE(f.click("News") && f.ui.modal == fe::Modal::News);
  check();
  EOS_REQUIRE(f.ui.modal == fe::Modal::News && f.newsShown(0) && f.sent.empty());
}

} // namespace

int main() {
  inEverySetting([](const Setting &setting) {
    checkDialog(setting);
    checkKeys(setting);
  });
  std::cout << "ui_options passed\n";
  return 0;
}
