/*
 * Fail-closed driver for tests/language-card-fail-test.sh. Includes the
 * generated program (lc-fail-generated.c in the include path).
 *
 * Usage: driver <mode>
 *   unrecorded-mapping: switch to bank 1 (no BANK1 store was recorded), then
 *                       run the upper PC $D000.
 *   unknown-store-pc:   with bank 2 selected, run $D7F0, which no recording reached.
 * Each must stop with an error (exit status 1) and print the reason on stderr.
 */
#include "lc-fail-generated.c"
#include "apple2tc/a2host_api.h"

#include <stdio.h>
#include <string.h>

int main(int argc, char **argv) {
  if (argc != 2) {
    fprintf(stderr, "usage: %s <mode>\n", argv[0]);
    return 2;
  }
  a2host_init_emulation();
  if (strcmp(argv[1], "unrecorded-mapping") == 0) {
    (void)peek(0xC08B);
    (void)peek(0xC08B); /* bank 1, RAM read */
    s_pc = 0xD000;
  } else if (strcmp(argv[1], "unknown-store-pc") == 0) {
    (void)peek(0xC083);
    (void)peek(0xC083); /* bank 2, RAM read */
    s_pc = 0xD7F0;
  } else {
    fprintf(stderr, "unknown mode %s\n", argv[1]);
    return 2;
  }
  run_emulated(1000);
  fprintf(stderr, "driver: returned without failing\n");
  return 0;
}
