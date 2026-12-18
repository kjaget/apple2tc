#include "A2HostInternal.hpp"

#include <algorithm>

namespace eos::a2 {

A2HostState &A2HostState::instance() {
  static A2HostState host;
  return host;
}

void A2HostState::reset() {
  (void)controller_.restart();
  commands_.clear();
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
}

void A2HostState::runEvents() {
  while (!commands_.empty()) {
    const auto command = commands_.front();
    commands_.pop_front();
    (void)controller_.process(command);
  }
}

void A2HostState::enqueue(const game::Command &command) {
  commands_.push_back(command);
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
