#include "apple2tc/a2io.h"
#include <stdio.h>
#include <string.h>

// Language card model (docs/plans/2026-12-12-language-card-generation-plan.md,
// Section 5.2). This file is the only place that decides which memory a read
// or write of $D000-$FFFF reaches. Everything else calls the functions below,
// including the collector, apple2tc and generated programs.
//
// Sources (plan Section 2.1):
//   * Apple IIe Technical Reference Manual, Chapter 4 "Bank-Switched Memory",
//     pp. 79-83: switch table, and write-enable by two successive reads (p. 81).
//   * Apple Language Card Installation and Operation Manual (030-0217-B):
//     Appendix D "Language Card Control Codes", pp. 26-27 (table, and power-on
//     state on p. 27); Appendix E functional block diagram, p. 28.
//   * Language Card schematic 050-0019-01 rev 01: only $C08x accesses clock the
//     card (DEVICE SELECT); the power-on clear (POC) is the only reset.
//
// Switch decode, from the low nibble of the $C08x address:
//   bit 3   selects the 4K bank at $D000-$DFFF: 1 = bank 1, 0 = bank 2
//   bit 1 ^ bit 0  selects the read source: 1 = ROM, 0 = RAM
//   bit 0 = 0 (even address)  write-protects, and clears the latch
//   bit 0 = 1 (odd address)   write-enables when the latch was set, then sets it
//
//   address  bank  read source  write
//   $C080    2     RAM          protected
//   $C081    2     ROM          protected, enabled by a second odd access
//   $C082    2     ROM          protected
//   $C083    2     RAM          enabled by a second odd access
//   $C084-$C087  echoes of $C080-$C083
//   $C088    1     RAM          protected
//   $C089    1     ROM          enabled by a second odd access
//   $C08A    1     ROM          protected
//   $C08B    1     RAM          enabled by a second odd access
//   $C08C-$C08F  echoes of $C088-$C08B
//
// The latch ("prewrite") is set by an odd $C08x access and cleared by any
// other $C08x access. Instruction fetches, data accesses to $D000-$FFFF and
// other I/O do not touch it. Power-on state: ROM read, bank 2, write enabled,
// latch clear (LD1: no RESET input is modelled).
//
// Permissive choices (Section 2.1 of the plan; LD2, decided 2026-12-12).
// Where the sources leave a case open, the reading that lets known software
// run is used. Each such choice is listed here so it can be checked:
//   * Two odd accesses to different addresses (for example $C081 then $C089)
//     enable writes, not only two accesses to one address.
//   * An odd write counts as an odd read for the latch, so a write to an odd
//     switch followed by an odd read also enables writes.
//   * Power-on write-enabled, so a write before the first switch access reaches
//     the RAM that the mapping selects (bank 2, or high RAM at $E000-$FFFF).
//     The fixed Table 4-6 and deviation 6 in the plan give this reading.
// These choices apply to emulated device semantics only. The fail-closed rules
// for recording coverage in apple2tc are not relaxed by them.

void a2_language_card_init(a2_language_card_t *lc) {
  memset(lc->bank1_ram, 0xFF, sizeof(lc->bank1_ram));
  memset(lc->bank2_ram, 0xFF, sizeof(lc->bank2_ram));
  memset(lc->high_ram, 0xFF, sizeof(lc->high_ram));
  memset(lc->rom, 0xFF, sizeof(lc->rom));
  lc->banked_memory_read_rom = true;
  lc->banked_memory_ram_select = A2_LC_RAM2;
  lc->banked_memory_write_protect = false;
  lc->prewrite = false;
  lc->visible_memory_dirty = true;
  lc->switch_accesses = 0;
  lc->mapping_changes = 0;
}

a2_lc_mapping_t a2_language_card_mapping(const a2_language_card_t *lc) {
  a2_lc_mapping_t m;
  m.read_rom = lc->banked_memory_read_rom;
  m.bank = lc->banked_memory_ram_select;
  m.write_enabled = !lc->banked_memory_write_protect;
  m.prewrite = lc->prewrite;
  return m;
}

