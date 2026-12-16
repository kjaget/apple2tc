/*
 * Copyright (c) Tzvetan Mikov.
 *
 * This source code is licensed under the MIT license found in the
 * LICENSE file in the root directory of this source tree.
 */

/// \file
/// Saving and loading the whole machine: the `.a2st` state file written by
/// `--save-state` and `a2host_save_state()`, read by `--restore` and
/// `a2host_load_state()`.
///
/// ### File layout
///
///     bytes 0-7   "A2STATE1"
///     then sections, to the end of the file:
///       4 bytes   tag, ASCII
///       4 bytes   payload length, unsigned 32-bit little-endian
///       payload
///
/// A reader skips tags it does not know. Sections, in the order written:
///
///   INFO  text, `key value` lines each ending in LF: `frames N`, `cycles N`
///         (64-bit, decimal), `pc XXXX`, `lc_read_rom 0|1`, `lc_bank 1|2`,
///         `lc_write 0|1`. Informational; nothing is read back from it.
///   RAM   65,536 bytes, as a .ram snapshot (the CPU's view). On load only
///         $0000-$BFFF is used; $C000-$FFFF is rebuilt from LC and IO.
///   LC    16,384 bytes, as a .lc snapshot: bank 1 ($D000), bank 2 ($D000),
///         then the high half ($E000-$FFFF).
///   PROB  text, `name value` lines (decimal), one per probe counter in
///         declaration order. Empty without a probe script.
///   CPU   The engine's own payload (engine_save_state()). The interpreter
///         writes 15 bytes, little-endian: pc u16; a, x, y, status, sp u8
///         each; the low 32 bits of its cycle counter u32; the adapter's
///         cycle debt i32.
///   IO    The host IO state, little-endian, in this order: keyboard latch u8,
///         strobe u8, keys[32] u8, keys_head u32, keys_count u32, vid_control
///         u8, page_flips u32, clock u64 (cycles since power-on), clock_last
///         u32, paddle[4] u8, buttons u8, expiry[4] u64, disk2_rom_override u8,
///         disk2_rom_present u8, then the language card switches: read_rom u8,
///         bank u8 (1 or 2), write_protect u8, prewrite u8, switch_accesses
///         u64, mapping_changes u64, and prev_io_addr u16.
///   DSK1, DSK2
///         One per drive: hash u32 (FNV-1a of the .dsk file in the drive, 0
///         with no disk), mounted u8, alternate u8 (the --diskN-alt= image was
///         in the drive), write_protected u8, skip u8, current_track i32,
///         position u32, field i32; then the controller, which is the same in
///         both: data_register u8, q6 u8, q7 u8, motor_on u8, motor_off_cycle
///         u64, last_nibble_cycle u32, selected_drive i32, phases u8,
///         phase_position i32, rot_phase u32; then nib_len u32 and nib_len
///         bytes of nibble data (all 35 tracks of 6656 bytes, 0 with no disk).
///   HOST  version u32 (1), then last_drain_cycles u32: the cycle count at the
///         last delivery of --key-file keys.
///
/// Pointers (nibble data, callbacks) are never stored as addresses. The sound
/// state and the access map are not saved.

#include "apple2tc/a2engine.h"
#include "apple2tc/a2host_api.h"
#include "apple2tc/a2io.h"
#include "apple2tc/probe.h"

#include "state_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
  NIB_TRACKS = 35,
  NIB_TRACK_SIZE = 6656,
  NIB_SIZE = NIB_TRACKS * NIB_TRACK_SIZE,
  HOST_VERSION = 1,
};

static const char kMagic[8] = {'A', '2', 'S', 'T', 'A', 'T', 'E', '1'};

static char s_err[512];

static const char *fail(const char *fmt, const char *arg) {
  snprintf(s_err, sizeof s_err, fmt, arg ? arg : "");
  return s_err;
}

/* --- Byte buffers --------------------------------------------------------- */

typedef struct {
  uint8_t *data;
  size_t len, cap;
  bool oom;
} buf_t;

