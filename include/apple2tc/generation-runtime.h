/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

/// \file
/// Run-time half of generation output (variant selection and the language-card
/// store lookup), shared by the Simple C runtime (system-inc.h) and the IR-C
/// runtime (system2.h).
///
/// Only static inline functions. Include it after `s_ram` and `ram_peek()` are
/// declared: select_variant() reads `s_ram`, select_variant_upper() calls
/// ram_peek().

#pragma once

#include "apple2tc/a2host.h"
#include "apple2tc/a2io.h"

#include <stdint.h>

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
