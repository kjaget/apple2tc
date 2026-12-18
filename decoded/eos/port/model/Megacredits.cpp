#include "Megacredits.hpp"

#include <iomanip>
#include <sstream>

namespace eos::model {

std::string Megacredits::format() const {
  std::ostringstream stream;
  stream << (ticks_ / 10U) << '.' << (ticks_ % 10U);
  return stream.str();
}

std::string MegacreditDelta::format() const {
  std::ostringstream stream;
  std::uint64_t magnitude;
  if (ticks_ < 0) {
    stream << '-';
    magnitude =
        static_cast<std::uint64_t>(-(ticks_ + 1)) + 1U;
  } else {
    magnitude = static_cast<std::uint64_t>(ticks_);
  }
  stream << (magnitude / 10) << '.' << (magnitude % 10);
  return stream.str();
}

}  // namespace eos::model