static void buf_put(buf_t *b, const void *p, size_t n) {
  if (b->oom)
    return;
  if (b->len + n > b->cap) {
    size_t cap = b->cap ? b->cap : 4096;
    while (cap < b->len + n)
      cap *= 2;
    uint8_t *d = (uint8_t *)realloc(b->data, cap);
    if (!d) {
      b->oom = true;
      return;
    }
    b->data = d;
    b->cap = cap;
  }
  memcpy(b->data + b->len, p, n);
  b->len += n;
}

static void put_u8(buf_t *b, unsigned v) {
  uint8_t x = (uint8_t)v;
  buf_put(b, &x, 1);
}

static void put_le(buf_t *b, uint64_t v, unsigned bytes) {
  uint8_t x[8];
  for (unsigned i = 0; i < bytes; ++i)
    x[i] = (uint8_t)(v >> (8 * i));
  buf_put(b, x, bytes);
}

static void put_section(buf_t *out, const char *tag, const buf_t *payload) {
  buf_put(out, tag, 4);
  put_le(out, payload->len, 4);
  buf_put(out, payload->data, payload->len);
}

typedef struct {
  const uint8_t *p;
  size_t left;
  bool bad;
} reader_t;

static uint64_t get_le(reader_t *r, unsigned bytes) {
  if (r->left < bytes) {
    r->bad = true;
    r->left = 0;
    return 0;
  }
  uint64_t v = 0;
  for (unsigned i = 0; i < bytes; ++i)
    v |= (uint64_t)r->p[i] << (8 * i);
  r->p += bytes;
  r->left -= bytes;
  return v;
}

static const uint8_t *get_bytes(reader_t *r, size_t n) {
  if (r->left < n) {
    r->bad = true;
    r->left = 0;
    return NULL;
  }
  const uint8_t *p = r->p;
  r->p += n;
  r->left -= n;
  return p;
}

static uint32_t fnv1a(const uint8_t *p, size_t n) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < n; ++i) {
    h ^= p[i];
    h *= 16777619u;
  }
  return h;
}

/// The FNV-1a hash of a whole file; false if it cannot be read.
static bool hash_file(const char *path, uint32_t *hash) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return false;
  uint32_t h = 2166136261u;
  uint8_t chunk[4096];
  size_t n;
  while ((n = fread(chunk, 1, sizeof chunk, f)) > 0) {
    for (size_t i = 0; i < n; ++i) {
      h ^= chunk[i];
      h *= 16777619u;
    }
  }
  fclose(f);
  *hash = h;
  return true;
}

/* --- Saving --------------------------------------------------------------- */

static void put_text(buf_t *b, const char *fmt, ...) __attribute__((format(printf, 2, 3)));
#include <stdarg.h>
static void put_text(buf_t *b, const char *fmt, ...) {
  char line[256];
  va_list ap;
  va_start(ap, fmt);
  int n = vsnprintf(line, sizeof line, fmt, ap);
  va_end(ap);
  if (n > 0)
    buf_put(b, line, (size_t)n < sizeof line ? (size_t)n : sizeof line - 1);
}

static void save_io(buf_t *b, const a2_iostate_t *io) {
  const a2_language_card_t *lc = &io->language_card;
  put_u8(b, io->latch);
  put_u8(b, io->strobe);
  buf_put(b, io->keys, A2_KBD_QUEUE_SIZE);
  put_le(b, io->keys_head, 4);
  put_le(b, io->keys_count, 4);
  put_u8(b, io->vid_control);
  put_le(b, io->page_flips, 4);
  put_le(b, io->clock, 8);
  put_le(b, io->clock_last, 4);
  buf_put(b, io->gameport.paddle, 4);
  put_u8(b, io->gameport.buttons);
  for (unsigned i = 0; i < 4; ++i)
    put_le(b, io->gameport.expiry[i], 8);
  put_u8(b, io->disk2_rom_override);
  put_u8(b, io->disk2_rom_present);
  put_u8(b, lc->banked_memory_read_rom);
  put_u8(b, lc->banked_memory_ram_select == A2_LC_RAM1 ? 1 : 2);
  put_u8(b, lc->banked_memory_write_protect);
  put_u8(b, lc->prewrite);
  put_le(b, lc->switch_accesses, 8);
  put_le(b, lc->mapping_changes, 8);
  put_le(b, io->prev_io_addr, 2);
}

