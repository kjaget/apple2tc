#include "apple2tc/system-inc.h"
#include "apple2tc/a2io.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static a2_iostate_t io;
static unsigned speaker_accesses;

static void speaker(void *ctx, unsigned cycles) {
  (void)ctx;
  (void)cycles;
  ++speaker_accesses;
}

uint8_t io_peek(uint16_t addr) {
  return a2_io_peek(&io, addr, get_cycles());
}

void io_poke(uint16_t addr, uint8_t value) {
  a2_io_poke(&io, addr, value, get_cycles());
}

uint8_t io_peek_upper(uint16_t addr) {
  return a2_language_card_peek(&io.language_card, addr - 0xD000);
}

void io_refresh_main_ram_view(uint8_t *ram) {
  a2_language_card_sync_ram(&io.language_card, ram);
}

static void check(uint8_t actual, uint8_t expected, const char *description) {
  if (actual != expected) {
    fprintf(stderr, "%s: got $%02X, expected $%02X\n", description, actual, expected);
    exit(1);
  }
}

static void expect(int ok, const char *description) {
  if (!ok) {
    fprintf(stderr, "language card: %s\n", description);
    exit(1);
  }
}

// Mapping API (plan Section 5.2), tested without the I/O bus.
static a2_language_card_t card;

static void lc_switch(uint16_t addr) {
  a2_language_card_decode_peek(&card, addr, false);
}

static a2_lc_store_t read_at(uint16_t addr) {
  unsigned offset = 0;
  return a2_lc_read_store(a2_language_card_mapping(&card), addr, &offset);
}

static a2_lc_store_t write_at(uint16_t addr) {
  unsigned offset = 0;
  return a2_lc_write_store(a2_language_card_mapping(&card), addr, &offset);
}

static void check_switch_row(uint16_t addr, int read_rom, a2_banked_memory_ram_select_t bank,
                             int odd) {
  // Start write-protected with the latch clear: an even access (here $C080).
  a2_language_card_init(&card);
  lc_switch(0xC080);
  lc_switch(addr);
  expect(card.banked_memory_read_rom == read_rom, "switch row read source");
  expect(card.banked_memory_ram_select == bank, "switch row bank");
  expect(card.banked_memory_write_protect, "one switch access does not write-enable");
  expect(card.prewrite == (odd != 0), "switch row latch");
  lc_switch(addr);
  expect(card.banked_memory_write_protect == !odd,
         "two successive switch accesses write-enable only odd addresses");
}

static void check_mapping_api(void) {
  static uint8_t rom_image[0x3000];
  memset(rom_image, 0xEE, sizeof(rom_image));
  // Power-on state (LD2, decided): ROM read, bank 2, write enabled, latch clear.
  a2_language_card_init(&card);
  a2_language_card_load_rom(&card, rom_image, sizeof(rom_image));
  expect(card.banked_memory_read_rom, "power-on reads ROM");
  expect(card.banked_memory_ram_select == A2_LC_RAM2, "power-on bank 2");
  expect(!card.banked_memory_write_protect, "power-on write enabled");
  expect(!card.prewrite, "power-on latch clear");
  expect(write_at(0xD000) == A2_LC_STORE_BANK2, "write before any switch reaches bank 2");
  expect(write_at(0xE000) == A2_LC_STORE_HIGH, "write before any switch reaches high RAM");
  expect(read_at(0xD000) == A2_LC_STORE_ROM && read_at(0xFFFF) == A2_LC_STORE_ROM,
         "power-on read is ROM");
  expect(write_at(0xC000) == A2_LC_STORE_NONE, "writes below $D000 are not card stores");

  // Table rows: read source, bank, and write-enable after one access and two.
  check_switch_row(0xC080, 0, A2_LC_RAM2, 0);
  check_switch_row(0xC081, 1, A2_LC_RAM2, 1);
  check_switch_row(0xC082, 1, A2_LC_RAM2, 0);
  check_switch_row(0xC083, 0, A2_LC_RAM2, 1);
  check_switch_row(0xC088, 0, A2_LC_RAM1, 0);
  check_switch_row(0xC089, 1, A2_LC_RAM1, 1);
  check_switch_row(0xC08A, 1, A2_LC_RAM1, 0);
  check_switch_row(0xC08B, 0, A2_LC_RAM1, 1);
  // Echoes ($C084-$C087, $C08C-$C08F) select the same mapping as the base row.
  for (unsigned n = 0; n < 4; ++n) {
    check_switch_row(0xC084 + n, n == 1 || n == 2, A2_LC_RAM2, n & 1);
    check_switch_row(0xC08C + n, n == 1 || n == 2, A2_LC_RAM1, n & 1);
  }

  // Write-protected writes reach no store and change nothing.
  a2_language_card_init(&card);
  lc_switch(0xC080);
  expect(card.banked_memory_write_protect, "even access write-protects");
  expect(write_at(0xD000) == A2_LC_STORE_NONE, "write-protected write has no store");
  expect(a2_language_card_poke(&card, 0x0000, 0x44) == 0, "protected poke is refused");
  expect(card.bank2_ram[0] == 0xFF, "protected poke leaves bank 2 unchanged");

  // Two different odd addresses write-enable (permissive, LD2).
  a2_language_card_init(&card);
  lc_switch(0xC080);
  lc_switch(0xC081);
  lc_switch(0xC089);
  expect(!card.banked_memory_write_protect, "two different odd addresses write-enable");
  expect(card.banked_memory_ram_select == A2_LC_RAM1, "second odd access selects bank 1");
  expect(card.banked_memory_read_rom, "odd $C089 reads ROM");
  expect(write_at(0xD000) == A2_LC_STORE_BANK1, "ROM read, RAM write: write reaches bank 1");
  expect(read_at(0xD000) == A2_LC_STORE_ROM, "ROM read, RAM write: read reaches ROM");

  // Three successive odd accesses stay write-enabled.
  a2_language_card_init(&card);
  lc_switch(0xC080);
  lc_switch(0xC081);
  lc_switch(0xC081);
  lc_switch(0xC081);
  expect(!card.banked_memory_write_protect, "three successive reads stay write-enabled");

  // An even access between two odd accesses protects again.
  a2_language_card_init(&card);
  lc_switch(0xC080);
  lc_switch(0xC081);
  lc_switch(0xC080);
  lc_switch(0xC081);
  expect(card.banked_memory_write_protect, "even access between odd accesses protects");

  // HIGH is shared by both banks; bank 1 and bank 2 are separate.
  a2_language_card_init(&card);
  lc_switch(0xC08B);
  lc_switch(0xC08B);
  expect(write_at(0xE000) == A2_LC_STORE_HIGH && write_at(0xFFFF) == A2_LC_STORE_HIGH,
         "high RAM is one store for both banks");
  expect(write_at(0xD000) == A2_LC_STORE_BANK1, "$D000 writes reach bank 1");
  lc_switch(0xC083);
  expect(write_at(0xD000) == A2_LC_STORE_BANK2, "$D000 writes reach bank 2 after $C083");
}

