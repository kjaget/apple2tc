#define A2_LOCAL_TEST_COUNTERS
#include "generation-switch-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned expected_cycles;

static void report_result(void) {
  printf("a=%02x x=%02x cycles=%u expected=%u\n",
         s_a, s_x, get_cycles(), expected_cycles);
}

static void run_body(void) {
  s_sp = 0xff;
  push16(0x037f);
  s_pc = 0x0900;
  s_remaining_cycles = 0;
  run_emulated(1);
}

int main(int argc, char **argv) {
  a2host_init_emulation();
  assert(sizeof(s_local_units) / sizeof(s_local_units[0]) == 1);
  if (argc > 1) {
    if (strcmp(argv[1], "opcode") == 0)
      ram_poke(0x0900, 0x00);
    else if (strcmp(argv[1], "suffix") == 0)
      ram_poke(0x0902, 0xea);
    else if (strcmp(argv[1], "unknown") == 0) {
      s_local_states[0].cached.kind = A2_LOCAL_UNKNOWN;
      s_local_states[0].dirty = false;
    } else if (strcmp(argv[1], "ambiguous") == 0) {
      s_local_states[0].cached.kind = A2_LOCAL_AMBIGUOUS;
      s_local_states[0].dirty = false;
    } else
      return 2;
    s_a = 0x55;
    s_x = 0x66;
    expected_cycles = get_cycles();
    atexit(report_result);
    run_body();
    return 3;
  }

  ram_poke(0x0900, 0xa9);
  ram_poke(0x0901, 0x11);
  ram_poke(0x0902, 0x60);
  run_body();
  assert(s_a == 0x11 && s_pc == 0x0380);
  size_t resolutions = s_a2_local_full_resolutions;
  run_body();
  assert(s_a2_local_full_resolutions == resolutions);

  ram_poke(0x0900, 0xa2);
  ram_poke(0x0901, 0x22);
  run_body();
  assert(s_x == 0x22 && s_pc == 0x0380);
  assert(s_a2_local_full_resolutions == resolutions + 1);
  run_body();
  assert(s_a2_local_full_resolutions == resolutions + 1);

  ram_poke(0x0900, 0xa9);
  ram_poke(0x0901, 0x11);
  run_body();
  assert(s_a == 0x11 && s_pc == 0x0380);
  assert(s_a2_local_full_resolutions == resolutions + 2);
  return 0;
}
