#include "region-generated.c"
#include "apple2tc/a2host_api.h"

#include <stdlib.h>
#include <string.h>

#ifdef A2TC_IRC1
// IR-C names the region signature s_<sites|values|bodies>_region_6000 and has
// no s_pc to start from: it runs from the start address, so the two states that
// need a forced PC are checked on the generated text by the script instead
// (exit status 77), and the other two corrupt the overlay's source image so the
// program installs contents that no version has.
#define s_region_6000_sites s_sites_region_6000
#define s_region_6000_values s_values_region_6000
#define s_region_6000_versions s_bodies_region_6000
#endif

// Drives the generated overlay program into states it must refuse.
int main(int argc, char **argv) {
  if (argc != 2)
    return 2;
  a2host_init_emulation();
  init_emulated();
#ifdef A2TC_IRC1
  if (!strcmp(argv[1], "before-install") || !strcmp(argv[1], "unknown-pc"))
    return 77;
  if (!strcmp(argv[1], "unknown-contents")) {
    unsigned value = 0;
    for (; value < 256; ++value) {
      unsigned row = 0;
      for (; row != sizeof(s_region_6000_versions) / sizeof(int); ++row)
        if (s_region_6000_values[row * (sizeof(s_region_6000_sites) / 2)] == value)
          break;
      if (row == sizeof(s_region_6000_versions) / sizeof(int))
        break;
    }
    // The image at $4000 is copied to $6000 by the program.
    ram_poke(0x4000 + (s_region_6000_sites[0] - 0x6000), (uint8_t)value);
  } else if (!strcmp(argv[1], "partial-copy")) {
    // Only the first half of the image arrives: the tail is still filler, so
    // the last signature byte differs from every version.
    for (unsigned i = 0x20; i < 0x40; ++i)
      ram_poke(0x4000 + i, 0xea);
  } else {
    return 2;
  }
  run_emulated(100000);
  return 0;
#endif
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
