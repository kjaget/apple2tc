#pragma once

#include <algorithm>
#include <atomic>
#include <thread>
#include <vector>

namespace eos::checks {

// Calls play(0) to play(count - 1), several at a time; for checks that play many whole games.
// The calls must not change anything they share, except through atomics.
template <typename Play>
void inParallel(unsigned count, const Play &play) {
  std::atomic<unsigned> next{0};
  const auto work = [&] {
    for (auto i = next++; i < count; i = next++)
      play(i);
  };
  // Not more than 8 threads: builds and other checks may run beside this one.
  const auto threads = std::clamp(std::thread::hardware_concurrency(), 1U, 8U);
  std::vector<std::thread> pool;
  for (unsigned i = 1; i < threads; ++i)
    pool.emplace_back(work);
  work();
  for (auto &thread : pool)
    thread.join();
}

} // namespace eos::checks
