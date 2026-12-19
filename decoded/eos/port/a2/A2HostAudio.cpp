#include "../ports/Audio.hpp"

#include <apple2tc/a2host.h>

#include <memory>
#include <type_traits>

#include "A2HostInternal.hpp"

namespace eos::a2 {

class A2Audio final : public ports::Audio {
 public:
  void play(const ports::SoundEvent &event) override { playApple2Sound(event); }
};

void playApple2Sound(const ports::SoundEvent &event) {
  std::visit(
      [](const auto &sound) {
        using T = std::decay_t<decltype(sound)>;
        if constexpr (std::is_same_v<T, ports::Tone>) {
          for (unsigned i = 0; i < sound.count; ++i) {
            io_poke(0xc030, 0);
            advanceAdapterCycles(sound.delay1);
            io_poke(0xc030, 0);
            advanceAdapterCycles(sound.delay2);
          }
        } else {
          for (unsigned i = 0; i < sound.voice1; ++i) {
            io_poke(0xc030, 0);
            advanceAdapterCycles(sound.voice2 ? sound.voice2 : 1u);
          }
        }
      },
      event);
}

std::unique_ptr<ports::Audio> makeApple2Audio() {
  return std::make_unique<A2Audio>();
}

}  // namespace eos::a2
