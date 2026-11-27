#include "shadow-generated.c"
#include "apple2tc/a2host_api.h"
#include "local-validity-shadow-check.h"

#include <stdio.h>

int main(void) {
  a2host_init_emulation();
  init_emulated();
  check_resolved();
  uint8_t previous = ram_peek(0x340);
  const uint8_t expected[] = {0x61, 0x60, 0x61};
  size_t changes = 0;
  for (unsigned step = 0; step < 10000 && s_pc != 0x380; ++step) {
    run_emulated(1);
    uint8_t value = ram_peek(0x340);
    if (value != previous) {
      assert(changes < sizeof(expected) && value == expected[changes++]);
      check_dirtied(0x340);
      previous = value;
    }
    check_resolved();
  }
  assert(s_pc == 0x380 && changes == sizeof(expected));
  puts("RMW, indirect and indexed writes dirty local shadow units");
  return 0;
}
