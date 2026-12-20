#include "A2HostInternal.hpp"

#include <apple2tc/a2host.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <type_traits>

namespace eos::a2 {
namespace {

std::filesystem::path defaultSaveDirectory() {
  if (const char *override = std::getenv("EOS_SAVE_DIR")) {
    return override;
  }
  if (const char *data = std::getenv("XDG_DATA_HOME")) {
    return std::filesystem::path(data) / "eos";
  }
  if (const char *home = std::getenv("HOME")) {
    return std::filesystem::path(home) / ".local" / "share" / "eos";
  }
  return std::filesystem::temp_directory_path() / "eos";
}

ports::SoundEvent openingSound() {
  return ports::Tone{128, 1, 176};
}

ports::SoundEvent selectionSound() {
  return ports::Tune{73, 76};
}

ports::Scene sceneFor(ui::ScreenId screen) {
  using ui::ScreenId;
  switch (screen) {
    case ScreenId::kBoot:
    case ScreenId::kOpening:
      return ports::Scene::kTitle;
    case ScreenId::kMissionChoice:
    case ScreenId::kMissionLoading:
      return ports::Scene::kMissionChoice;
    case ScreenId::kPlayerSetup:
    case ScreenId::kPlayerType:
      return ports::Scene::kPlayerTurn;
    case ScreenId::kSettlement:
    case ScreenId::kNews:
      return ports::Scene::kActivities;
    case ScreenId::kMissionEnd:
      return ports::Scene::kMissionEnd;
    case ScreenId::kDisplayMode:
    case ScreenId::kTitleMenu:
    case ScreenId::kPlayerTurn:
    case ScreenId::kBlocked:
      return ports::Scene::kPlayerTurn;
  }
  return ports::Scene::kTitle;
}

}  // namespace

A2HostState &A2HostState::instance() {
  static A2HostState host;
  return host;
}

void A2HostState::reset() {
  controller_ = {};
  if (!clock_) {
    clock_ = std::make_unique<ports::NormalClock>();
  }
  if (!audio_) {
    audio_ = makeApple2Audio();
  }
  if (!storage_) {
    storage_ =
        std::make_unique<ports::FileSaveStorage>(defaultSaveDirectory());
  }
  commands_.clear();
  ports::StateBlob blob;
  const bool hasSave = savedBlob(blob);
  application_.reset(hasSave);
  scene_ = {};
  std::fill(ram_.begin(), ram_.end(), std::uint8_t{});
  for (auto &page : text_) {
    std::fill(page.begin(), page.end(), kApple2TextSpace);
  }
  for (auto &page : hires_) {
    std::fill(page.begin(), page.end(), std::uint8_t{});
  }
  applySceneCommand(
      ports::ShowScene{ports::Scene::kTitle, "EARTH ORBIT STATIONS"});
  presentStartup(ui::ScreenId::kBoot);
}

void A2HostState::runEvents() {
  handleApplication(application_.tick(
      static_cast<ui::Clock>(clock_->now().count())));
  for (unsigned drained = 0; drained < 33; ++drained) {
    const auto key = io_inspect(0xc000);
    if ((key & 0x80u) == 0) {
      break;
    }
    io_poke(0xc010, 0);
    handleApplication(application_.input(originalApple2Key(key)));
  }

  while (!commands_.empty()) {
    const auto command = commands_.front();
    commands_.pop_front();
    (void)controller_.process(command);
  }
}

void A2HostState::handleApplication(
    const std::vector<ui::UiCommand> &commands) {
  for (const auto &command : commands) {
    std::visit(
        [this](const auto &value) {
          using T = std::decay_t<decltype(value)>;
          if constexpr (std::is_same_v<T, ui::GameUiCommand>) {
            audio_->play(selectionSound());
            if (std::holds_alternative<game::ChooseTitle>(value.command) &&
                std::get<game::ChooseTitle>(value.command).choice ==
                    game::TitleChoice::kOldGame) {
              (void)loadGame();
            } else {
              (void)controller_.process(value.command);
            }
          } else {
            std::visit(
                [this](const auto &event) {
                  using E = std::decay_t<decltype(event)>;
                  if constexpr (std::is_same_v<E, ui::ScreenChanged>) {
                    const auto view = application_.view();
                    applySceneCommand(ports::ShowScene{
                        sceneFor(view.screen), view.title});
                    presentStartup(view.screen);
                    if (event.screen == ui::ScreenId::kOpening) {
                      audio_->play(openingSound());
                    }
                  } else if constexpr (
                      std::is_same_v<E, ui::SelectionChanged>) {
                    audio_->play(selectionSound());
                  }
                },
                value);
          }
        },
        command);
  }
}

void A2HostState::enqueue(const game::Command &command) {
  commands_.push_back(command);
}

void A2HostState::input(const ports::InputEvent &event) {
  handleApplication(application_.input(event));
}

void A2HostState::setSaveStorage(
    std::unique_ptr<ports::SaveStorage> storage) {
  storage_ = std::move(storage);
}

void A2HostState::setClock(std::unique_ptr<ports::Clock> clock) {
  clock_ = std::move(clock);
}

void A2HostState::setAudio(std::unique_ptr<ports::Audio> audio) {
  audio_ = std::move(audio);
}

bool A2HostState::savedBlob(ports::StateBlob &blob) {
  if (!storage_) {
    return false;
  }
  if (!storage_->read(blob).ok) {
    return false;
  }
  game::Game probe;
  return static_cast<bool>(probe.restore(blob));
}

bool A2HostState::saveGame() {
  const auto saved = controller_.save();
  return static_cast<bool>(saved) && storage_->write(saved.blob).ok;
}

bool A2HostState::loadGame() {
  ports::StateBlob blob;
  if (!savedBlob(blob)) {
    return false;
  }
  if (!controller_.load(blob)) {
    return false;
  }
  application_.syncFromGame();
  applySceneCommand(ports::ShowScene{
      sceneFor(application_.screen()), application_.view().title});
  return true;
}

bool A2HostState::restartGame() {
  if (!controller_.restart()) {
    return false;
  }
  application_.syncFromGame();
  return true;
}

const std::uint8_t *A2HostState::textPage(std::size_t page) const {
  return text_.at(page & 1u).data();
}

const std::uint8_t *A2HostState::hiresPage(std::size_t page) const {
  return hires_.at(page & 1u).data();
}

std::uint8_t *A2HostState::mutableTextPage(std::size_t page) {
  return text_.at(page & 1u).data();
}

std::uint8_t *A2HostState::mutableHiresPage(std::size_t page) {
  return hires_.at(page & 1u).data();
}

void applySceneCommand(const ports::SceneCommand &command) {
  presentScene(command);
}

}  // namespace eos::a2
