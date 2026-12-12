/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#include "apple2tc/a2io.h"
#include "apple2tc/probe.h"
#include "apple2tc/system.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t s_pc = 0;
static uint8_t s_a = 0;
static uint8_t s_x = 0;
static uint8_t s_y = 0;
static uint8_t s_status = 0;
static uint8_t s_sp = 0;

static int s_cycles = 0;
static int s_remaining_cycles = 0;

static uint8_t s_ram[0x10000];

static inline int select_variant(const uint16_t *sites, unsigned nsites,
                                 const uint8_t *values, const int *bodies,
                                 unsigned nrows) {
  for (unsigned row = 0; row != nrows; ++row) {
    unsigned site = 0;
    while (site != nsites && s_ram[sites[site]] == values[row * nsites + site])
      ++site;
    if (site == nsites)
      return bodies[row];
  }
  return -1;
}

uint8_t g_debug = 0;

#define CYCLES(pc, cycles)                                                 \
  do {                                                                     \
    s_cycles += (cycles);                                                  \
    s_remaining_cycles -= (cycles);                                        \
    if ((g_debug & DebugASM) && (!(g_debug & DebugEmu) || branchTarget)) { \
      branchTarget = false;                                                \
      debug_asm(pc);                                                       \
    }                                                                      \
    /* At the end, not beside debug_asm above, and not gated by g_debug:   \
       the probe must observe the block's entry state, which is fixed by   \
       now, and probes are deliberately not a debug feature -- they must   \
       fire even when tracing is off, since add_default_nondebug() blanks  \
       exactly the ranges (e.g. $FCA8-$FCB3, $FD0C-$FD3C) a keyboard       \
       probe wants to sit in. */                                           \
    if (g_probe_sites)                                                     \
      probe_dispatch(pc);                                                  \
  } while (0)

/* The taken-branch penalty, charged on the CFG edge that owes it rather than
   at a program location -- see AddEdgeCycles in tools/apple2tc/ir/Values.def.
   Deliberately neither traces nor dispatches probes: pc here is the address of
   a branch that the block ending in it already reported, so doing either would
   observe a single execution of that branch twice. pc is still taken as an
   argument, unused, so the address stays visible at the call site. Also used
   by hand-written decoded C -- see decoded/snake-byte/a2rom.c. */
#define CYCLES_EDGE(pc, cycles)     \
  do {                              \
    (void)(pc);                     \
    s_cycles += (cycles);           \
    s_remaining_cycles -= (cycles); \
  } while (0)

void reset_regs(void) {
  memset(s_ram, 0xFF, 0x10000);
  s_pc = 0;
  s_a = 0;
  s_x = 0;
  s_y = 0;
  s_status = STATUS_IGNORED;
  s_sp = 0xFF;
}

void set_regs(regs_t r) {
  s_pc = r.pc;
  s_a = r.a;
  s_x = r.x;
  s_y = r.y;
  s_status = r.status;
  s_sp = r.sp;
}

regs_t get_regs(void) {
  return (regs_t){.pc = s_pc, .a = s_a, .x = s_x, .y = s_y, .status = s_status, .sp = s_sp};
}

unsigned get_cycles(void) {
  return s_cycles;
}

const uint8_t *get_ram(void) {
  io_refresh_main_ram_view(s_ram);
  return s_ram;
}

const uint8_t *get_text_page(unsigned page_index) {
  return s_ram + (page_index ? 0x0800 : 0x0400);
}

const uint8_t *get_hires_page(unsigned page_index) {
  return s_ram + (page_index ? 0x4000 : 0x2000);
}

static inline void ram_poke_impl(uint16_t addr, uint8_t value) {
  if (g_debug & DebugMem)
    printf("$%04x: $%04x=$%02x\n", s_pc, addr, value);
  if (addr >= 0xD000) {
    io_poke(addr, value);
    return;
  }
  s_ram[addr] = value;
}
void ram_poke(uint16_t addr, uint8_t value) {
  ram_poke_impl(addr, value);
}
uint8_t ram_peek(uint16_t addr) {
  if (addr >= 0xD000)
    return io_peek_upper(addr);
  return s_ram[addr];
}
uint16_t ram_peek16(uint16_t addr) {
  return ram_peek(addr) + ram_peek(addr + 1) * 256;
}
uint16_t ram_peek16al(uint16_t addr) {
  assert(!(addr & 1) && "ram_peek16al() address must be word aligned");
  if (addr >= 0xD000)
    return ram_peek16(addr);
  return *(uint16_t *)(s_ram + addr);
}

