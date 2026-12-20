#include "A2HostInternal.hpp"

#include <apple2tc/a2host.h>

#include <algorithm>

#include "A2FrameClock.hpp"

namespace eos::a2 {

A2HostState &A2HostState::instance() {
  static A2HostState host;
  return host;
}

A2HostState::A2HostState()
    : clock_(std::make_unique<A2FrameClock>()),
      audio_(makeApple2Audio()),
      storage_(std::make_unique<ports::FileSaveStorage>(
          ports::defaultSaveDirectory())) {
  makeSession();
}

void A2HostState::makeSession() {
  session_ = std::make_unique<app::Session>(
      app::HostPorts{presenter_, *audio_, *storage_});
}

void A2HostState::reset() {
  std::fill(ram_.begin(), ram_.end(), std::uint8_t{});
  for (auto &page : pages_.text) {
    std::fill(page.begin(), page.end(), kApple2TextSpace);
  }
  for (auto &page : pages_.hires) {
    std::fill(page.begin(), page.end(), std::uint8_t{});
  }
  session_->reset();
}

void A2HostState::runEvents() {
  session_->tick(clock_->now());
  for (unsigned drained = 0; drained < 33; ++drained) {
    const auto key = io_inspect(0xc000);
    if ((key & 0x80u) == 0) {
      break;
    }
    io_poke(0xc010, 0);
    session_->input(originalApple2Key(key));
  }
}

void A2HostState::setSaveStorage(std::unique_ptr<ports::SaveStorage> storage) {
  session_.reset();
  storage_ = std::move(storage);
  makeSession();
}

void A2HostState::setClock(std::unique_ptr<ports::Clock> clock) {
  clock_ = std::move(clock);
}

void A2HostState::setAudio(std::unique_ptr<ports::Audio> audio) {
  session_.reset();
  audio_ = std::move(audio);
  makeSession();
}

const std::uint8_t *A2HostState::textPage(std::size_t page) const {
  return pages_.text.at(page & 1u).data();
}

const std::uint8_t *A2HostState::hiresPage(std::size_t page) const {
  return pages_.hires.at(page & 1u).data();
}

}  // namespace eos::a2
