#include "Clock.hpp"

namespace eos::ports {

void NormalClock::pause(UiDuration duration) {
  if (wait_) {
    wait_(duration);
  } else if (duration.count() > 0) {
    std::this_thread::sleep_for(duration);
  }
}

}  // namespace eos::ports
