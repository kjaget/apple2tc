#include "generation-site-composition-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <string.h>

int main(int argc, char **argv) {
  a2host_init_emulation();
  init_emulated();

  if (argc > 1 && strcmp(argv[1], "operand") == 0)
    ram_poke(0x0406, 0x33);
  else if (argc > 1 && strcmp(argv[1], "opcode") == 0)
    ram_poke(0x0405, 0x00);
  else
    ram_poke(0x0405, 0xA2);

  s_pc = 0x0300;
  run_emulated(1000);

  if (argc > 1)
    return 0;

  assert(ram_peek(0x0200) == 0x11);
  assert(ram_peek(0x0201) == 0x11);
  return 0;
}
