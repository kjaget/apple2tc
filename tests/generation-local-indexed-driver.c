#define A2_LOCAL_TEST_COUNTERS
#include "generation-switch-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void run_entry(uint8_t x) {
  s_x = x;
  s_pc = 0x0320;
  push8(0x03);
  push8(0x7f);
  s_remaining_cycles = 0;
  run_emulated(1);
  assert(s_pc == 0x0380 && s_x == 0x11 && ram_peek(0x0200) == 0xa2);
}

static void report_result(void) {
  printf("pc=%04x result=%02x\n", s_pc, ram_peek(0x0200));
}

int main(int argc, char **argv) {
  (void)argv;
  a2host_init_emulation();
  ram_poke(0x0325, 0xa9);
  if (argc > 1) {
    ram_poke(0x0200, 0x55);
    atexit(report_result);
    run_entry(1);
    return 3;
  }
  run_entry(0);
  size_t resolutions = s_a2_local_full_resolutions;
  run_entry(0x20);
  assert(s_a2_local_full_resolutions == resolutions);
  return 0;
}
