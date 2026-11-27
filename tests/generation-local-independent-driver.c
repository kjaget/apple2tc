#define A2_LOCAL_TEST_COUNTERS
#include "generation-local-independent-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned expected_cycles;

static void report_result(void) {
  printf("a=%02x x=%02x cycles=%u expected=%u\n", s_a, s_x, get_cycles(), expected_cycles);
}

static void run_body(uint16_t pc) {
  s_sp = 0xff;
  push16(0x037f);
  s_pc = pc;
  s_remaining_cycles = 0;
  run_emulated(1);
}

int main(int argc, char **argv) {
  a2host_init_emulation();
  ram_poke(0x0011, 0x44);
  ram_poke(0x0022, 0x77);

  if (argc > 1) {
    if (strcmp(argv[1], "sequence") == 0) {
      assert(argc == 3);
      ram_poke(0x0900, 0xa2);
      s_pc = 0x0300;
      s_sp = (uint8_t)strtoul(argv[2], NULL, 16);
      unsigned start = get_cycles();
      for (unsigned calls = 0; calls != 200 && s_pc != 0x0380; ++calls)
        run_emulated(1);
      if (s_pc != 0x0380)
        fprintf(stderr, "Sequence stopped at $%04X\n", s_pc);
      assert(s_pc == 0x0380);
      printf("pc=%04x a=%02x x=%02x y=%02x sp=%02x status=%02x cycles=%u\n",
             s_pc, s_a, s_x, s_y, s_sp, s_status, get_cycles() - start);
      return 0;
    } else if (strcmp(argv[1], "partial-a") == 0) {
      ram_poke(0x0400, 0xa6);
      run_body(0x0900);
      s_a = 0x55;
      s_x = 0x66;
      expected_cycles = get_cycles();
      atexit(report_result);
      run_body(0x0400);
    } else if (strcmp(argv[1], "unknown-b") == 0) {
      ram_poke(0x0900, 0x00);
      run_body(0x0400);
      s_a = 0x55;
      s_x = 0x66;
      expected_cycles = get_cycles();
      atexit(report_result);
      run_body(0x0900);
    } else {
      return 2;
    }
    return 3;
  }

  /* A's initial body and B's alternate body were never recorded together. */
  ram_poke(0x0900, 0xa2);
  run_body(0x0400);
  assert(s_a == 0x22);
  run_body(0x0900);
  assert(s_x == 0x33);
  size_t resolutions = s_a2_local_full_resolutions;
  run_body(0x0400);
  run_body(0x0900);
  assert(s_a2_local_full_resolutions == resolutions);

  ram_poke(0x0400, 0xa6);
  ram_poke(0x0402, 0xa6);
  ram_poke(0x0900, 0xa9);
  run_body(0x0400);
  assert(s_x == 0x77);
  run_body(0x0900);
  assert(s_a == 0x33);

  ram_poke(0x0400, 0xa9);
  ram_poke(0x0402, 0xa9);
  ram_poke(0x0900, 0xa2);
  run_body(0x0400);
  assert(s_a == 0x22);
  run_body(0x0900);
  assert(s_x == 0x33);
  return 0;
}
