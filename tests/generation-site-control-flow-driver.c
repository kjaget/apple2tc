#include "generation-site-control-flow-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <string.h>

int main(int argc, char **argv) {
  a2host_init_emulation();
  init_emulated();

  const bool patched = argc > 1 && strcmp(argv[1], "patched") == 0;
  const uint8_t original_value = ram_peek(0x0200);
  const uint8_t original_following_value = ram_peek(0x0201);
  if (patched)
    ram_poke(0x0400, 0x60);

  s_pc = 0x0300;
  run_emulated(1000);

  assert(ram_peek(0x0200) == (patched ? original_value : 0x44));
  assert(ram_peek(0x0201) == (patched ? original_following_value : 0x11));
  return 0;
}
