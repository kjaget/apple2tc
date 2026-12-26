// What the player has chosen of how the game looks is kept in a file from one run to the next
// (frontend/host/Settings.cpp, no SDL). A file that is missing, damaged or of no use does no harm.
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

#include "../frontend/host/Settings.hpp"
#include "../frontend/skin/Skin.hpp"
#include "Require.hpp"

namespace {

namespace skin = eos::skin;
namespace fs = std::filesystem;
using eos::frontend::host::Settings;

const std::string kFirst =
    "look Mission Control\nview Open\ntext Normal\n"; // what a new player sees

std::string read(const fs::path &path) {
  std::ifstream file(path, std::ios::binary);
  return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

void write(const fs::path &path, const std::string &text) {
  std::ofstream(path, std::ios::binary) << text;
}

void forget() {
  skin::setLook(skin::Look::kMissionControl);
  skin::setView(skin::View::kOpen);
  skin::setLargeText(false);
}

bool chosen(skin::Look look, skin::View view, bool large) {
  return skin::chosenLook() == look && skin::view() == view && skin::largeChosen() == large;
}

// What is set after the file with this text was read.
bool gives(
    const fs::path &path,
    const std::string &text,
    skin::Look look,
    skin::View view,
    bool large) {
  forget();
  write(path, text);
  Settings settings(path.string());
  settings.keep(); // nothing was changed, so the file stays as it is
  return chosen(look, view, large) && read(path) == text;
}

} // namespace

int main() {
  const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
  const fs::path folder =
      fs::temp_directory_path() / ("eos-settings-check-" + std::to_string(stamp));
  EOS_REQUIRE(fs::create_directory(folder));
  const fs::path path = folder / "settings.cfg";
  constexpr auto kGrey = skin::Look::kFlightDeck, kBlue = skin::Look::kMissionControl;
  constexpr auto kOpen = skin::View::kOpen, kWhole = skin::View::kWhole;

  // No file yet: it is written at the first change, and only then.
  forget();
  {
    Settings settings(path.string());
    EOS_REQUIRE(chosen(kBlue, kOpen, false));
    settings.keep();
    EOS_REQUIRE(!fs::exists(path));
    skin::setLook(kGrey);
    settings.keep();
    EOS_REQUIRE(read(path) == "look Flight Deck\nview Open\ntext Normal\n");
    fs::remove(path); // it is written once for a change, not in every frame
    settings.keep();
    EOS_REQUIRE(!fs::exists(path));
    skin::setView(kWhole);
    skin::setLargeText(true);
    settings.keep();
    EOS_REQUIRE(read(path) == "look Flight Deck\nview Whole screen\ntext Large\n");
    // Nothing else stays in the folder.
    EOS_REQUIRE(std::distance(fs::directory_iterator(folder), fs::directory_iterator()) == 1);
  }
  // The next run has it again.
  forget();
  {
    Settings settings(path.string());
    EOS_REQUIRE(chosen(kGrey, kWhole, true));
    forget();
    settings.keep();
    EOS_REQUIRE(read(path) == kFirst);
  }

  // What cannot be read leaves things as they are, line by line.
  EOS_REQUIRE(gives(path, "", kBlue, kOpen, false));
  EOS_REQUIRE(
      gives(path, "look Flight Deck\r\nview Whole screen\r\ntext Large\r\n", kGrey, kWhole, true));
  EOS_REQUIRE(gives(path, "text Large", kBlue, kOpen, true));
  EOS_REQUIRE(gives(
      path, "look White\nview Open\n\n  \nlook\nsound off\ntext Large\n", kBlue, kOpen, true));
  EOS_REQUIRE(gives(path, std::string("\0\xff\xfe look Flight Deck\n", 21), kBlue, kOpen, false));
  EOS_REQUIRE(gives(path, std::string(100000, 'x') + "\nlook Flight Deck\n", kBlue, kOpen, false));

  // A place where nothing can be written, and none at all.
  forget();
  {
    Settings nowhere((folder / "missing" / "settings.cfg").string()), none("");
    skin::setLook(kGrey);
    nowhere.keep();
    none.keep();
    EOS_REQUIRE(!fs::exists(folder / "missing") && chosen(kGrey, kOpen, false));
  }
  fs::remove_all(folder);
  std::cout << "ui_settings passed\n";
  return 0;
}
