#include "generation-switch-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void run_body(uint16_t pc) {
  s_sp = 0xff;
  push16(0x037f);
  s_pc = pc;
  s_remaining_cycles = 0;
  run_emulated(1);
}

static void report_result(void) {
  printf("a=%02x result=%02x\n", s_a, ram_peek(0x0200));
}

int main(int argc, char **argv) {
  a2host_init_emulation();
  ram_poke(0x0400, 0xa9);
  ram_poke(0x0405, 0xa9);
  ram_poke(0x0200, 0x55);
  ram_poke(0x0202, 0);
  ram_poke(0x0405, 0xa0);
  if (argc > 1 && strcmp(argv[1], "install") == 0) {
    s_a = 0x66;
    atexit(report_result);
    run_body(0x0400);
    return 3;
  }
  run_body(0x0900);
  assert(ram_peek(0x0202) == 1);
  ram_poke(0x0400, 0xa2);
  run_body(0x0400);
  assert(s_x == 0x11 && s_y == 0x22);
  ram_poke(0x0405, 0xa9);
  if (argc > 1 && strcmp(argv[1], "restore") == 0) {
    s_a = 0x66;
    ram_poke(0x0200, 0x55);
    atexit(report_result);
    run_body(0x0400);
    return 3;
  }
  run_body(0x0900);
  assert(ram_peek(0x0202) == 2);
  ram_poke(0x0400, 0xa9);
  run_body(0x0400);
  assert(s_a == 0x22 && ram_peek(0x0200) == 0x11 && ram_peek(0x0201) == 0x22);
  return 0;
}
