#include "generation-switch-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <stdio.h>

int main(void) {
  a2host_init_emulation();
  init_emulated();

  assert(generation_write_affects_pc(0x0305, 0x0305, 0xa9, 0xa2));
  assert(!generation_write_affects_pc(0x0305, 0x0200, 0x00, 0x11));
  assert(!generation_write_affects_pc(0x0305, 0x0305, 0xa9, 0xa9));

  ram_poke(0x0300, 0xea);
  assert(s_generation_dirty);
  assert(generation_complete_match() == -1);
  assert(generation_match_at_pc(s_active_generation, 0x0305, false) == 0);

  s_pc = 0x0305;
  run_emulated(1000);
  assert(s_active_generation == 0);
  assert(s_generation_dirty);
  assert(s_a == 0x11);
  assert(ram_peek(0x0200) == 0x11);
  puts("Remaining-suffix dispatch ignores an already-executed modified prefix");
  return 0;
}
