#define A2_LOCAL_TEST_COUNTERS
#include "generation-local-single-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void run_at(uint16_t pc) {
  s_pc = pc;
  s_remaining_cycles = 0;
  run_emulated(1);
}

static unsigned expected_cycles;

static void report_result(void) {
  printf("result=%02x cycles=%u expected=%u\n",
         ram_peek(0x0200), get_cycles(), expected_cycles);
}

int main(int argc, char **argv) {
  a2host_init_emulation();
  assert(sizeof(s_local_units) / sizeof(s_local_units[0]) == 1);
  if (argc > 1) {
    ram_poke(0x0200, 0);
    if (strcmp(argv[1], "opcode") == 0)
      ram_poke(0x0400, 0xa2);
    else if (strcmp(argv[1], "operand") == 0)
      ram_poke(0x0401, 0x22);
    else if (strcmp(argv[1], "store") == 0)
      run_at(0x0340);
    else
      return 2;
    run_at(0x0380);
    expected_cycles = get_cycles();
    atexit(report_result);
    run_at(0x0400);
    return 3;
  }

  size_t resolutions = s_a2_local_full_resolutions;
  run_at(0x0400);
  assert(ram_peek(0x0200) == 0x11);
  ram_poke(0x0400, 0xa9);
  ram_poke(0x02ff, 0x44);
  run_at(0x0400);
  assert(s_a2_local_full_resolutions == resolutions);

  run_at(0x0340);
  assert(s_local_states[0].dirty);
  run_at(0x0380);
  assert(s_local_states[0].dirty);
  ram_poke(0x0400, 0xa9);
  run_at(0x0400);
  assert(ram_peek(0x0200) == 0x11);
  assert(s_a2_local_full_resolutions == resolutions + 1);
  run_at(0x0400);
  assert(s_a2_local_full_resolutions == resolutions + 1);

  reset_regs();
  init_emulated();
  run_at(0x0400);
  assert(ram_peek(0x0200) == 0x11);
  return 0;
}
