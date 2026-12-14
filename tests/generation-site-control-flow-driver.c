#include "generation-site-control-flow-generated.c"
#include "apple2tc/a2host_api.h"

#include <assert.h>
#include <string.h>

int main(int argc, char **argv) {
  a2host_init_emulation();
  init_emulated();

  const bool patched = argc > 1 && strcmp(argv[1], "patched") == 0;
  // "patched" pokes an RTS over the routine's first store at $0400. No recording
  // changed that byte, so the generated code runs the recorded body and both
  // stores still happen. This is the recording-coverage limit (generation
  // remaining-work plan A4, option 1), not a generator bug: the expectation is
  // the recorded behaviour in both modes.
  if (patched)
    ram_poke(0x0400, 0x60);

  s_pc = 0x0300;
  run_emulated(1000);

  assert(ram_peek(0x0200) == 0x44);
  assert(ram_peek(0x0201) == 0x11);
  return 0;
}
