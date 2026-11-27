#include <assert.h>

static void check_resolved(void) {
  for (size_t i = 0; i < sizeof(s_local_states) / sizeof(s_local_states[0]); ++i) {
    a2_local_match_t actual = a2_local_resolve(&s_local_units[i], &s_local_states[i], s_ram);
    a2_local_match_t expected = a2_local_reference_match(&s_local_units[i], s_ram);
    assert(actual.kind == expected.kind);
    assert(actual.kind != A2_LOCAL_MATCH || actual.body == expected.body);
    assert(!s_local_states[i].dirty);
  }
}

static void check_dirtied(uint16_t address) {
  const a2_local_index_entry_t *entry = a2_local_index_find(&s_local_index, address);
  assert(entry && entry->count);
  for (size_t i = 0; i < sizeof(s_local_states) / sizeof(s_local_states[0]); ++i) {
    bool dependent = false;
    for (size_t j = 0; j < entry->count; ++j)
      dependent |= s_local_index.dependents[entry->first + j] == i;
    assert(s_local_states[i].dirty == dependent);
  }
}