// The latch as seen through the I/O bus: only $C08x accesses change it, and an
// odd write counts like an odd read (plan Section 5.2, LD2).
static void check_latch_bus(void) {
  a2_language_card_init(&io.language_card);
  a2_io_poke(&io, 0xC081, 0, get_cycles());
  a2_io_peek(&io, 0xC081, get_cycles());
  expect(!io.language_card.banked_memory_write_protect, "odd write then odd read write-enables");

  a2_language_card_init(&io.language_card);
  a2_io_peek(&io, 0xC081, get_cycles());
  a2_io_peek(&io, 0xC030, get_cycles());
  a2_io_peek(&io, 0xC081, get_cycles());
  expect(!io.language_card.banked_memory_write_protect,
         "unrelated I/O between odd accesses does not clear the latch");

  a2_language_card_init(&io.language_card);
  a2_io_peek(&io, 0xC081, get_cycles());
  a2_io_peek(&io, 0xD000, get_cycles());
  a2_io_peek(&io, 0xFFFA, get_cycles());
  a2_io_peek(&io, 0xC081, get_cycles());
  expect(!io.language_card.banked_memory_write_protect,
         "upper-memory fetches and reads do not clear the latch");

  a2_language_card_init(&io.language_card);
  a2_io_peek(&io, 0xC081, get_cycles());
  a2_io_poke(&io, 0xC080, 0, get_cycles());
  a2_io_peek(&io, 0xC081, get_cycles());
  expect(io.language_card.banked_memory_write_protect,
         "an even write write-protects and clears the latch");
}

int main(void) {
  static uint8_t rom[0x3000];
  rom[0] = 0xA1;
  rom[0x2BB3] = 0xA2;
  check_mapping_api();
  a2_io_init(&io);
  a2_language_card_load_rom(&io.language_card, rom, sizeof(rom));
  a2_io_set_spkr_cb(&io, NULL, speaker);
  reset_regs();

  io.latch = 0x41;
  io.strobe = true;
  io.prev_io_addr = 0xC081;
  check(a2_io_inspect(&io, 0xC000, 42), 0xC1, "inspect keyboard");
  check(a2_io_inspect(&io, 0xC010, 42), 0, "inspect keyboard strobe");
  check(a2_io_inspect(&io, 0xC030, 42), 0, "inspect speaker");
  check(a2_io_inspect(&io, 0xC083, 42), 0, "inspect language-card switch");
  check(a2_io_inspect(&io, 0xD000, 42), 0xA1, "inspect mapped ROM");
  if (!io.strobe || io.prev_io_addr != 0xC081 || io.clock != 0 ||
      !io.language_card.banked_memory_read_rom || speaker_accesses) {
    fprintf(stderr, "inspection changed device state\n");
    return 1;
  }
  io.gameport.expiry[0] = 42;
  check(a2_io_inspect(&io, 0xC064, 41), 0x80, "inspect active paddle");
  check(a2_io_inspect(&io, 0xC064, 42), 0, "inspect expired paddle");
  if (io.clock != 0 || io.prev_io_addr != 0xC081) {
    fprintf(stderr, "paddle inspection changed device state\n");
    return 1;
  }
  check(peek(0xD000), 0xA1, "initial ROM bank");
  check(peek(0xFBB3), 0xA2, "initial upper ROM");

  peek(0xC083);
  peek(0xC083);
  poke(0xD000, 0x21);
  poke(0xFBB3, 0x22);
  check(peek(0xD000), 0x21, "bank 2 RAM");
  check(peek(0xFBB3), 0x22, "upper RAM");
  check(ram_peek(0xFBB3), 0x22, "modified operand read");

  peek(0xC08B);
  peek(0xC08B);
  poke(0xD000, 0x31);
  check(peek(0xD000), 0x31, "bank 1 RAM");
  check(peek(0xFBB3), 0x22, "shared upper RAM");

  peek(0xC080);
  check(peek(0xD000), 0x21, "bank 2 restored");
  poke(0xD000, 0x44);
  check(peek(0xD000), 0x21, "write protection");
  peek(0xC082);
  check(peek(0xD000), 0xA1, "ROM restored");
  check(peek(0xFBB3), 0xA2, "upper ROM restored");

  check_latch_bus();
  a2_io_done(&io);
  return 0;
}
