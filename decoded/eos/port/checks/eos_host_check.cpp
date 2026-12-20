#include <array>
#include <algorithm>
#include "Require.hpp"
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <optional>
#include <memory>
#include <string>
#include <variant>
#include <vector>

#include <apple2tc/a2host_api.h>

#include "../a2/A2HostInternal.hpp"
#include "../ports/Audio.hpp"
#include "../ports/Clock.hpp"
#include "../ports/Input.hpp"
#include "../ports/Presenter.hpp"

extern "C" void init_emulated();
extern "C" void run_emulated(unsigned);
extern "C" const char *engine_save_state(std::uint8_t **, std::size_t *);
extern "C" const char *engine_load_state(const std::uint8_t *,
                                         std::size_t);

namespace {

std::string checkpoint(const eos::game::Game &game) {
  std::string value = std::to_string(static_cast<int>(game.phase()));
  value += ':' + std::to_string(game.mission());
  value += ':' + std::to_string(game.rngSeed());
  for (const auto &player : game.playerSetups()) {
    value += ':' + player.name;
    value += ':' + std::to_string(static_cast<int>(player.kind));
    value += ':' + std::to_string(static_cast<int>(player.color));
  }
  return value;
}

std::uint64_t pageHash(const std::uint8_t *bytes, std::size_t size) {
  std::uint64_t hash = UINT64_C(14695981039346656037);
  for (std::size_t i = 0; i < size; ++i) {
    hash = (hash ^ bytes[i]) * UINT64_C(1099511628211);
  }
  return hash;
}

void checkIdleRun() {
  init_emulated();
  auto &host = eos::a2::A2HostState::instance();
  auto clock = std::make_unique<eos::ports::ImmediateClock>();
  auto *time = clock.get();
  host.setClock(std::move(clock));
  host.setAudio(std::make_unique<eos::ports::NoAudio>());
  init_emulated();
  EOS_REQUIRE(host.presenter().lastView().screen == eos::ports::ScreenId::kBoot);
  EOS_REQUIRE(host.presenter().lastView().title == "EARTH ORBIT STATIONS");
  EOS_REQUIRE(a2_io_get_vidmode(a2host_io()) == A2_VIDMODE_HGR);
  EOS_REQUIRE(!a2_io_is_vidmode_mixed(a2host_io()));
  // Original a2run snapshots: EA splash at frame 225 and shuttle at frame 900.
  EOS_REQUIRE(pageHash(host.hiresPage(0), 0x2000) == UINT64_C(0x3b2d9358aa8fe0a3));
  auto rendered = std::make_unique<a2_screen>();
  apple2_render_hgr_screen_mode(host.hiresPage(0), host.textPage(0),
                                rendered.get(), 0, false, A2_HGR_COLOR);
  std::size_t blue = 0;
  std::size_t white = 0;
  for (std::size_t y = 0; y < A2_SCREEN_H; ++y) {
    for (std::size_t x = 0; x < A2_SCREEN_W; ++x) {
      const auto pixel = rendered->data[y * A2_SCREEN_W_POT + x];
      blue += pixel.r == 20 && pixel.g == 207 && pixel.b == 253;
      white += pixel.r == 255 && pixel.g == 255 && pixel.b == 255;
    }
  }
  EOS_REQUIRE(blue > 0 && white > 0);
  host.input(eos::a2::originalApple2Key('G'));
  EOS_REQUIRE(host.session().application().stage() == eos::ui::StartupStage::kBoot);
  const auto before = checkpoint(host.session().controller().game());
  run_emulated(17050);
  time->pause(std::chrono::milliseconds{2999});
  run_emulated(17050);
  EOS_REQUIRE(host.session().application().stage() == eos::ui::StartupStage::kBoot);
  EOS_REQUIRE(pageHash(host.hiresPage(0), 0x2000) == UINT64_C(0x3b2d9358aa8fe0a3));
  time->pause(std::chrono::milliseconds{1});
  run_emulated(17050);
  EOS_REQUIRE(host.session().application().stage() == eos::ui::StartupStage::kOpening);
  EOS_REQUIRE(a2_io_get_vidmode(a2host_io()) == A2_VIDMODE_HGR);
  EOS_REQUIRE(!a2_io_is_vidmode_mixed(a2host_io()));
  EOS_REQUIRE(pageHash(host.hiresPage(0), 0x2000) == UINT64_C(0x847c6931b14d2cb0));
  time->pause(std::chrono::milliseconds{15999});
  run_emulated(17050);
  EOS_REQUIRE(host.session().application().stage() == eos::ui::StartupStage::kOpening);
  time->pause(std::chrono::milliseconds{1});
  run_emulated(17050);
  EOS_REQUIRE(host.session().application().stage() == eos::ui::StartupStage::kDisplayMode);
  EOS_REQUIRE(a2_io_get_vidmode(a2host_io()) == A2_VIDMODE_TEXT);
  host.input(eos::a2::originalApple2Key('C'));
  EOS_REQUIRE(host.session().application().stage() == eos::ui::StartupStage::kTitleMenu);
  EOS_REQUIRE(checkpoint(host.session().controller().game()) == before);
}

std::uint64_t gameSummary(const eos::game::Game &game) {
  std::uint64_t hash = static_cast<std::uint64_t>(game.phase()) + 17;
  const auto saved = game.checkpoint();
  for (const auto byte : saved.blob) {
    hash = (hash * 1099511628211ull) ^ byte;
  }
  return hash;
}

std::pair<std::uint64_t, eos::ui::ScreenId> replayLaunch() {
  init_emulated();
  auto &host = eos::a2::A2HostState::instance();
  auto clock = std::make_unique<eos::ports::ImmediateClock>();
  auto *time = clock.get();
  host.setClock(std::move(clock));
  host.setAudio(std::make_unique<eos::ports::NoAudio>());
  host.setSaveStorage(std::make_unique<eos::ports::MemorySaveStorage>());
  init_emulated();
  run_emulated(0);
  time->pause(std::chrono::milliseconds{3000});
  run_emulated(0);
  host.input(eos::a2::originalApple2Key('G'));
  host.input(eos::a2::originalApple2Key('C'));
  EOS_REQUIRE(host.session().application().screen() == eos::ui::ScreenId::kTitleMenu);
  EOS_REQUIRE(host.session().application().view().selectableItems.size() == 1);
  return {gameSummary(host.session().controller().game()), host.session().application().screen()};
}

void checkHostInputReplay() {
  const auto first = replayLaunch();
  const auto second = replayLaunch();
  EOS_REQUIRE(first == second);
}

eos::game::NewGame playableRequest() {
  eos::game::NewGame request;
  request.mission = 0;
  request.rng_seed = 0x19827364u;
  request.players[0] = {"ONE", eos::game::PlayerKind::kHuman,
                        eos::game::PlayerColor::kAmber};
  request.players[1] = {"TWO", eos::game::PlayerKind::kHuman,
                        eos::game::PlayerColor::kGreen};
  request.players[2] = {"THREE", eos::game::PlayerKind::kHuman,
                        eos::game::PlayerColor::kViolet};
  request.players[3] = {"FOUR", eos::game::PlayerKind::kHuman,
                        eos::game::PlayerColor::kCyan};
  return request;
}

void checkSaveLoadRestart() {
  auto &host = eos::a2::A2HostState::instance();
  host.setSaveStorage(std::make_unique<eos::ports::MemorySaveStorage>());
  init_emulated();
  EOS_REQUIRE(host.session().mutableController().newGame(playableRequest()));
  host.session().mutableApplication().syncFromGame();
  EOS_REQUIRE(host.session().save());
  const auto expected = host.session().controller().save();
  EOS_REQUIRE(static_cast<bool>(expected));
  const auto expectedScreen = host.session().application().screen();

  EOS_REQUIRE(host.session().mutableController().process(eos::game::NextQuarter{}));
  EOS_REQUIRE(host.session().load());
  EOS_REQUIRE(host.session().controller().save().blob == expected.blob);
  EOS_REQUIRE(host.session().application().screen() == expectedScreen);

  EOS_REQUIRE(host.session().mutableController().process(eos::game::NextQuarter{}));
  EOS_REQUIRE(host.session().restart());
  EOS_REQUIRE(host.session().controller().save().blob == expected.blob);
  EOS_REQUIRE(host.session().application().screen() == expectedScreen);

  std::uint8_t *serialized = nullptr;
  std::size_t serializedLength = 0;
  EOS_REQUIRE(engine_save_state(&serialized, &serializedLength) == nullptr);
  EOS_REQUIRE(serialized && serializedLength);
  const auto before = host.session().controller().save().blob;
  EOS_REQUIRE(engine_load_state(serialized, 3) != nullptr);
  EOS_REQUIRE(host.session().controller().save().blob == before);
  auto clock = std::make_unique<eos::ports::ImmediateClock>();
  auto *time = clock.get();
  host.setClock(std::move(clock));
  init_emulated();
  run_emulated(0);
  time->pause(std::chrono::milliseconds{3000});
  run_emulated(0);
  host.input(eos::a2::originalApple2Key('G'));
  host.input(eos::a2::originalApple2Key('C'));
  EOS_REQUIRE(host.session().application().view().selectableItems.size() == 2);
  EOS_REQUIRE(host.session().load());
  EOS_REQUIRE(host.session().controller().save().blob == before);
  std::free(serialized);
}

void checkFileSaveVersion() {
  const auto directory =
      std::filesystem::temp_directory_path() / "eos-scene-slot-check";
  std::filesystem::remove_all(directory);
  eos::ports::FileSaveStorage storage(directory, 1);
  const eos::ports::StateBlob expected{1, 2, 3, 4};
  EOS_REQUIRE(storage.write(expected).ok);
  eos::ports::StateBlob actual;
  EOS_REQUIRE(storage.read(actual).ok && actual == expected);
  {
    std::fstream file(storage.path(),
                      std::ios::binary | std::ios::in | std::ios::out);
    file.seekp(4);
    const char incompatible = 2;
    file.write(&incompatible, 1);
  }
  EOS_REQUIRE(!storage.read(actual).ok);
  EOS_REQUIRE(actual == expected);
  std::filesystem::remove_all(directory);
}

}  // namespace

int main() {
  checkIdleRun();
  checkHostInputReplay();
  checkSaveLoadRestart();
  checkFileSaveVersion();
}
