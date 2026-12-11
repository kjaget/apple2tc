#pragma once

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <optional>
#include <unistd.h>

namespace a2tc_timing {

using Clock = std::chrono::steady_clock;

inline bool enabled() {
  static const bool value = [] {
    const char *setting = std::getenv("A2TC_TIMING");
    return setting && setting[0] == '1' && setting[1] == '\0';
  }();
  return value;
}

inline std::optional<unsigned long long> residentMemoryKiB() {
  FILE *statm = std::fopen("/proc/self/statm", "r");
  if (!statm)
    return std::nullopt;
  unsigned long totalPages = 0;
  unsigned long residentPages = 0;
  const bool read = std::fscanf(statm, "%lu %lu", &totalPages, &residentPages) == 2;
  std::fclose(statm);
  const long pageSize = sysconf(_SC_PAGESIZE);
  if (!read || pageSize <= 0 || residentPages > totalPages)
    return std::nullopt;
  return residentPages * static_cast<unsigned long long>(pageSize) / 1024;
}

class Timer {
public:
  explicit Timer(const char *phase) : phase_(phase), active_(enabled()) {
    if (active_)
      started_ = Clock::now();
  }

  bool active() const {
    return active_;
  }

  long long elapsedMilliseconds() const {
    if (!active_)
      return 0;
    return std::chrono::duration_cast<std::chrono::milliseconds>(
               Clock::now() - started_)
        .count();
  }

  void report(const char *detail = nullptr) const {
    if (!active_)
      return;
    const auto elapsed =
        std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - started_).count();
    const auto rss = residentMemoryKiB();
    std::fprintf(stderr, "A2TC_TIMING phase=%s elapsed_ms=%lld", phase_,
                 static_cast<long long>(elapsed));
    if (rss)
      std::fprintf(stderr, " rss_kb=%llu", *rss);
    else
      std::fprintf(stderr, " rss_kb=unavailable");
    if (detail)
      std::fprintf(stderr, " detail=%s", detail);
    std::fputc('\n', stderr);
  }

private:
  const char *phase_;
  bool active_;
  Clock::time_point started_;
};

}
