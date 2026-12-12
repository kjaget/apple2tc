#include "region-generated.c"
#include "apple2tc/a2host_api.h"

#include <stdlib.h>
#include <string.h>

// Drives the generated overlay program into states it must refuse.
int main(int argc, char **argv) {
  if (argc != 2)
    return 2;
  a2host_init_emulation();
  init_emulated();
  if (!strcmp(argv[1], "before-install")) {
    // $6000 still holds the mapped filler.
    s_pc = 0x6000;
  } else if (!strcmp(argv[1], "unknown-contents")) {
    // A value that no version has at the first signature site.
    unsigned value = 0;
    for (; value < 256; ++value) {
      unsigned row = 0;
      for (; row != sizeof(s_region_6000_versions) / sizeof(int); ++row)
        if (s_region_6000_values[row * (sizeof(s_region_6000_sites) / 2)] == value)
          break;
      if (row == sizeof(s_region_6000_versions) / sizeof(int))
        break;
    }
    ram_poke(s_region_6000_sites[0], (uint8_t)value);
    s_pc = 0x6000;
  } else if (!strcmp(argv[1], "partial-copy")) {
    // Only the first half of overlay B: the last signature byte still differs.
    for (unsigned i = 0; i < 0x20; ++i)
      ram_poke(0x6000 + i, s_ram[0x4100 + i]);
    s_pc = 0x6000;
  } else if (!strcmp(argv[1], "unknown-pc")) {
    // Overlay A fully installed, but the PC is in the middle of an instruction.
    for (unsigned i = 0; i < 0x40; ++i)
      ram_poke(0x6000 + i, s_ram[0x4000 + i]);
    s_pc = 0x6001;
  } else {
    return 2;
  }
  run_emulated(1000);
  return 0;
}
