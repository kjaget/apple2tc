#include "../ports/Audio.hpp"

namespace eos::a2 {

class A2Audio final : public ports::Audio {
 public:
  explicit A2Audio(ports::Audio &sink) : sink_(sink) {}
  void play(const ports::SoundEvent &event) override { sink_.play(event); }

 private:
  ports::Audio &sink_;
};

}  // namespace eos::a2
