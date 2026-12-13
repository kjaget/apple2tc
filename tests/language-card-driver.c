#include "language-card-generated.c"
#include "apple2tc/a2host_api.h"
#include <stdlib.h>

static void check(unsigned actual, unsigned expected, const char *description) {
  if (actual != expected) {
    fprintf(stderr, "%s: got $%X, expected $%X\n", description, actual, expected);
    exit(1);
  }
}

// Runs operand-observed.s through generation output ("observed-operands").
int main(int argc, char **argv) {
  a2host_init_emulation();
  if (argc > 1 && strcmp(argv[1], "observed-operands") == 0) {
    s_pc = 0x0300;
    s_sp = 0xFF;
    run_emulated(1000);
    check(ram_peek(0x0200), 0x11, "initial low operand");
    check(ram_peek(0x0201), 0x22, "indirectly modified low operand");
    check(ram_peek(0x0202), 0x11, "restored low operand");
    check(ram_peek(0x0203), 0x11, "bank 2 operand");
    check(ram_peek(0x0204), 0x22, "bank 1 operand");
    check(ram_peek(0x0205), 0x45, "initial absolute operand");
    check(ram_peek(0x0206), 0x67, "modified high operand byte");
    return 0;
  }
  fprintf(stderr, "usage: language-card-test observed-operands\n");
  return 2;
}