static const char *save_disk(buf_t *b, const a2_iostate_t *io, int drive) {
  const a2_disk2_t *d = &io->disk2;
  const a2_disk2_drive_t *dr = &d->drive[drive];
  uint32_t hash = 0;
  if (dr->mounted) {
    const char *path = a2host_state_disk_mounted_path(drive);
    if (!path || !hash_file(path, &hash))
      return fail("cannot read the image in drive %s to hash it", drive ? "2" : "1");
  }
  put_le(b, hash, 4);
  put_u8(b, dr->mounted);
  put_u8(b, a2host_state_disk_alternate_active(drive));
  put_u8(b, dr->write_protected);
  put_u8(b, dr->skip);
  put_le(b, (uint32_t)dr->current_track, 4);
  put_le(b, dr->position, 4);
  put_le(b, (uint32_t)dr->field, 4);
  put_u8(b, d->data_register);
  put_u8(b, d->q6);
  put_u8(b, d->q7);
  put_u8(b, d->motor_on);
  put_le(b, d->motor_off_cycle, 8);
  put_le(b, d->last_nibble_cycle, 4);
  put_le(b, (uint32_t)d->selected_drive, 4);
  put_u8(b, d->phases);
  put_le(b, (uint32_t)d->phase_position, 4);
  put_le(b, d->rot_phase, 4);
  if (dr->mounted && dr->nib_data) {
    put_le(b, NIB_SIZE, 4);
    buf_put(b, dr->nib_data, NIB_SIZE);
  } else {
    put_le(b, 0, 4);
  }
  return NULL;
}

const char *a2host_save_state(const char *path) {
  if (a2host_state_keys_held())
    return fail("a key held back by --record-keys is still pending", NULL);

  uint8_t *cpu = NULL;
  size_t cpu_len = 0;
  const char *err = engine_save_state(&cpu, &cpu_len);
  if (err)
    return fail("%s", err);

  a2_iostate_t *io = a2host_io();
  // Make the extended clock current, as the frame loop does at the end of a frame.
  a2_io_tick(io, get_cycles());

  buf_t out = {0}, sec = {0};
  buf_put(&out, kMagic, 8);

  put_text(
      &sec, "frames %u\ncycles %llu\npc %04X\n", a2host_frame_no(),
      (unsigned long long)io->clock, get_regs().pc);
  const a2_lc_mapping_t m = a2_language_card_mapping(&io->language_card);
  put_text(&sec, "lc_read_rom %d\nlc_bank %d\nlc_write %d\n", (int)m.read_rom, (int)m.bank + 1,
           (int)m.write_enabled);
  put_section(&out, "INFO", &sec);

  sec.len = 0;
  buf_put(&sec, get_ram(), 0x10000);
  put_section(&out, "RAM ", &sec);

  sec.len = 0;
  buf_put(&sec, io->language_card.bank1_ram, 0x1000);
  buf_put(&sec, io->language_card.bank2_ram, 0x1000);
  buf_put(&sec, io->language_card.high_ram, 0x2000);
  put_section(&out, "LC  ", &sec);

  sec.len = 0;
  for (unsigned i = 0; i < probe_counter_count(); ++i)
    put_text(&sec, "%s %u\n", probe_counter_name(i), (unsigned)probe_counter_get(i));
  put_section(&out, "PROB", &sec);

  sec.len = 0;
  buf_put(&sec, cpu, cpu_len);
  free(cpu);
  put_section(&out, "CPU ", &sec);

  sec.len = 0;
  save_io(&sec, io);
  put_section(&out, "IO  ", &sec);

  for (int drive = 0; drive < 2; ++drive) {
    sec.len = 0;
    err = save_disk(&sec, io, drive);
    if (err) {
      free(out.data);
      free(sec.data);
      return err;
    }
    put_section(&out, drive ? "DSK2" : "DSK1", &sec);
  }

  sec.len = 0;
  put_le(&sec, HOST_VERSION, 4);
  put_le(&sec, a2host_state_last_drain_cycles(), 4);
  put_section(&out, "HOST", &sec);

  free(sec.data);
  if (out.oom) {
    free(out.data);
    return fail("out of memory", NULL);
  }
  FILE *f = fopen(path, "wb");
  if (!f) {
    free(out.data);
    return fail("cannot open \"%s\" for writing", path);
  }
  bool ok = fwrite(out.data, 1, out.len, f) == out.len;
  ok = (fclose(f) == 0) && ok;
  free(out.data);
  return ok ? NULL : fail("cannot write \"%s\"", path);
}

