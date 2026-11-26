#include "dynamic-operand-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>

int main(void) {
  a2host_init_emulation();
  init_emulated();
  s_pc = 0x0300;
  run_emulated(1000);
  assert(s_pc == 0x0400);
  assert(ram_peek(0x030b) == 0x00);
  assert(ram_peek(0x030c) == 0x04);
  return 0;
}
