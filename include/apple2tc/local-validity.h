/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#pragma once

#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
  uint16_t address;
  uint8_t expected;
  bool known;
} a2_local_constraint_t;

typedef struct {
  size_t body;
  const a2_local_constraint_t *constraints;
  size_t constraint_count;
  bool complete;
} a2_local_signature_t;

typedef struct {
  const a2_local_signature_t *signatures;
  size_t signature_count;
} a2_local_unit_t;

typedef enum {
  A2_LOCAL_MATCH,
  A2_LOCAL_NO_MATCH,
  A2_LOCAL_UNKNOWN,
  A2_LOCAL_AMBIGUOUS,
} a2_local_match_kind_t;

typedef struct {
  a2_local_match_kind_t kind;
  size_t body;
} a2_local_match_t;

typedef struct {
  uint16_t address;
  size_t first;
  size_t count;
} a2_local_index_entry_t;

typedef struct {
  const a2_local_index_entry_t *entries;
  size_t entry_count;
  const size_t *dependents;
  size_t dependent_count;
} a2_local_index_t;

static inline const a2_local_index_entry_t *a2_local_index_find(
    const a2_local_index_t *index, uint16_t address) {
  assert(index && (index->entries || !index->entry_count));
  size_t low = 0;
  size_t high = index->entry_count;
  while (low < high) {
    size_t middle = low + (high - low) / 2;
    if (index->entries[middle].address < address)
      low = middle + 1;
    else
      high = middle;
  }
  if (low == index->entry_count || index->entries[low].address != address)
    return NULL;
  return &index->entries[low];
}

static inline a2_local_match_t a2_local_reference_match(
    const a2_local_unit_t *unit, const uint8_t *ram) {
  assert(unit && ram && unit->signatures && unit->signature_count);
  bool found = false;
  bool unknown = false;
  bool ambiguous = false;
  size_t body = 0;
  for (size_t i = 0; i < unit->signature_count; ++i) {
    const a2_local_signature_t *signature = &unit->signatures[i];
    assert(signature->constraints || !signature->constraint_count);
    bool matches = true;
    bool incomplete = !signature->complete;
    for (size_t j = 0; j < signature->constraint_count; ++j) {
      const a2_local_constraint_t *constraint = &signature->constraints[j];
      if (!constraint->known || constraint->address >= 0xC000) {
        incomplete = true;
      } else if (ram[constraint->address] != constraint->expected) {
        matches = false;
        break;
      }
    }
    if (!matches)
      continue;
    if (incomplete) {
      unknown = true;
    } else if (!found) {
      found = true;
      body = signature->body;
    } else if (body != signature->body) {
      ambiguous = true;
    }
  }
  a2_local_match_t result = {A2_LOCAL_NO_MATCH, 0};
  if (ambiguous)
    result.kind = A2_LOCAL_AMBIGUOUS;
  else if (unknown)
    result.kind = A2_LOCAL_UNKNOWN;
  else if (found) {
    result.kind = A2_LOCAL_MATCH;
    result.body = body;
  }
  return result;
}

typedef struct {
  a2_local_match_t cached;
  bool dirty;
} a2_local_state_t;

#ifdef A2_LOCAL_TEST_COUNTERS
static size_t s_a2_local_full_resolutions;
static size_t s_a2_local_changed_writes;
static size_t s_a2_local_unit_updates;
#endif

static inline void a2_local_initialize(
    const a2_local_unit_t *units, size_t count, a2_local_state_t *states, const uint8_t *ram) {
  assert(ram && (units || !count) && (states || !count));
  for (size_t i = 0; i < count; ++i) {
#ifdef A2_LOCAL_TEST_COUNTERS
    ++s_a2_local_full_resolutions;
#endif
    states[i].cached = a2_local_reference_match(&units[i], ram);
    states[i].dirty = false;
  }
}

static inline a2_local_match_t a2_local_resolve(
    const a2_local_unit_t *unit, a2_local_state_t *state, const uint8_t *ram) {
  assert(unit && state && ram);
  if (state->dirty) {
#ifdef A2_LOCAL_TEST_COUNTERS
    ++s_a2_local_full_resolutions;
#endif
    state->cached = a2_local_reference_match(unit, ram);
    state->dirty = false;
  }
  return state->cached;
}

static inline void a2_local_track_write(
    const a2_local_index_t *index, a2_local_state_t *states, size_t state_count,
    uint16_t address, uint8_t old_value, uint8_t new_value) {
  assert(index && (states || !state_count));
  if (old_value == new_value)
    return;
#ifdef A2_LOCAL_TEST_COUNTERS
  ++s_a2_local_changed_writes;
#endif
  const a2_local_index_entry_t *entry = a2_local_index_find(index, address);
  if (!entry)
    return;
  assert(entry->first <= index->dependent_count &&
         entry->count <= index->dependent_count - entry->first);
  for (size_t i = 0; i < entry->count; ++i) {
    size_t unit = index->dependents[entry->first + i];
    assert(unit < state_count);
#ifdef A2_LOCAL_TEST_COUNTERS
    ++s_a2_local_unit_updates;
#endif
    states[unit].dirty = true;
  }
}
