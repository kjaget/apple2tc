#include "shadow-generated.c"
#include "apple2tc/a2host_api.h"
#include "local-validity-shadow-check.h"

#include <stdio.h>

int main(void) {
  a2host_init_emulation();
  init_emulated();
  ram_poke(0x13c, 0x00);
  check_resolved();
  for (unsigned step = 0; step < 10000 && s_pc != 0x13c; ++step)
    run_emulated(1);
  assert(s_pc == 0x13c && ram_peek(0x13c) == 0xa9);
  check_dirtied(0x13c);
  check_resolved();
  for (unsigned step = 0; step < 10000 && s_pc != 0x380; ++step)
    run_emulated(1);
  assert(s_pc == 0x380 && s_a == 0x11);
  check_resolved();
  puts("Stack writes dirty local shadow units");
  return 0;
}