a2_lc_mapping_t a2_lc_switch(a2_lc_mapping_t m, uint16_t addr, bool is_write) {
  // LD2: a write to a switch sets the mapping and latch like a read does.
  (void)is_write;
  const unsigned nibble = addr & 0x000F;
  m.bank = (nibble & 0x0008) ? A2_LC_RAM1 : A2_LC_RAM2;
  m.read_rom = ((nibble >> 1) & 1) ^ (nibble & 1);
  if (!(nibble & 1)) {
    m.write_enabled = false;
    m.prewrite = false;
  } else {
    if (m.prewrite)
      m.write_enabled = true;
    m.prewrite = true;
  }
  return m;
}

// Store selected by a RAM access (write, or read under RAM mapping). The
// store does not depend on the read source except in a2_lc_read_store.
static a2_lc_store_t ram_store(a2_lc_mapping_t m, uint16_t addr, unsigned *offset) {
  if (addr >= 0xE000) {
    *offset = addr - 0xE000;
    return A2_LC_STORE_HIGH;
  }
  *offset = addr - 0xD000;
  return m.bank == A2_LC_RAM1 ? A2_LC_STORE_BANK1 : A2_LC_STORE_BANK2;
}

a2_lc_store_t a2_lc_read_store(a2_lc_mapping_t m, uint16_t addr, unsigned *offset) {
  if (addr < 0xD000) {
    *offset = 0;
    return A2_LC_STORE_NONE;
  }
  if (m.read_rom) {
    *offset = addr - 0xD000;
    return A2_LC_STORE_ROM;
  }
  return ram_store(m, addr, offset);
}

a2_lc_store_t a2_lc_write_store(a2_lc_mapping_t m, uint16_t addr, unsigned *offset) {
  if (addr < 0xD000) {
    *offset = 0;
    return A2_LC_STORE_NONE;
  }
  if (!m.write_enabled) {
    *offset = 0;
    return A2_LC_STORE_NONE;
  }
  return ram_store(m, addr, offset);
}

// Storage of one store. Non-const, so poke and the visible-copy helpers share it.
static uint8_t *store_base(a2_language_card_t *lc, a2_lc_store_t s, unsigned *size) {
  switch (s) {
  case A2_LC_STORE_ROM:
    *size = sizeof(lc->rom);
    return lc->rom;
  case A2_LC_STORE_BANK1:
    *size = sizeof(lc->bank1_ram);
    return lc->bank1_ram;
  case A2_LC_STORE_BANK2:
    *size = sizeof(lc->bank2_ram);
    return lc->bank2_ram;
  case A2_LC_STORE_HIGH:
    *size = sizeof(lc->high_ram);
    return lc->high_ram;
  case A2_LC_STORE_NONE:
  default:
    *size = 0;
    return NULL;
  }
}

const uint8_t *a2_language_card_store(const a2_language_card_t *lc, a2_lc_store_t s, unsigned *size) {
  return store_base((a2_language_card_t *)lc, s, size);
}

uint32_t a2_lc_phys_index(a2_lc_store_t s, unsigned offset) {
  switch (s) {
  case A2_LC_STORE_ROM:
    return A2_LC_PHYS_ROM + offset;
  case A2_LC_STORE_BANK1:
    return A2_LC_PHYS_BANK1 + offset;
  case A2_LC_STORE_BANK2:
    return A2_LC_PHYS_BANK2 + offset;
  case A2_LC_STORE_HIGH:
    return A2_LC_PHYS_HIGH + offset;
  case A2_LC_STORE_NONE:
  default:
    return A2_LC_PHYS_NONE;
  }
}

// Load a ROM into the language card. The ROM is placed at the highest addresses of the ROM area.
// This isn't run in response to memory accesses; it is used to pre-load the ROM at startup
void a2_language_card_load_rom(a2_language_card_t *lc, const uint8_t *rom, uint16_t rom_size) {
  if (rom_size > sizeof(lc->rom)) {
    fprintf(stderr, "a2_language_card_load_rom: ROM size %u exceeds maximum %zu\n", rom_size, sizeof(lc->rom));
    return;
  }
  // Load into highest addresses of the ROM area
  uint16_t rom_start = sizeof(lc->rom) - rom_size;
  memcpy(lc->rom + rom_start, rom, rom_size);
  lc->visible_memory_dirty = true;
}

