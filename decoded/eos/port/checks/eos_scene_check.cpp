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
#include "../ports/Scene.hpp"

extern "C" void init_emulated();
extern "C" void run_emulated(unsigned);
extern "C" const char *engine_save_state(std::uint8_t **, std::size_t *);
extern "C" const char *engine_load_state(const std::uint8_t *,
                                         std::size_t);

namespace {

using eos::ports::Scene;

struct SceneCase {
  const char *name;
  Scene scene;
  std::vector<eos::ports::Slot> slots;
  const char *confidence;
  const char *evidence;
};

void apply(eos::ports::SceneState &state, const SceneCase &test) {
  state.apply(eos::ports::ShowScene{test.scene, std::nullopt});
  state.apply(eos::ports::SetSlots{test.slots});
}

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

void checkSceneCases() {
  const std::array<SceneCase, 8> recordings{{
      {"eos", Scene::kPlayerTurn,
       {{7, 1, 4, Scene::kPlayerTurn}}, "observed",
       "screens.tsv: screen_3A recording eos"},
      {"eos_menu_0", Scene::kConstruction,
       {{7, 1, 4, Scene::kConstruction},
        {8, 1, 8, Scene::kConstruction}},
       "observed", "screens.tsv: screen_37 recording eos_menu_0"},
      {"eos_menu_1", Scene::kActivities,
       {{10, 2, 1, Scene::kActivities}},
       "observed", "screens.tsv: screen_50 recording eos_menu_1"},
      {"eos_menu_2", Scene::kConstruction,
       {{7, 1, 1, Scene::kConstruction},
        {8, 1, 9, Scene::kConstruction}},
       "observed", "screens.tsv: screen_35 recording eos_menu_2"},
      {"eos_menu_3", Scene::kActivities,
       {{8, 1, 3, Scene::kActivities}},
       "observed", "screens.tsv: activity scenes in eos_menu_3"},
      {"eos_menu_4", Scene::kResearch,
       {{10, 1, 2, Scene::kResearch}},
       "observed", "screens.tsv: screen_research recording eos_menu_4"},
      {"eos_menu_5", Scene::kBank,
       {{8, 1, 5, Scene::kBank}},
       "observed", "screens.tsv: screen_56 recording eos_menu_5"},
      {"eos_menu_6", Scene::kMissionChoice,
       {{7, 1, 7, Scene::kMissionChoice},
        {8, 1, 1, Scene::kMissionChoice}},
       "observed", "screens.tsv: screen_missions recording eos_menu_6"},
  }};

  const std::array<SceneCase, 12> routes{{
      {"t7-34", Scene::kLibrary,
       {{7, 1, 10, Scene::kLibrary}, {2, 1, 1, Scene::kLibrary}},
       "observed", "screens.tsv screen_34 path"},
      {"t7-36", Scene::kActivities,
       {{8, 1, 3, Scene::kActivities}, {9, 1, 1, Scene::kActivities}},
       "observed", "screens.tsv screen_36 path"},
      {"t7-38", Scene::kActivities,
       {{7, 1, 16, Scene::kActivities}, {8, 1, 3, Scene::kActivities}},
       "observed", "screens.tsv screen_38 path"},
      {"t7-49", Scene::kConstruction,
       {}, "inferred", "screens.tsv screen_49 forced route"},
      {"t7-61", Scene::kWhoWinning,
       {{7, 1, 1, Scene::kWhoWinning}},
       "observed", "screens.tsv screen_who_winning path"},
      {"t7-68", Scene::kActivities,
       {{7, 1, 8, Scene::kActivities}},
       "observed", "screens.tsv screen_68 path"},
      {"t7-70", Scene::kLibrary,
       {{10, 3, 1, Scene::kLibrary}},
       "observed", "screens.tsv screen_70 path"},
      {"t7-71", Scene::kLibrary,
       {{10, 3, 1, Scene::kLibrary}},
       "observed", "screens.tsv screen_71 path"},
      {"t7-72", Scene::kLibrary,
       {{10, 3, 1, Scene::kLibrary}},
       "observed", "screens.tsv screen_72 path"},
      {"t7-73", Scene::kLibrary,
       {{10, 3, 1, Scene::kLibrary}},
       "observed", "screens.tsv screen_73 path"},
      {"t7-76", Scene::kStationSummary,
       {{10, 1, 1, Scene::kStationSummary}},
       "observed", "screens.tsv screen_76 path"},
      {"t7-77", Scene::kModuleSummary,
       {{7, 1, 1, Scene::kModuleSummary}},
       "observed", "screens.tsv screen_77 path"},
  }};

  EOS_REQUIRE(recordings.size() == 8);
  EOS_REQUIRE(routes.size() == 12);
  for (const auto &test : recordings) {
    eos::ports::SceneState state;
    apply(state, test);
    EOS_REQUIRE(state.scene == test.scene);
    EOS_REQUIRE(state.slots.size() == test.slots.size());
    EOS_REQUIRE(test.confidence && test.evidence);
  }
  for (const auto &test : routes) {
    eos::ports::SceneState state;
    apply(state, test);
    EOS_REQUIRE(state.scene == test.scene);
    EOS_REQUIRE(state.slots.size() == test.slots.size());
    EOS_REQUIRE(test.confidence && test.evidence);
  }
}

void checkTimingParity() {
  eos::ports::ImmediateClock immediate;
  eos::ports::NormalClock normal;
  const auto show = eos::ports::ShowScene{Scene::kTitle, "EOS"};
  const auto slots =
      eos::ports::SetSlots{{{7, 1, 2, Scene::kMissionChoice}}};
  const auto select = eos::ports::Select{{7, 1}};

  eos::ports::SceneState first;
  first.apply(show);
  immediate.pause(std::chrono::milliseconds{50});
  first.apply(slots);
  immediate.pause(std::chrono::milliseconds{25});
  first.apply(select);

  eos::ports::SceneState second;
  second.apply(show);
  normal.pause(std::chrono::milliseconds{50});
  second.apply(slots);
  normal.pause(std::chrono::milliseconds{25});
  second.apply(select);

  EOS_REQUIRE(first.scene == second.scene);
  EOS_REQUIRE(first.slots.size() == second.slots.size());
  EOS_REQUIRE(first.selection && second.selection);
  EOS_REQUIRE(first.selection->slot == second.selection->slot);
  EOS_REQUIRE(first.selection->cell == second.selection->cell);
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

void checkInputParity() {
  eos::ports::SceneState keyboard;
  keyboard.apply(eos::ports::ShowScene{Scene::kTitle, std::nullopt});
  keyboard.apply(eos::ports::SetSlots{{{7, 1, 2, Scene::kMissionChoice}}});
  keyboard.apply(eos::ports::Select{{7, 1}});
  eos::ports::SceneState pointer = keyboard;
  pointer.apply(eos::ports::ClearSelection{});

  eos::ports::SelectionInput keyboardInput(keyboard);
  eos::ports::SelectionInput pointerInput(pointer);
  keyboardInput.input(
      eos::ports::KeyEvent{eos::ports::Key::kReturn, 0});
  pointerInput.input(eos::ports::PointerEvent{{7, 1}});
  EOS_REQUIRE(keyboard.selection && pointer.selection);
  EOS_REQUIRE(keyboard.selection->slot == pointer.selection->slot);
  EOS_REQUIRE(keyboard.selection->cell == pointer.selection->cell);
}

void checkAudioParity() {
  const std::array<eos::ports::SoundEvent, 2> events{{
      eos::ports::Tone{128, 1, 176},
      eos::ports::Tune{73, 76},
  }};
  eos::ports::RecordingAudio normal;
  eos::ports::NoAudio silent;
  for (const auto &event : events) {
    normal.play(event);
    silent.play(event);
  }
  EOS_REQUIRE(normal.events().size() == events.size());
  EOS_REQUIRE(std::get<eos::ports::Tone>(normal.events()[0]).count == 128);
  EOS_REQUIRE(std::get<eos::ports::Tune>(normal.events()[1]).voice1 == 73);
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
  checkSceneCases();
  checkTimingParity();
  checkIdleRun();
  checkInputParity();
  checkAudioParity();
  checkHostInputReplay();
  checkSaveLoadRestart();
  checkFileSaveVersion();
}