/* --- Loading -------------------------------------------------------------- */

typedef struct {
  const uint8_t *p;
  size_t len;
  bool present;
} section_t;

enum { S_RAM, S_LC, S_PROB, S_CPU, S_IO, S_DSK1, S_DSK2, S_HOST, S_COUNT };
static const char *const kTags[S_COUNT] = {"RAM ", "LC  ", "PROB", "CPU ",
                                           "IO  ", "DSK1", "DSK2", "HOST"};

static uint8_t *read_whole(const char *path, size_t *len) {
  FILE *f = fopen(path, "rb");
  if (!f)
    return NULL;
  size_t cap = 1 << 20, n = 0;
  uint8_t *d = (uint8_t *)malloc(cap);
  size_t got;
  while (d && (got = fread(d + n, 1, cap - n, f)) > 0) {
    n += got;
    if (n == cap) {
      cap *= 2;
      d = (uint8_t *)realloc(d, cap);
    }
  }
  fclose(f);
  *len = n;
  return d;
}

/// The values of one drive's section, parsed and not yet applied.
typedef struct {
  uint32_t hash;
  uint8_t mounted, alternate, write_protected, skip;
  int32_t current_track;
  uint32_t position;
  int32_t field;
  uint8_t data_register, q6, q7, motor_on;
  uint64_t motor_off_cycle;
  uint32_t last_nibble_cycle;
  int32_t selected_drive;
  uint8_t phases;
  int32_t phase_position;
  uint32_t rot_phase;
  uint32_t nib_len;
  const uint8_t *nib;
} disk_state_t;

static bool parse_disk(section_t s, disk_state_t *d) {
  reader_t r = {s.p, s.len, false};
  d->hash = (uint32_t)get_le(&r, 4);
  d->mounted = (uint8_t)get_le(&r, 1);
  d->alternate = (uint8_t)get_le(&r, 1);
  d->write_protected = (uint8_t)get_le(&r, 1);
  d->skip = (uint8_t)get_le(&r, 1);
  d->current_track = (int32_t)get_le(&r, 4);
  d->position = (uint32_t)get_le(&r, 4);
  d->field = (int32_t)get_le(&r, 4);
  d->data_register = (uint8_t)get_le(&r, 1);
  d->q6 = (uint8_t)get_le(&r, 1);
  d->q7 = (uint8_t)get_le(&r, 1);
  d->motor_on = (uint8_t)get_le(&r, 1);
  d->motor_off_cycle = get_le(&r, 8);
  d->last_nibble_cycle = (uint32_t)get_le(&r, 4);
  d->selected_drive = (int32_t)get_le(&r, 4);
  d->phases = (uint8_t)get_le(&r, 1);
  d->phase_position = (int32_t)get_le(&r, 4);
  d->rot_phase = (uint32_t)get_le(&r, 4);
  d->nib_len = (uint32_t)get_le(&r, 4);
  d->nib = get_bytes(&r, d->nib_len);
  if (r.bad || d->nib_len != (d->mounted ? NIB_SIZE : 0))
    return false;
  return d->current_track >= 0 && d->current_track < NIB_TRACKS &&
      d->position < NIB_TRACK_SIZE && (d->selected_drive == 0 || d->selected_drive == 1);
}

