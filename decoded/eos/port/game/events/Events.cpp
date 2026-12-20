#include "Events.hpp"

namespace eos::game::events {

bool NewsQueue::append(const NewsItem &item) noexcept {
  if (size == items.size()) {
    return false;
  }
  items[size++] = item;
  return true;
}

}  // namespace eos::game::events
