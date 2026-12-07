/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

#define A2_LOCAL_TEST_COUNTERS 1
#include "apple2tc/local-validity.h"

#include <stdio.h>
#include <stdlib.h>

static void check(bool condition, const char *message) {
  if (!condition) {
    fprintf(stderr, "FAIL: %s\n", message);
    exit(1);
  }
}

static void check_cached(const a2_local_unit_t *unit, a2_local_state_t *state, const uint8_t *ram,
                         a2_local_match_kind_t kind, size_t expected_resolutions) {
  for (unsigned i = 0; i < 1000; ++i)
    check(a2_local_resolve(unit, state, ram).kind == kind, "cached result remains stable");
  check(s_a2_local_full_resolutions == expected_resolutions,
        "unchanged entries do not repeat full resolution");
}

int main(void) {
  uint8_t ram[0x10000] = {0};
  a2_local_constraint_t bytes[] = {{0x300, 0xa9, true}, {0x301, 0x11, true}};
  a2_local_signature_t signatures[] = {{7, bytes, 2, true}};
  a2_local_unit_t unit = {signatures, 1};
  ram[0x300] = 0xa9;
  ram[0x301] = 0x11;
  a2_local_match_t result = a2_local_reference_match(&unit, ram);
  check(result.kind == A2_LOCAL_MATCH && result.body == 7, "initial full signature matches");
  ram[0x301] = 0x22;
  check(a2_local_reference_match(&unit, ram).kind == A2_LOCAL_NO_MATCH,
        "changed static operand rejects the body");
  ram[0x301] = 0x11;
  check(a2_local_reference_match(&unit, ram).kind == A2_LOCAL_MATCH,
        "restored bytes match again");
  bytes[1].known = false;
  check(a2_local_reference_match(&unit, ram).kind == A2_LOCAL_UNKNOWN,
        "unknown expected byte remains unknown");
  ram[0x300] = 0xa2;
  check(a2_local_reference_match(&unit, ram).kind == A2_LOCAL_NO_MATCH,
        "a known mismatch rejects an otherwise incomplete signature");
  ram[0x300] = 0xa9;
  bytes[1].known = true;
  bytes[1].address = 0xc600;
  check(a2_local_reference_match(&unit, ram).kind == A2_LOCAL_UNKNOWN,
        "unmodeled upper mapping is not read as RAM");

  a2_local_constraint_t shared[] = {{0x300, 0xa9, true}};
  a2_local_signature_t alternatives[] = {
      {1, shared, 1, true}, {2, shared, 1, false}, {3, shared, 1, true}};
  unit = (a2_local_unit_t){alternatives, 2};
  check(a2_local_reference_match(&unit, ram).kind == A2_LOCAL_UNKNOWN,
        "a compatible incomplete alternative prevents a proven match");
  unit.signature_count = 3;
  check(a2_local_reference_match(&unit, ram).kind == A2_LOCAL_AMBIGUOUS,
        "two complete matches to different bodies are ambiguous");
  alternatives[2].body = 1;
  alternatives[1].complete = true;
  alternatives[1].body = 1;
  check(a2_local_reference_match(&unit, ram).kind == A2_LOCAL_MATCH,
        "multiple signatures for the same body are not ambiguous");

  a2_local_state_t state;
  a2_local_initialize(&unit, 1, &state, ram);
  result = a2_local_resolve(&unit, &state, ram);
  check(!state.dirty && result.kind == A2_LOCAL_MATCH && result.body == 1,
        "shadow initialization resolves the actual RAM");
  ram[0x300] = 0xff;
  a2_local_initialize(&unit, 1, &state, ram);
  check(!state.dirty && state.cached.kind == A2_LOCAL_NO_MATCH &&
            state.cached.kind == a2_local_reference_match(&unit, ram).kind,
        "reset memory replaces the previous shadow result");
  ram[0x300] = 0xa9;
  alternatives[0].complete = false;
  a2_local_initialize(&unit, 1, &state, ram);
  check(!state.dirty && state.cached.kind == A2_LOCAL_UNKNOWN &&
            state.cached.kind == a2_local_reference_match(&unit, ram).kind,
        "reload initializes unknown results from actual RAM");

  const a2_local_constraint_t a[] = {{0x300, 0xa9, true}, {0x301, 0x11, true}};
  const a2_local_constraint_t b[] = {{0x300, 0xa2, true}, {0x301, 0x22, true}};
  const a2_local_constraint_t u[] = {{0x300, 0xee, true}, {0x301, 0, false}};
  const a2_local_signature_t variants[] = {
      {1, a, 2, true}, {2, b, 2, true}, {3, b, 2, true}, {4, u, 2, false}};
  const a2_local_unit_t cached_unit = {variants, 4};
  const a2_local_index_entry_t entries[] = {{0x300, 0, 1}, {0x301, 1, 1}};
  const size_t dependents[] = {0, 0};
  const a2_local_index_t index = {entries, 2, dependents, 2};
  ram[0x300] = 0xa9;
  ram[0x301] = 0x11;
  a2_local_initialize(&cached_unit, 1, &state, ram);
  size_t count = s_a2_local_full_resolutions;
  check_cached(&cached_unit, &state, ram, A2_LOCAL_MATCH, count);
  a2_local_track_write(&index, &state, 1, 0x300, 0xa9, 0xa9);
  a2_local_track_write(&index, &state, 1, 0x302, 0, 1);
  check_cached(&cached_unit, &state, ram, A2_LOCAL_MATCH, count);

  ram[0x301] = 0x22;
  a2_local_track_write(&index, &state, 1, 0x301, 0x11, 0x22);
  check_cached(&cached_unit, &state, ram, A2_LOCAL_NO_MATCH, ++count);
  ram[0x300] = 0xa2;
  a2_local_track_write(&index, &state, 1, 0x300, 0xa9, 0xa2);
  check_cached(&cached_unit, &state, ram, A2_LOCAL_AMBIGUOUS, ++count);
  ram[0x300] = 0xee;
  a2_local_track_write(&index, &state, 1, 0x300, 0xa2, 0xee);
  check_cached(&cached_unit, &state, ram, A2_LOCAL_UNKNOWN, ++count);
  ram[0x300] = 0xa9;
  ram[0x301] = 0x11;
  a2_local_track_write(&index, &state, 1, 0x300, 0xee, 0xa9);
  a2_local_track_write(&index, &state, 1, 0x301, 0x22, 0x11);
  check_cached(&cached_unit, &state, ram, A2_LOCAL_MATCH, ++count);

  const a2_local_constraint_t unaffected_bytes[] = {{0x400, 0x60, true}};
  const a2_local_signature_t alternatives2[] = {{1, a, 2, true}, {2, b, 2, true}};
  const a2_local_signature_t unaffected_sig[] = {{3, unaffected_bytes, 1, true}};
  const a2_local_unit_t units[] = {{alternatives2, 2}, {unaffected_sig, 1}};
  const a2_local_index_entry_t entries2[] = {
      {0x300, 0, 1}, {0x301, 1, 1}, {0x400, 2, 1}};
  const size_t dependents2[] = {0, 0, 1};
  const a2_local_index_t index2 = {entries2, 3, dependents2, 3};
  a2_local_state_t states[2];
  ram[0x400] = 0x60;
  a2_local_initialize(units, 2, states, ram);
  count = s_a2_local_full_resolutions;
  ram[0x300] = 0xa2;
  a2_local_track_write(&index2, states, 2, 0x300, 0xa9, 0xa2);
  check(ram[0x300] == b[0].expected && ram[0x301] != b[1].expected,
        "key selects the new body while a non-key byte is still old");
  check_cached(&units[0], &states[0], ram, A2_LOCAL_NO_MATCH, ++count);
  check(a2_local_reference_match(&units[0], ram).kind == A2_LOCAL_NO_MATCH,
        "reference matcher rejects the mixed signature");
  check_cached(&units[1], &states[1], ram, A2_LOCAL_MATCH, count);
  ram[0x301] = 0x22;
  a2_local_track_write(&index2, states, 2, 0x301, 0x11, 0x22);
  check_cached(&units[0], &states[0], ram, A2_LOCAL_MATCH, ++count);
  result = a2_local_reference_match(&units[0], ram);
  check(result.kind == A2_LOCAL_MATCH && result.body == 2 && states[0].cached.body == 2,
        "completed signature selects the new body");
  ram[0x300] = 0xa9;
  ram[0x301] = 0x11;
  a2_local_track_write(&index2, states, 2, 0x300, 0xa2, 0xa9);
  a2_local_track_write(&index2, states, 2, 0x301, 0x22, 0x11);
  check_cached(&units[0], &states[0], ram, A2_LOCAL_MATCH, ++count);
  result = a2_local_reference_match(&units[0], ram);
  check(result.kind == A2_LOCAL_MATCH && result.body == 1 && states[0].cached.body == 1,
        "restored signature selects the original body");

  const a2_local_constraint_t sparse_fixed[] = {{0x300, 0xa9, true},
                                                 {0x301, 0x11, true}};
  const a2_local_constraint_t sparse_replacement[] = {{0x300, 0xa2, true},
                                                       {0x301, 0x22, true}};
  const a2_local_constraint_t sparse_unknown[] = {{0x300, 0xa3, true},
                                                   {0x301, 0, false}};
  const a2_local_constraint_t sparse_ignored[] = {{0x300, 0xa4, true},
                                                   {0x301, 0, false, true}};
  const a2_local_option_t sparse_options[] = {
      {1, NULL, 0, true}, {2, sparse_replacement, 2, true}, {4, sparse_unknown, 2, true},
      {5, sparse_ignored, 2, true}};
  const a2_local_view_t sparse_views[] = {{sparse_fixed, 2, sparse_options, 4}};
  const a2_local_sparse_unit_t sparse_unit = {sparse_views, 1};
  const a2_local_constraint_t dense_unknown[] = {{0x300, 0xa3, true},
                                                  {0x301, 0, false}};
  const a2_local_signature_t dense_options[] = {
      {1, sparse_fixed, 2, true}, {2, sparse_replacement, 2, true},
      {4, dense_unknown, 2, true}};
  const a2_local_unit_t dense_unit = {dense_options, 3};
  ram[0x300] = 0xa9;
  ram[0x301] = 0x11;
  result = a2_local_sparse_reference_match(&sparse_unit, ram);
  check(result.kind == A2_LOCAL_MATCH && result.body == 1 &&
            result.kind == a2_local_reference_match(&dense_unit, ram).kind,
        "sparse fixed option matches its dense reference");
  ram[0x300] = 0xa2;
  ram[0x301] = 0x11;
  check(a2_local_sparse_reference_match(&sparse_unit, ram).kind == A2_LOCAL_NO_MATCH,
        "partially installed sparse changes do not match");
  ram[0x300] = 0xa3;
  ram[0x301] = 0x22;
  check(a2_local_sparse_reference_match(&sparse_unit, ram).kind == A2_LOCAL_UNKNOWN,
        "an unknown sparse override remains unknown");
  check(a2_local_sparse_reference_match(&sparse_unit, ram).kind ==
            a2_local_reference_match(&dense_unit, ram).kind,
        "an unknown sparse override remains unknown like the dense reference");
  ram[0x300] = 0xa4;
  ram[0x301] = 0x5a;
  result = a2_local_sparse_reference_match(&sparse_unit, ram);
  check(result.kind == A2_LOCAL_MATCH && result.body == 5,
        "an explicitly ignored suffix byte does not invalidate a shorter layout");
  const a2_local_option_t ambiguous_options[] = {
      {1, NULL, 0, true}, {5, NULL, 0, true}};
  const a2_local_view_t ambiguous_views[] = {{sparse_fixed, 2, ambiguous_options, 2}};
  const a2_local_sparse_unit_t ambiguous_unit = {ambiguous_views, 1};
  ram[0x300] = 0xa9;
  ram[0x301] = 0x11;
  check(a2_local_sparse_reference_match(&ambiguous_unit, ram).kind == A2_LOCAL_AMBIGUOUS,
        "different sparse bodies matching one view remain ambiguous");
  a2_local_sparse_initialize(&sparse_unit, 1, &state, ram);
  check(!state.dirty && state.cached.kind == A2_LOCAL_MATCH && state.cached.body == 1,
        "sparse initialization resolves the current RAM");
  const a2_local_index_entry_t sparse_entries[] = {{0x300, 0, 1}, {0x301, 1, 1}};
  const size_t sparse_dependents[] = {0, 0};
  const a2_local_index_t sparse_index = {sparse_entries, 2, sparse_dependents, 2};
  ram[0x300] = 0xa2;
  ram[0x301] = 0x22;
  a2_local_track_write(&sparse_index, &state, 1, 0x300, 0xa9, 0xa2);
  a2_local_track_write(&sparse_index, &state, 1, 0x301, 0x11, 0x22);
  result = a2_local_sparse_resolve(&sparse_unit, &state, ram);
  check(!state.dirty && result.kind == A2_LOCAL_MATCH && result.body == 2,
        "sparse resolution selects a fully installed option after tracked writes");
  puts("Local validity reference checks passed");
  return 0;
}
