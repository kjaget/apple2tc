#include "generation-switch-generated.c"
#include "apple2tc/a2host_api.h"

#include <string.h>

int main(int argc, char **argv) {
  a2host_init_emulation();
  init_emulated();

  if (argc != 2)
    return 2;
  if (strcmp(argv[1], "softswitch") == 0) {
    poke(0xc000, 0);
    return 0;
  }
  if (strcmp(argv[1], "peripheral") == 0) {
    poke(0xc100, 0);
    return 0;
  }
  if (strcmp(argv[1], "language-card") == 0) {
    ram_poke(0xd000, 0);
    return 0;
  }
  return 2;
}