/// What the drive of the current run holds must be what the state's drive held.
static const char *check_disk(int drive, const disk_state_t *d, const a2_iostate_t *io) {
  const char *num = drive ? "2" : "1";
  const bool mounted = io->disk2.drive[drive].mounted;
  if (!d->mounted) {
    if (mounted)
      return fail("the state has no disk in drive %s, but one is mounted", num);
    return NULL;
  }
  if (!mounted)
    return fail("the state has a disk in drive %s, but none is mounted", num);
  const char *path = a2host_state_disk_path(drive, d->alternate != 0);
  uint32_t hash = 0;
  if (!path || !hash_file(path, &hash))
    return fail("the image of drive %s that the state used is not available", num);
  if (hash != d->hash)
    return fail("the disk image of drive %s differs from the one the state was saved with", num);
  return NULL;
}

const char *a2host_load_state(const char *path) {
  size_t len = 0;
  uint8_t *file = read_whole(path, &len);
  if (!file)
    return fail("cannot read \"%s\"", path);

  const char *err = NULL;
  section_t sec[S_COUNT];
  memset(sec, 0, sizeof sec);
  disk_state_t disks[2];
  memset(disks, 0, sizeof disks);
  a2_iostate_t *io = a2host_io();
  reader_t io_r = {NULL, 0, false};

  if (len < 8 || memcmp(file, kMagic, 8) != 0) {
    err = fail("\"%s\" is not a state file (bad magic)", path);
    goto done;
  }
  reader_t r = {file + 8, len - 8, false};
  while (r.left) {
    const uint8_t *tag = get_bytes(&r, 4);
    uint32_t n = (uint32_t)get_le(&r, 4);
    const uint8_t *payload = get_bytes(&r, n);
    if (r.bad) {
      err = fail("\"%s\" is truncated", path);
      goto done;
    }
    for (int i = 0; i < S_COUNT; ++i) {
      if (memcmp(tag, kTags[i], 4) == 0 && !sec[i].present)
        sec[i] = (section_t){payload, n, true};
    }
  }
  for (int i = 0; i < S_COUNT; ++i) {
    // PROB may be empty; nothing else is optional.
    if (!sec[i].present) {
      err = fail("the state has no %s section", kTags[i]);
      goto done;
    }
  }
  if (sec[S_RAM].len != 0x10000 || sec[S_LC].len != 0x4000) {
    err = fail("the RAM or LC section has the wrong size", NULL);
    goto done;
  }
  if (!parse_disk(sec[S_DSK1], &disks[0]) || !parse_disk(sec[S_DSK2], &disks[1])) {
    err = fail("a disk section is malformed", NULL);
    goto done;
  }
  for (int d = 0; d < 2 && !err; ++d)
    err = check_disk(d, &disks[d], io);
  if (err)
    goto done;

  // The host state, parsed before anything changes.
  reader_t hr = {sec[S_HOST].p, sec[S_HOST].len, false};
  if (get_le(&hr, 4) != HOST_VERSION) {
    err = fail("the HOST section has an unknown version", NULL);
    goto done;
  }
  const unsigned last_drain = (unsigned)get_le(&hr, 4);
  if (hr.bad) {
    err = fail("the HOST section is truncated", NULL);
    goto done;
  }

  // The IO section, into a copy: a2_iostate_t holds pointers that stay.
  a2_iostate_t nio = *io;
  io_r = (reader_t){sec[S_IO].p, sec[S_IO].len, false};
  reader_t *q = &io_r;
  a2_language_card_t *lc = &nio.language_card;
  nio.latch = (uint8_t)get_le(q, 1);
  nio.strobe = get_le(q, 1) != 0;
  const uint8_t *keys = get_bytes(q, A2_KBD_QUEUE_SIZE);
  if (keys)
    memcpy(nio.keys, keys, A2_KBD_QUEUE_SIZE);
  nio.keys_head = (unsigned)get_le(q, 4);
  nio.keys_count = (unsigned)get_le(q, 4);
  nio.vid_control = (uint8_t)get_le(q, 1);
  nio.page_flips = (unsigned)get_le(q, 4);
  nio.clock = get_le(q, 8);
  nio.clock_last = (unsigned)get_le(q, 4);
  for (unsigned i = 0; i < 4; ++i)
    nio.gameport.paddle[i] = (uint8_t)get_le(q, 1);
  nio.gameport.buttons = (uint8_t)get_le(q, 1);
  for (unsigned i = 0; i < 4; ++i)
    nio.gameport.expiry[i] = get_le(q, 8);
  nio.disk2_rom_override = get_le(q, 1) != 0;
  nio.disk2_rom_present = get_le(q, 1) != 0;
  lc->banked_memory_read_rom = get_le(q, 1) != 0;
  const unsigned bank = (unsigned)get_le(q, 1);
  lc->banked_memory_ram_select = bank == 1 ? A2_LC_RAM1 : A2_LC_RAM2;
  lc->banked_memory_write_protect = get_le(q, 1) != 0;
  lc->prewrite = get_le(q, 1) != 0;
  lc->switch_accesses = get_le(q, 8);
  lc->mapping_changes = get_le(q, 8);
  nio.prev_io_addr = (uint16_t)get_le(q, 2);
  if (q->bad || (bank != 1 && bank != 2) || nio.keys_head >= A2_KBD_QUEUE_SIZE ||
      nio.keys_count > A2_KBD_QUEUE_SIZE) {
    err = fail("the IO section is malformed", NULL);
    goto done;
  }

  // The engine validates before it changes anything.
  err = engine_load_state(sec[S_CPU].p, sec[S_CPU].len);
  if (err) {
    err = fail("%s", err);
    goto done;
  }

  // From here on nothing fails. Memory first.
  for (unsigned a = 0; a < 0xC000; ++a)
    ram_poke((uint16_t)a, sec[S_RAM].p[a]);
  memcpy(lc->bank1_ram, sec[S_LC].p, 0x1000);
  memcpy(lc->bank2_ram, sec[S_LC].p + 0x1000, 0x1000);
  memcpy(lc->high_ram, sec[S_LC].p + 0x2000, 0x2000);
  lc->visible_memory_dirty = true;

  // Disks. Mounting the alternate image replaces the nibble data, which the
  // state's own then overwrites.
  for (int d = 0; d < 2; ++d) {
    const disk_state_t *ds = &disks[d];
    a2_disk2_drive_t *dr = &nio.disk2.drive[d];
    if (ds->mounted) {
      if (ds->alternate != a2host_state_disk_alternate_active(d))
        a2host_state_mount(d, ds->alternate != 0);
      // Mounting reached the live state, not the copy.
      dr->nib_data = io->disk2.drive[d].nib_data;
      memcpy(dr->nib_data, ds->nib, NIB_SIZE);
    }
    dr->write_protected = ds->write_protected != 0;
    dr->skip = ds->skip != 0;
    dr->current_track = ds->current_track;
    dr->position = ds->position;
    dr->field = ds->field;
  }
  const disk_state_t *c = &disks[0];
  nio.disk2.data_register = c->data_register;
  nio.disk2.q6 = c->q6 != 0;
  nio.disk2.q7 = c->q7 != 0;
  nio.disk2.motor_on = c->motor_on != 0;
  nio.disk2.motor_off_cycle = c->motor_off_cycle;
  nio.disk2.last_nibble_cycle = c->last_nibble_cycle;
  nio.disk2.selected_drive = c->selected_drive;
  nio.disk2.phases = c->phases;
  nio.disk2.phase_position = c->phase_position;
  nio.disk2.rot_phase = c->rot_phase;
  *io = nio;

  // Probe counters: those the script declares and the file has.
  for (unsigned i = 0; i < probe_counter_count(); ++i) {
    const char *name = probe_counter_name(i);
    const size_t nlen = strlen(name);
    bool found = false;
    const char *p = (const char *)sec[S_PROB].p;
    const char *end = p + sec[S_PROB].len;
    while (p < end) {
      const char *eol = memchr(p, '\n', (size_t)(end - p));
      if (!eol)
        eol = end;
      if ((size_t)(eol - p) > nlen + 1 && memcmp(p, name, nlen) == 0 && p[nlen] == ' ') {
        probe_counter_set(i, (uint32_t)strtoul(p + nlen + 1, NULL, 10));
        found = true;
        break;
      }
      p = eol + 1;
    }
    if (!found)
      fprintf(stderr, "restore: the state has no value for probe counter %s; it keeps its initial value\n", name);
  }

  a2host_state_resume(last_drain);
done:
  free(file);
  return err;
}
