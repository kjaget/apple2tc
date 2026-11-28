#include "generation-switch-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static unsigned start_cycles;

static void report_result(void) {
  printf("pc=%04x cycles=%u result=%02x\n", s_pc, get_cycles() - start_cycles,
         ram_peek(0x0200));
}

static void run_entry(void) {
  s_sp = 0xff;
  push16(0x037f);
  s_pc = 0x0320;
  s_remaining_cycles = 0;
  run_emulated(1);
}

int main(int argc, char **argv) {
  (void)argv;
  a2host_init_emulation();
  s_x = 0;
  ram_poke(0x0200, 0x55);
  if (argc > 1) {
    ram_poke(0x0210, 0x9d);
    ram_poke(0x0327, 0x01);
    start_cycles = get_cycles();
    atexit(report_result);
    run_entry();
    return 3;
  }
  ram_poke(0x0210, 0x60);
  start_cycles = get_cycles();
  run_entry();
  assert(s_pc == 0x0380 && get_cycles() - start_cycles == 14);
  assert(ram_peek(0x0200) == 0x55);
  ram_poke(0x0210, 0x9d);
  start_cycles = get_cycles();
  run_entry();
  assert(s_pc == 0x0380 && get_cycles() - start_cycles == 25);
  assert(ram_peek(0x0200) == 0x9d && ram_peek(0x0201) == 0x11);
  return 0;
}
