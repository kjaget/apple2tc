#include "shadow-generated.c"
#include "apple2tc/a2host_api.h"

#include <stdio.h>
#include "local-validity-shadow-check.h"

int main(void) {
  a2host_init_emulation();
  init_emulated();
  check_resolved();
  const uint8_t original = s_ram[0x300];
  poke(0x300, original);
  ram_poke(0x200, 0x42);
  for (size_t i = 0; i < sizeof(s_local_states) / sizeof(s_local_states[0]); ++i)
    assert(!s_local_states[i].dirty);

  ram_poke(0x300, original ^ 1);
  check_dirtied(0x300);
  check_resolved();
  poke(0x300, original);
  check_dirtied(0x300);
  check_resolved();

  set_regs(get_regs());
  check_resolved();
  run_emulated(1000);
  check_resolved();
  assert(ram_peek(0x200) == 0xa2);
  reset_regs();
  check_resolved();
  init_emulated();
  check_resolved();
  puts("Local shadow tracks writes and preserves reference execution");
  return 0;
}
