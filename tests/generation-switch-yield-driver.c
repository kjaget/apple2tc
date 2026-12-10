#include "generation-switch-generated.c"
#include "apple2tc/a2host_api.h"
#include "apple2tc/a2io.h"
#include "apple2tc/probe.h"

#include <stdio.h>
#include <stdlib.h>

int main(int argc, char **argv) {
  const char *key_file = NULL;
  unsigned key_cycle = 0;
  unsigned key_offset = 0;
  unsigned key_value = 0;
  bool key_pending = false;
  int positional_argc = argc;
  while (positional_argc > 1 &&
         strncmp(argv[positional_argc - 1], "--", 2) == 0) {
    const char *option = argv[--positional_argc];
    if (strncmp(option, "--key-file=", 11) == 0)
      key_file = option + 11;
    else if (strncmp(option, "--key-offset=", 13) == 0)
      key_offset = (unsigned)strtoul(option + 13, NULL, 10);
    else
      return 2;
  }
  if (key_offset && !key_file)
    return 2;
  if (key_file) {
    FILE *keys = fopen(key_file, "rt");
    if (!keys || fscanf(keys, "%u %u", &key_cycle, &key_value) != 2 ||
        key_value > 0xff) {
      fprintf(stderr, "Expected one cycle-stamped key in %s\n", key_file);
      if (keys)
        fclose(keys);
      return 2;
    }
    fclose(keys);
    key_cycle = key_cycle > key_offset ? key_cycle - key_offset : 0;
    key_pending = true;
    a2host_enable_scheduled_keys();
  }
  if (positional_argc != 5 && positional_argc != 7 && positional_argc != 9)
    return 2;
  a2host_init_emulation();
  init_emulated();
  if (key_file)
    // a2run consumes its boot-only dummy Return before entering the program.
    a2_io_poke(a2host_io(), 0xC010, 0, (unsigned)s_cycles);
  if (positional_argc >= 7) {
    s_y = (uint8_t)strtoul(argv[5], NULL, 16);
    s_sp = (uint8_t)strtoul(argv[6], NULL, 16);
  }
  if (positional_argc == 9) {
    s_x = (uint8_t)strtoul(argv[7], NULL, 16);
    if (strtoul(argv[8], NULL, 10))
      ram_poke(0x0400, 0x60);
  }
  probe_load_script(argv[1]);
  probe_set_output_path(argv[2]);

  char regs_path[1024];
  if (snprintf(regs_path, sizeof(regs_path), "%s.regs", argv[3]) >=
      (int)sizeof(regs_path)) {
    fprintf(stderr, "Snapshot path is too long\n");
    return 2;
  }
  probe_snapshot_at(0x0380, argv[3], regs_path);

  g_debug = DebugASM;
  unsigned budget = (unsigned)strtoul(argv[4], NULL, 10);
  if (!budget) {
    fprintf(stderr, "Cycle budget must be positive\n");
    return 2;
  }
  for (unsigned calls = 0; calls != 20000 && probe_snapshot_missed(); ++calls) {
    if (key_pending && (unsigned)s_cycles >= key_cycle) {
      if (!a2_io_push_key(a2host_io(), (uint8_t)key_value)) {
        fprintf(stderr, "Could not deliver key from %s\n", key_file);
        return 2;
      }
      key_pending = false;
    }
    run_emulated(budget);
  }

  if (probe_snapshot_missed()) {
    fprintf(stderr, "Generated program did not reach $0380\n");
    return 1;
  }
  probe_close_output();
  probe_report_unfired();
  return 0;
}