/* Language-card stores (plan 5.6). The values match A2_LC_STORE_* in a2io.h. */
enum {
  UPPER_STORE_ROM = 0,
  UPPER_STORE_BANK1 = 1,
  UPPER_STORE_BANK2 = 2,
  UPPER_STORE_HIGH = 3,
  UPPER_STORE_NONE = 4,
};

/* The card the host owns, fetched on first use (its address never changes). */
static const a2_language_card_t *s_language_card;

/* The store a CPU access of addr reaches now, UPPER_STORE_NONE below $D000.
   Inside a store function the mapping equals that store, so bytes read through
   ram_peek() are its bytes. Inline field reads through a2io's own selector
   (plan Gate 4, option 1): no call per block. */
static inline int upper_read_store(uint16_t addr) {
  unsigned offset;
  if (!s_language_card)
    s_language_card = io_language_card();
  return (int)a2_lc_read_store(a2_language_card_mapping(s_language_card), addr, &offset);
}

/* select_variant() for store units: the sites are at or above $D000 or in main
   RAM, and ram_peek() reads whichever is visible under the current mapping. */
static inline int select_variant_upper(const uint16_t *sites, unsigned nsites,
                                       const uint8_t *values, const int *bodies,
                                       unsigned nrows) {
  for (unsigned row = 0; row != nrows; ++row) {
    unsigned site = 0;
    while (site != nsites && ram_peek(sites[site]) == values[row * nsites + site])
      ++site;
    if (site == nsites)
      return bodies[row];
  }
  return -1;
}

static inline uint8_t peek_zpg(uint8_t addr) {
  return s_ram[addr];
}
static inline void poke_zpg(uint8_t addr, uint8_t value) {
  ram_poke_impl(addr, value);
}
static uint16_t peek16_zpg(uint8_t addr) {
  return peek_zpg(addr) + (peek_zpg(addr + 1) << 8);
}

static uint8_t peek(uint16_t addr) {
  if (addr >= 0xC000)
    return io_peek(addr);
  return s_ram[addr];
}
static inline void poke(uint16_t addr, uint8_t value) {
  if (addr < 0xC000) {
    ram_poke_impl(addr, value);
  } else {
    io_poke(addr, value);
  }
}
static uint16_t peek16(uint16_t addr) {
  uint8_t lo = peek(addr);
  uint8_t hi = peek(addr + 1);
  return lo + (hi << 8);
}
static uint16_t peek16al(uint16_t addr) {
  assert(!(addr & 1) && "peek16al() address must be word aligned");
  return peek16(addr);
}

static inline void push8(uint8_t v) {
  ram_poke_impl(STACK_PAGE_ADDR + s_sp--, v);
}
static inline uint8_t pop8() {
  return s_ram[STACK_PAGE_ADDR + ++s_sp];
}
static void push16(uint16_t v) {
  push8(v >> 8);
  push8(v);
}
static uint16_t pop16() {
  uint8_t tmp = pop8();
  return tmp + (pop8() << 8);
}

/// Update the N and Z flags based on the passed value and return the passed
/// value for convenience.
static uint8_t update_nz(uint8_t v) {
  static_assert(STATUS_N == 0x80, "The sign flag must be 0x80");
  s_status = (s_status & ~(STATUS_N | STATUS_Z)) | (v & STATUS_N) | (v == 0 ? STATUS_Z : 0);
  return v;
}

/// Update the N, Z, C flags.
static uint8_t update_nzc(unsigned v) {
  static_assert(STATUS_N == 0x80, "The sign flag must be 0x80");
  static_assert(STATUS_C == 0x01, "The carry flag must be 0x01");
  static_assert(STATUS_V == 0x40, "The overflow flag must be 0x40");

  s_status = (s_status & ~(STATUS_N | STATUS_Z | STATUS_C)) | (v & STATUS_N) |
      ((uint8_t)v == 0 ? STATUS_Z : 0) | ((v >> 8) & STATUS_C);
  return (uint8_t)v;
}

