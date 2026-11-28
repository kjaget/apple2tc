#define A2_LOCAL_TEST_COUNTERS
#include "generation-switch-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned start_cycles;

static void report_result(void) {
  printf("pc=%04x result=%02x cycles=%u\n", s_pc, ram_peek(0x0200),
         get_cycles() - start_cycles);
}

static void run_entry(void) {
  s_pc = 0x0300;
  s_remaining_cycles = 0;
  run_emulated(1);
}

int main(int argc, char **argv) {
  a2host_init_emulation();
  if (argc > 1 && (strcmp(argv[1], "external") == 0 ||
                   strcmp(argv[1], "external-invalid") == 0)) {
    ram_poke(0x0305, 0xa9);
    s_pc = 0x0305;
    s_remaining_cycles = 0;
    run_emulated(1);
    assert(s_a == 0x11 && s_pc == 0x0380);
    if (strcmp(argv[1], "external-invalid") == 0) {
      ram_poke(0x0305, 0xa2);
      s_pc = 0x0305;
      s_remaining_cycles = 0;
      run_emulated(1);
      return 3;
    }
    return 0;
  }
  if (argc > 1) {
    ram_poke(0x0200, 0x55);
    ram_poke(0x0307, 0x00);
    start_cycles = get_cycles();
    atexit(report_result);
    run_entry();
    return 3;
  }
  run_entry();
  assert(s_x == 0x11 && s_pc == 0x0380);
  size_t resolutions = s_a2_local_full_resolutions;
  run_entry();
  assert(s_a2_local_full_resolutions == resolutions);
  ram_poke(0x0305, 0xa9);
  run_entry();
  assert(s_x == 0x11 && s_a2_local_full_resolutions == resolutions + 1);
  return 0;
}
