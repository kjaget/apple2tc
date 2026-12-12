/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

/// \file
/// Ctrl+key translation policy; see a2host_ctrl_ascii() in a2host_api.h.

#include "apple2tc/a2host_api.h"

#include <stdio.h>

static int failures;

static void check(bool ok, const char *what) {
  printf("%s: %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok)
    ++failures;
}

int main(void) {
  bool all = true;
  for (int c = 'A'; c <= 'Z'; ++c)
    all &= a2host_ctrl_ascii(c, true, false, false) == c - 'A' + 1;
  check(all, "Ctrl+A..Z -> 0x01..0x1A");
  check(a2host_ctrl_ascii('S', true, false, false) == 0x13, "Ctrl+S is 0x13");
  check(a2host_ctrl_ascii('S', false, false, false) == -1, "plain S is not a ctrl char");
  check(a2host_ctrl_ascii(' ', true, false, false) == 0, "Ctrl+Space is 0");
  check(a2host_ctrl_ascii(' ', false, false, false) == -1, "plain Space is not a ctrl char");
  check(a2host_ctrl_ascii('5', true, false, false) == -1, "Ctrl+digit unsupported");
  check(a2host_ctrl_ascii('[', true, false, false) == -1, "Ctrl+punct unsupported");
  check(a2host_ctrl_ascii('S', true, true, false) == -1, "Ctrl+Alt rejected");
  check(a2host_ctrl_ascii('S', true, false, true) == -1, "Ctrl+Super rejected");
  return failures ? 1 : 0;
}
