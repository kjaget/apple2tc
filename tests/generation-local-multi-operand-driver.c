#include "generated.c"
#include "apple2tc/a2host_api.h"

int main(int argc, char **argv) {
  if (argc != 3)
    return 2;
  unsigned value = (unsigned)strtoul(argv[1], NULL, 16);
  unsigned other = (unsigned)strtoul(argv[2], NULL, 16);
  a2host_init_emulation();
  init_emulated();
  ram_poke(0x0601, value);
  ram_poke(0x0603, other);
  push16(0x037f);
  s_pc = 0x0600;
  run_emulated(1);
  return s_a == value && s_y == other ? 0 : 1;
}
