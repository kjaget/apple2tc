/*
 * Driver for tests/language-card-behavior-test.py. Includes the generated
 * program (passed as lc-behavior-generated.c in the include path), runs it until
 * its PC reaches the stop address at a block boundary, and writes the 64K view
 * of memory (card stores visible under the mapping at the stop) and the registers.
 *
 * Usage: driver <stop-hex> <ram-out> <regs-out>
 */
#include "lc-behavior-generated.c"
#include "apple2tc/a2host_api.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
  if (argc != 4) {
    fprintf(stderr, "usage: %s <stop-hex> <ram-out> <regs-out>\n", argv[0]);
    return 2;
  }
  const unsigned stop = (unsigned)strtoul(argv[1], NULL, 16);
  a2host_init_emulation();
  for (unsigned i = 0; s_pc != stop; ++i) {
    if (i == 1000000) {
      fprintf(stderr, "stop $%04X not reached\n", stop);
      return 3;
    }
    run_emulated(1);
  }
  const uint8_t *ram = get_ram();
  FILE *out = fopen(argv[2], "wb");
  if (!out || fwrite(ram, 1, 0x10000, out) != 0x10000) {
    fprintf(stderr, "cannot write %s\n", argv[2]);
    return 4;
  }
  fclose(out);
  const regs_t regs = get_regs();
  out = fopen(argv[3], "w");
  if (!out)
    return 4;
  fprintf(out, "pc %04x\na %02x\nx %02x\ny %02x\nsp %02x\nstatus %02x\n", regs.pc, regs.a,
          regs.x, regs.y, regs.sp, regs.status);
  fclose(out);
#ifdef A2TC_LC_COUNTERS
  /* Store-unit counters (plan 5.7): generated code declares lc_counters(). */
  {
    uint64_t counters[6];
    lc_counters(counters);
    out = fopen(argv[3], "a");
    if (!out)
      return 4;
    fprintf(out, "upper_dispatches %llu\nupper_rechecks %llu\nupper_recheck_exits %llu\n"
                 "upper_cycles %llu\nswitch_accesses %llu\nmapping_changes %llu\n",
            (unsigned long long)counters[0], (unsigned long long)counters[1],
            (unsigned long long)counters[2], (unsigned long long)counters[3],
            (unsigned long long)counters[4], (unsigned long long)counters[5]);
    fclose(out);
  }
#endif
  return 0;
}
