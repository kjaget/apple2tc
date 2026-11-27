#include "generation-switch-independent-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <string.h>

static void install_region(uint16_t address, uint8_t value) {
  ram_poke(address, 0xa9);
  ram_poke(address + 1, value);
  ram_poke(address + 2, 0x4c);
  ram_poke(address + 3, 0x80);
  ram_poke(address + 4, 0x03);
}

int main(int argc, char **argv) {
  assert(argc == 2);
  a2host_init_emulation();
  init_emulated();

  if (strcmp(argv[1], "known-a") == 0) {
    install_region(0x0400, 0x11);
    assert(generation_complete_match() == 1);
    s_pc = 0x0400;
    run_emulated(20);
    assert(s_a == 0x11);
    assert(s_active_generation == 1);
    assert(!s_generation_dirty);
  } else if (strcmp(argv[1], "known-b") == 0) {
    install_region(0x0500, 0x22);
    assert(generation_complete_match() == 2);
    s_pc = 0x0500;
    run_emulated(20);
    assert(s_a == 0x22);
    assert(s_active_generation == 2);
    assert(!s_generation_dirty);
  } else if (strcmp(argv[1], "partial-unaffected") == 0) {
    ram_poke(0x0400, 0xa9);
    s_pc = 0x0500;
    run_emulated(20);
    assert(s_active_generation == 0);
    assert(!s_generation_dirty);
    assert(s_generation_opcode_site_states[0] == SIZE_MAX);
  } else if (strcmp(argv[1], "partial-affected") == 0) {
    ram_poke(0x0400, 0xa9);
    s_pc = 0x0400;
    run_emulated(20);
  } else if (strcmp(argv[1], "unrecorded-composition") == 0) {
    install_region(0x0400, 0x11);
    install_region(0x0500, 0x22);

    s_pc = 0x0400;
    run_emulated(20);
    assert(s_a == 0x11);
    assert(s_active_generation == 1);
    assert(s_generation_dirty);

    s_pc = 0x0500;
    run_emulated(20);
    assert(s_a == 0x22);
    assert(s_active_generation == 2);
    assert(s_generation_dirty);
  } else {
    return 2;
  }
  return 0;
}
