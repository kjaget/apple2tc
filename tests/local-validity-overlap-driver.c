#include "shadow-generated.c"
#include "apple2tc/a2host_api.h"
#include "local-validity-shadow-check.h"

#include <stdio.h>

static size_t unit_starting_at(uint16_t pc) {
  for (size_t i = 0; i < sizeof(s_local_units) / sizeof(s_local_units[0]); ++i) {
    const a2_local_unit_t *unit = &s_local_units[i];
    for (size_t s = 0; s < unit->signature_count; ++s) {
      const a2_local_signature_t *signature = &unit->signatures[s];
      if (signature->constraint_count && signature->constraints[0].address == pc)
        return i;
    }
  }
  assert(false && "missing overlap entry");
  return 0;
}

int main(void) {
  a2host_init_emulation();
  init_emulated();
  check_resolved();
  size_t operand_unit = unit_starting_at(0x340);
  size_t opcode_unit = unit_starting_at(0x341);
  assert(operand_unit != opcode_unit);
  assert(s_ram[0x341] == 0x60);
  ram_poke(0x341, 0x61);
  assert(!s_local_states[operand_unit].dirty && s_local_states[opcode_unit].dirty);
  check_resolved();
  ram_poke(0x341, 0x60);
  assert(!s_local_states[operand_unit].dirty && s_local_states[opcode_unit].dirty);
  check_resolved();
  puts("Dynamic operand remains an opcode dependency in the overlapping entry");
  return 0;
}
