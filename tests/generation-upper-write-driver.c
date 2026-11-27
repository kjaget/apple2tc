#include "generation-switch-generated.c"
#include "apple2tc/a2host_api.h"

#include <string.h>

int main(int argc, char **argv) {
  a2host_init_emulation();
  init_emulated();

  if (argc != 2)
    return 2;
  if (strcmp(argv[1], "disk-rom") == 0) {
    io_set_disk2_rom_present(1);
    if (io_peek(0xc600) != a2_disk2_rom_peek(0) ||
        io_inspect(0xc6ff) != a2_disk2_rom_peek(0xff) ||
        ram_peek(0xc600) != a2_disk2_rom_peek(0))
      return 1;
    return 0;
  }
  if (strcmp(argv[1], "disk-conflict") == 0) {
    static const uint8_t disk[143360] = {0};
    if (!a2_disk2_mount(&a2host_io()->disk2, 0, disk, sizeof(disk)))
      return 1;
    io_set_disk2_rom_present(0);
    return 0;
  }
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
