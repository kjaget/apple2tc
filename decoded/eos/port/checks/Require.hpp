#pragma once

#include <cstdio>
#include <cstdlib>

namespace eos::checks {

// Always-on check: unlike assert(), it is kept in Release builds.
[[noreturn]] inline void fail(const char *expr, const char *file, int line) {
  std::fprintf(stderr, "%s:%d: requirement failed: %s\n", file, line, expr);
  std::exit(1);
}

} // namespace eos::checks

#define EOS_REQUIRE(cond) ((cond) ? (void)0 : ::eos::checks::fail(#cond, __FILE__, __LINE__))