/// Same as updateNZC(), but C is inverted. This is used after subtractions
/// to reflect the nature of 6502's C flag as true carry and not "borrow".
static uint8_t update_nz_inv_c(unsigned v) {
  return update_nzc(v ^ 0x100);
}

/// Update the N, Z, V and C flags as a result from addition. op1 and op2 are
/// the addition operands, but only their sign bits are examined.
static uint8_t update_nzvc(unsigned v, uint8_t op1, uint8_t op2) {
  static_assert(STATUS_N == 0x80, "The sign flag must be 0x80");
  static_assert(STATUS_C == 0x01, "The carry flag must be 0x01");
  static_assert(STATUS_V == 0x40, "The overflow flag must be 0x40");

  s_status = (s_status & ~(STATUS_N | STATUS_Z | STATUS_C | STATUS_V)) | (v & STATUS_N) |
      ((uint8_t)v == 0 ? STATUS_Z : 0) | ((v >> 8) & STATUS_C) |
      (((~(op1 ^ op2) & (op1 ^ v)) >> 1) & STATUS_V);
  return (uint8_t)v;
}

/// Same as updateNZVC(), but C is inverted. This is used after subtractions
/// to reflect the nature of 6502's C flag as true carry and not "borrow".
static inline uint8_t update_nzv_inv_c(unsigned v, uint8_t op1, uint8_t op2) {
  return update_nzvc(v ^ 0x100, op1, op2);
}

/// Set the carry flag to bit 0 of the specified value.
static inline void set_c_to_bit0(uint8_t value) {
  static_assert(STATUS_C == 1, "Carry flag should be 0x01");
  s_status = (s_status & ~STATUS_C) | (value & STATUS_C);
}

/// Perform A + B + Carry in decimal mode and update the flags.
static uint8_t adc_decimal(uint8_t a, uint8_t b) {
  uint8_t c = s_status & STATUS_C;
  uint8_t al = (a & 15) + (b & 15) + c;
  if (al >= 10)
    al += 6;
  uint8_t ah = (a >> 4) + (b >> 4) + (al > 15);

  s_status &= ~(STATUS_N | STATUS_V | STATUS_Z | STATUS_C);
  if (!(uint8_t)(a + b + c))
    s_status |= STATUS_Z;
  else if (ah & 8)
    s_status |= STATUS_N;

  if (~(a ^ b) & (a ^ (ah << 4)) & 0x80)
    s_status |= STATUS_V;

  if (ah >= 10)
    ah += 6;
  if (ah > 15)
    s_status |= STATUS_C;

  return (ah << 4) | (al & 15);
}

/// Perform A - B - Carry in decimal mode and update the flags.
static uint8_t sbc_decimal(uint8_t a, uint8_t b) {
  uint8_t c = ~s_status & STATUS_C;
  uint8_t al = (a & 15) - (b & 15) - c;
  if ((int8_t)(al) < 0)
    al -= 6;
  uint8_t ah = (a >> 4) - (b >> 4) - ((int8_t)(al) < 0);

  s_status &= ~(STATUS_N | STATUS_V | STATUS_Z | STATUS_C);
  uint16_t diff = a - b - c;
  if (!(uint8_t)diff)
    s_status |= STATUS_Z;
  else if (diff & 0x80)
    s_status |= STATUS_N;

  if ((a ^ b) & (a ^ diff) & 0x80)
    s_status |= STATUS_V;
  if (!(diff & 0xff00))
    s_status |= STATUS_C;
  if ((int8_t)ah < 0)
    ah -= 6;
  return (ah << 4) | (al & 15);
}

void shutdown_emulated(void) {}

/* --- a2engine.h hooks. The generated engines have no options of their own and
   never stop early; they exist so the host can be written against one
   contract. --- */
a2_stop_reason_t engine_stop_reason(void) {
  return A2_STOP_CYCLES;
}
bool engine_parse_arg(const char *arg) {
  (void)arg;
  return false;
}
void engine_print_help(void) {
}
