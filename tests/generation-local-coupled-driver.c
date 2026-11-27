#include "generation-local-coupled-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void report_result(void) {
  printf("a=%02x x=%02x\n", s_a, s_x);
}

static void run_body(void) {
  s_sp = 0xff;
  push16(0x037f);
  s_pc = 0x0400;
  s_remaining_cycles = 0;
  run_emulated(1);
}

int main(int argc, char **argv) {
  (void)argv;
  a2host_init_emulation();
  if (argc > 1) {
    ram_poke(0x0400, 0xa6);
    s_a = 0x55;
    s_x = 0x66;
    atexit(report_result);
    run_body();
    return 3;
  }
  ram_poke(0x0011, 0x44);
  ram_poke(0x0022, 0x77);
  unsigned before = get_cycles();
  run_body();
  assert(s_a == 0x22);
  assert(get_cycles() - before == 10);
  ram_poke(0x0400, 0xa6);
  ram_poke(0x0402, 0xa6);
  before = get_cycles();
  run_body();
  assert(s_x == 0x77);
  assert(get_cycles() - before == 12);
  ram_poke(0x0400, 0xa9);
  ram_poke(0x0402, 0xa9);
  run_body();
  assert(s_a == 0x22);
  return 0;
}
