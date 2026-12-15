# EOS: what the loader does, from the disk logs

Status: P1 (T9), 2026-12-14. Written from the `eos` recording (500,000 frames)
and the load map in this knowledge base. The other recordings were run and
located (see the report lines in `loads.tsv`'s commit), but the stages below
are read from `eos` alone.

Each claim is marked **measured** (from the disk log, the snapshots, the
image or the key file) or **inferred** (my reading of measured data). No
loader code was found or disassembled in this phase. `labels.tsv` has no
rows, and no sector has class `loader` or `rwts`.

## 1. Stages in order (measured, `eos`)

Bursts use the gap of 60 frames that `loadmap.py bursts` uses. "Located" is
the count of that burst's events with a RAM location, and the range is the
RAM it landed in.

| Burst | Frames | Disk and tracks read | Events | Located (bank and range) | PC at burst end |
| --- | --- | --- | --- | --- | --- |
| B1 | 9 | d1, T00 (one event, logical `0A`) | 1 | none | `FCAA` |
| B2 | 102-195 | d1, T00-02 | 117 | main `0800`-`BFFF` (44) | `A813` |
| B3 | 303-442 | d1, T07-10 | 170 | main `0800`-`95FF` (154) | `AB7E` |
| B4 | 653-908 | d1, T05-21 | 170 | main `2000`-`84FF` (71) | `94CE` |
| B5 | 2375-3390 | d1 (18 events), d2 T00-1E (1014) | 1032 | main `4200`-`74FF` (273), hi `E400`-`F5FF` (14) | `A98C` |
| B6 | 3696-3785 | d1 T00 (33), d3 T00 (29) | 62 | main `4200`-`4FFF` (22), hi `F500`-`F5FF` (6) | `0F94` |
| B7 | 4071-6945 | d3 T00-14 | 3498 | main `4200`-`67FF` (387), hi `E000`-`EFFF` (332) | `A8CC` |
| B8 | 9121-9303 | d3 T10-14 | 232 | hi `E000`-`EFFF` (116) | `954B` |
| B9 | 10133-10316 | d3 T11-14 | 234 | hi `E000`-`EFFF` (128) | `9F47` |
| B10 | 11693-11876 | d3 T11-13 | 236 | hi `E000`-`EFFF` (126) | `9E35` |
| B11 | 12031-12214 | d3 T10-13 | 234 | hi `E000`-`EFFF` (127) | `94D0` |
| B12 | 14449-14632 | d3 T10-15 | 230 | hi `E000`-`EFFF` (125) | `9568` |
| B13 | 14715-14744 | d3 T15-1B | 27 | hi `EF00`-`F6FF` (4) | `A000` |

The log has no disk events after frame 14744, up to frame 500,000 (measured).
The PC column is from the `.regs` file of the snapshot taken two frames after
the burst's last event, so it says where the program was, not what it was doing.

What the stages mean (inferred from the table):

1. **Boot ROM, frames 9-102.** The first data field entered is d1 T00 logical
   `0A` at frame 9, and nothing else is entered until frame 102. The first read
   of T00 logical `00` is at frame 113 (measured).
2. **Track 0 read, B2 (frames 102-195).** The reads go out in physical order
   (`02`, `03`, `04`, ...), so this is a loader that reads the whole of track 0.
   Its data goes into main RAM from `$0800`. Logical sector `00` is read again
   at each revolution after frame 113. The sector is marked `boot` in
   `sectors.tsv` as the assumed boot sector (confidence `inferred`).
3. **Disk 1, tracks 5-21 (B3, B4).** Loaded into main RAM at `$0800`-`$95FF`,
   then `$2000`-`$84FF`.
4. **Disk 2 (B5).** Tracks 0-30 (hex `00`-`1E`) into main `$4200`-`$74FF`, with
   some high RAM (`E400`-`F5FF`).
5. **Disk swap F9 (measured).** The key file has F9 (action `257`) at cycle
   61,465,250. The last disk-2 read is at frame 3390 and the first disk-3 read is
   at frame 3764. The swap happened between them.
6. **Disk 3 (B6, B7).** Track 0 first, then tracks 0-20 (hex `00`-`14`), into
   main `$4200`-`$67FF` and high RAM `$E000`-`$EFFF`.
7. **Disk 3, tracks 10-1B (B8-B13).** Five bursts (B8-B12) read tracks `10`-`15`
   again and again, always into high RAM `$E000`-`$EFFF`.
   Inferred: this is a loop that streams one overlay into the language-card
   high RAM. Inferred, not measured: which code runs it.

## 2. Sectors without a location (measured, `eos`)

The report for the whole knowledge base (`report.txt`, from the nine
recordings) is:

```
d1: sectors=560 uniform=253 read=330 read_located=258 read_unlocated_nonuniform=34 unread_nonuniform=15
d2: sectors=560 uniform=87 read=448 read_located=314 read_unlocated_nonuniform=97 unread_nonuniform=62
d3: sectors=560 uniform=21 read=448 read_located=195 read_unlocated_nonuniform=239 unread_nonuniform=105
```

Read non-uniform sectors that have no location, by the evidence on their rows:

| Disk | `absent` only | `ambiguous` only | both | total |
| --- | --- | --- | --- | --- |
| d1 | 30 | 4 | 0 | 34 |
| d2 | 4 | 35 | 58 | 97 |
| d3 | 58 | 173 | 8 | 239 |

There are no `no-snapshot` rows in the `eos` recording. Every event is
followed by a snapshot, because `snapframes` adds one at each burst's end.

### 2.1 `absent`: timing, mostly (measured)

A dense run took a snapshot at every event frame (`--every 1 --margin 0`), and
at margin 1 and 2. Locating with those gave fewer located sectors than the
sparse run that produced the table. So the sparse run's locations are not
explained by snapshot timing alone. Testing a random sample of 150 `absent`
events in the dense run:

* **114 of 150** appear in main RAM or the language card in a *later* snapshot,
  with delays from 0 to about 1,000 frames (most under 150). The sector is
  read from disk, and its bytes are copied to their final place some time
  afterwards. A snapshot at the event frame, or two frames after it, is too
  early.
* **36 of 150** never appear in any later snapshot. Of those, 6 have the first
  and last 32 bytes both present, 15 have only the last 32, and 15 have neither.
  Inferred: the loader changes the sector (it is unpacked, masked, or only part
  of it is copied). The cause is not identified.

Inferred: the sparse run located more because its snapshot for an event was often
several frames later than the event, which is after the copy. That is a
property of the loader, not something `loadmap.py` does on purpose. Locating a sector in the
first snapshot after its read can miss it. A later phase could search a window
after each read and record the first frame where the bytes are found.

### 2.2 `ambiguous`: the same bytes in several places (measured)

A sector with content found in N places in one snapshot is left unlocated (the
plan's rule). Most `ambiguous` rows have N from 7 to 9, and N of 16 or more
(capped at 16) is common too. Disk 3 has the most sectors whose only evidence
is `ambiguous`. Inferred: the program copies some data to several RAM places,
or the same bytes appear in several sectors (the disks carry copies of the same
data; see the P0 notes in `README.md`). Not checked which.

### 2.3 `uniform`

253, 87 and 21 sectors are uniform on d1, d2 and d3. A uniform sector cannot be
found by content (a page of one byte is everywhere), so these are left out of
the count of unlocated sectors. Nothing is known about how they are used.

## 3. Things the plan assumed that the logs did not show

* **The first event is not the boot sector.** The plan expected the first disk
  event (frame 9) to be the boot ROM's read of sector 0. It is logical `0A`. The
  boot sector is first read at frame 113. The `boot` class on T00 S00 follows
  this, not the plan's wording.
* **Locate by the first snapshot at or after the read is too early for many
  sectors.** See 2.1.
* **The `eos_menu_0` and `eos_menu_1` key files are identical** (same bytes),
  and their runs give identical disk logs and hashes. So the two recordings are
  one run. Not changed; the key files are the author's.
  *Correction (2026-12-15):* `eos_menu_0.keys` was the wrong one; its author
  removed an extra `M` key from it, so the two files now differ. Every P1-P3
  result named `eos_menu_0` (loads, images, traces) was made with the old file,
  that is, it is `eos_menu_1`'s run, and the first menu choice has not been
  recorded yet. `decoded/eos/eos_menu_0.json` is also from the old keys. The
  re-run is P4.0 of the parent plan.
  *Relabelled (2026-12-15):* those results now carry the name `eos_menu_1`
  (`loads.tsv`, `overlays.tsv`, `images.tsv`, `ops.tsv`, the notes). In
  `loads.tsv` the old `eos_menu_0` rows replaced the `eos_menu_1` rows: both
  list the same reads (recording, frame, cycle, group, disk, track, sector are
  identical), but only the `eos_menu_0` ones had been located in RAM (P2). The
  overlay `L15` (d2 T05-T08, the second mission record) is loaded only by this
  run, which fits one `M` press choosing the second mission. Nothing is named
  `eos_menu_0` now until P4.0 runs it with the corrected keys.
* **Duplicate loads rows.** 106 rows were skipped by the key rule
  (recording, frame, disk, track, sector, ram_lo): two entries for one sector in
  the same frame, about 115 cycles apart. A sector must go round the disk to be
  entered again, so the state must have been reset between the two entries. The
  plan resets the state on a motor-off or a drive-select change. Which switch
  it was is not checked.

## 4. Not done

* The loader code was not found, so no `labels.tsv` rows and no `loader` or
  `rwts` classes.
* The cause of the 36 sectors that never appear again (2.1) is not known.
* The stage that streams disk 3 tracks `10`-`1B` into `$E000`-`$EFFF` is not
  identified.
* The other eight recordings are not described here; their numbers are in the
  report lines.
