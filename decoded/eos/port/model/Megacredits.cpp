#include "Megacredits.hpp"

namespace eos::model {

namespace {

// "1,234.5" for ticks of 0.1 mcr.
std::string tickText(std::uint64_t ticks) {
  std::string whole = std::to_string(ticks / 10);
  for (std::size_t at = whole.size(); at > 3; at -= 3)
    whole.insert(at - 3, ",");
  return whole + "." + static_cast<char>('0' + ticks % 10);
}

} // namespace

std::string Megacredits::format() const {
  return tickText(ticks_);
}

std::string MegacreditDelta::format() const {
  if (ticks_ >= 0) {
    return tickText(static_cast<std::uint64_t>(ticks_));
  }
  return "-" + tickText(static_cast<std::uint64_t>(-(ticks_ + 1)) + 1U);
}

}  // namespace eos::model