// Read the byte at offset from the start of $D000-$FFFF under the current mapping.
uint8_t a2_language_card_peek(const a2_language_card_t *lc, unsigned offset) {
  unsigned off = 0;
  const a2_lc_store_t s = a2_lc_read_store(a2_language_card_mapping(lc), 0xD000 + offset, &off);
  unsigned size = 0;
  const uint8_t *base = a2_language_card_store(lc, s, &size);
  if (!base || off >= size)
    return 0xFF;
  return base[off];
}

// Write a byte at offset from the start of $D000-$FFFF. Returns false, and
// changes nothing, when the mapping is write-protected.
bool a2_language_card_poke(a2_language_card_t *lc, unsigned offset, uint8_t value) {
  unsigned off = 0;
  const a2_lc_store_t s = a2_lc_write_store(a2_language_card_mapping(lc), 0xD000 + offset, &off);
  unsigned size = 0;
  uint8_t *base = store_base(lc, s, &size);
  if (!base || off >= size)
    return false;
  base[off] = value;
  lc->visible_memory_dirty = true;
  return true;
}

void a2_language_card_write_visible(
    a2_language_card_t *lc,
    unsigned offset,
    const uint8_t *data,
    size_t size) {
  if (offset >= sizeof(lc->rom) || size == 0)
    return;
  if (size > sizeof(lc->rom) - offset)
    size = sizeof(lc->rom) - offset;

  if (lc->banked_memory_read_rom) {
    memcpy(lc->rom + offset, data, size);
    lc->visible_memory_dirty = true;
    return;
  }

  if (offset < sizeof(lc->bank1_ram)) {
    uint8_t *bank = NULL;
    switch (lc->banked_memory_ram_select) {
    case A2_LC_RAM1:
      bank = lc->bank1_ram;
      break;
    case A2_LC_RAM2:
      bank = lc->bank2_ram;
      break;
    default:
      fprintf(stderr, "a2_language_card_write_visible: invalid banked_memory_ram_select %d\n", lc->banked_memory_ram_select);
      return;
    }

    size_t bank_part = sizeof(lc->bank1_ram) - offset;
    if (bank_part > size)
      bank_part = size;
    memcpy(bank + offset, data, bank_part);
    offset += bank_part;
    data += bank_part;
    size -= bank_part;
  }

  if (size)
    memcpy(lc->high_ram + (offset - sizeof(lc->bank1_ram)), data, size);
  lc->visible_memory_dirty = true;
}

// Used to copy the program-visible language card state into a flat
// ram buffer, used for dumping debug state.
void a2_language_card_sync_ram(a2_language_card_t *lc, uint8_t *ram) {
  if (!lc->visible_memory_dirty)
    return;
  uint8_t *dst = ram + 0xD000;

  if (lc->banked_memory_read_rom) {
    memcpy(dst, lc->rom, sizeof(lc->rom));
  } else {
    switch (lc->banked_memory_ram_select) {
    case A2_LC_RAM1:
      memcpy(dst, lc->bank1_ram, sizeof(lc->bank1_ram));
      break;
    case A2_LC_RAM2:
      memcpy(dst, lc->bank2_ram, sizeof(lc->bank2_ram));
      break;
    default:
      fprintf(stderr, "a2_language_card_sync_ram: invalid banked_memory_ram_select %d\n", lc->banked_memory_ram_select);
      return;
    }
    memcpy(dst + sizeof(lc->bank1_ram), lc->high_ram, sizeof(lc->high_ram));
  }
  lc->visible_memory_dirty = false;
}

// Apply one access to $C080-$C08F (a read or a write cycle) to the card.
// See the header comment for the model.
void a2_language_card_decode_peek(a2_language_card_t *lc, uint16_t addr, bool is_write) {
  const a2_lc_mapping_t before = a2_language_card_mapping(lc);
  const a2_lc_mapping_t after = a2_lc_switch(before, addr, is_write);
  lc->banked_memory_read_rom = after.read_rom;
  lc->banked_memory_ram_select = after.bank;
  lc->banked_memory_write_protect = !after.write_enabled;
  lc->prewrite = after.prewrite;
  lc->switch_accesses++;
  if (before.read_rom != after.read_rom || before.bank != after.bank ||
      before.write_enabled != after.write_enabled)
    lc->mapping_changes++;
  if (before.read_rom != after.read_rom || before.bank != after.bank)
    lc->visible_memory_dirty = true;
}
