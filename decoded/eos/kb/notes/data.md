# EOS: data, text and tables

Status: P3 (T17), 2026-12-15. Section 1 is T17, section 3 is T19; section 2 is
filled in by T18.

Each claim is marked **measured** (read from the disk images or the memory
images, with a command that shows it again), **inferred** (my reading of
measured data) or **hypothesis** (a guess, kept so it can be tested). The field
layouts are in `structs.tsv`, the arrays in `tables.tsv`; this note gives the
reasons. `records.py show` and `valsearch.py` are the tools; the manual is
`eos.pdf` (Appendix A on pages 9-10 of the PDF, checked against page images at
130 dpi, so the figures below are not OCR guesses).

## 1. The state record

### 1.1 Where it is and what it contains (measured)

d3 T00-T03 (four tracks, 16,384 bytes) and each of the seven five-track records
of d2 (tracks `00 05 0A 0F 14 19 1E`, first four tracks) are one **game state**.
It lands in RAM at `$4000` plus the offset in the record: d3 differs from
memory image `I5f055f39` in 27 of the 16,384 bytes, and each d2 record differs
from its best image by 32 bytes or fewer in `$0000-$3BFF` (see 1.4). So a
record offset and a RAM address differ by `$4000`.

The seven d2 records are the **seven missions** of Appendix D, in the order
Research, Dry Dock, Shuttle!, Mars Rescue, Lunar Base, Space Colony, Search Life
(measured: the name at offset 0 of each). d3 holds the Research state again
(measured: its planets, modules and shuttles equal d2 record 0 byte for byte; the technologies differ in the bytes of 1.4).

| Offset | RAM | Contents | Records x size | Confidence |
| --- | --- | --- | --- | --- |
| `0000` | `$4000` | Mission header: name (`Research`), constants, quarters; then `EOSM` and 14 blank 10-byte name slots | 1 x 512 | measured |
| `0200` | `$4200` | **Planets**, one per 512 bytes: Mercury, Venus, Earth, Mars, Jupiter, Saturn, Uranus, Neptune, Pluto. Each has its location names (planet, moons or sites) and a grid of `00`/`64` cells. The mission text (`B4` then 180 characters, d3 offset `$02F8`) sits in the Mercury record | 9 x 512 | measured (names); cells unknown |
| `1400` | `$5400` | **Module slots**: 40 modules, Command to Probe | 40 x 64 | measured |
| `1E00-21FF` | `$5E00` | zero (1,024 bytes) | - | measured |
| `2200` | `$6200` | **Technologies**: Energy, Sciences, Physics, Information, Communications, Entertainment, Resources, Forestry, Agriculture, Biology, Pharmaceutics, Medical, Transport, Materials, Fabrication, Construction | 16 x 64 | measured |
| `2600` | `$6600` | **Shuttles**: 24 shuttles (Enterprise, Columbia, Challenger 7, Discovery, Atlantis, America, Explorer, Constitution, Halley, ...) then SD/HLV A-H | 32 x 16 | measured |
| `2800-31FF` | `$6800` | zero | - | measured |
| `3200` | `$7200` | **Players**: four records named `New Player`, 640 bytes each | 4 x 640 | measured |
| `3C00-3FFF` | `$7C00` | zero in d3; in d2 the mission text again, as `*`-delimited text (for example `*You have two years to build a space station in Earth Orbit.  *After ...`) | 1 x 1024 | measured |

The first record of the module array is at `d3:01:04:00` (record 80 of the 256
sixty-four-byte records), the technologies at `d3:02:02:00`, the shuttles at
`d3:02:06:00`, the players at `d3:03:02:00` and the planets at `d3:00:02:00`.
`records.py show` takes a stride up to 256, so the planet (512), mission (512)
and player (640) records can only be shown as rows of 64 bytes, not with
`--struct`; `tables.tsv` gives the true stride. d2 has the same layout in every
record (measured: all names equal at the same offsets in the 7 records; the 40
modules are byte-identical to d3 in 5 records, see 1.4 for the other 2).

### 1.2 The module record (64 bytes)

Found with `valsearch.py` and checked against Appendix A of the manual (the
manual's Cost To Buy and Cost To Op list 39 modules; Probe is not in it).
**Numbers are big-endian and scaled by 10** (`02 58` is 600, which is 60.0).
`valsearch.py --enc be16 --scale 1 --values 250,150,100,100,160,120,250,50,60,600,300,260,370,170,400,360,400
--max-stride 64 --min-match 14` finds the cost column at `d3:01:04:1E` and at
`d2:01:04:1E` in each d2 record (15 of 17 values, stride 64; the two misses are
Life B and Long Connector, in 1.3); the Power column as signed bytes is found
at `:15` in the same way (14 of 14 at stride 64).

| Offset | Width | Field | Manual column | Type | Matches the manual | Confidence |
| --- | --- | --- | --- | --- | --- | --- |
| `00` | 18 | name | MODULE TYPE | length-prefixed | 39 of 39 | measured |
| `12` | 1 | crew | (not a column) | u8 | = abs(Life) in 26 of 28 where Life is not 0; Command 5 and Logistics 4 with Life 0 | inferred |
| `13` | 1 | life | Life | s8 | 39 of 39 | measured |
| `14` | 1 | galley_gym | GGym | s8 | 39 of 39 | measured |
| `15` | 1 | power | Power | s8 | 38 of 39 | measured |
| `16` | 1 | mass | Mass | u8 | 39 of 39 | measured |
| `17` | 1 | cargo_needed | Appendix B counts | u8 | 11 of 11 (12 hospital, 20 dry dock, 4, 8, 8, 16, 8, 32, 40, 100, 15) | measured |
| `18` | 1 | tech_index | Tech Needed | u8, `FF` none | 39 of 39 (index into the technology table) | measured |
| `19` | 1 | tech_letter | Tech Needed | ASCII `A`-`D` | 39 of 39 | measured |
| `1A` | 1 | tech_number | Tech Needed | u8, 0 or 50 | 39 of 39 | measured |
| `1B` | 1 | zero | - | u8 | 00 in 40 of 40 | inferred |
| `1C` | 4 | cost | Cost To Buy | u32be / 10 | 37 of 39 | measured |
| `20` | 4 | op_cost | Cost To Op | u32be / 10 | 38 of 39 | measured |
| `24` | 4 | op_cost_copy | - | u32be / 10 | equal to `20` in 40 of 40 | inferred |
| `28` | 4 | base_charge | Base Charge | u32be / 10 | 38 of 39 | measured |
| `2C` | 1 | bits_2c | (Station Class?) | bits | unknown | hypothesis |
| `2D` | 1 | bits_2d | - | bits | unknown | hypothesis |
| `2E` | 1 | byte_2e | - | u8 | unknown | hypothesis |
| `2F` | 1 | byte_2f | - | u8 | 00 in 40 of 40 | hypothesis |
| `30` | 16 | tiles | (picture) | bytes | `1E` is empty; numbers rise with the module index | hypothesis |

`structs.tsv` stores the 32-bit fields as a two-byte `_hi` part (always `00 00`)
and a `u16be` low part, because the file has no 32-bit type.

Module fields "measured" are those that equal the manual in at least 10
modules; all of them were checked on 38 or 39 modules, and the module bytes are
the same in d3 and in the d2 records 0-4 (and in 5-6 except module 27, 1.4).

**Differences from the manual** (measured, on the page images; the manual's
footnote says costs change during the game):

| Module | Field | Record | Manual |
| --- | --- | --- | --- |
| Life B | Cost To Buy | 18.0 | 16.0 |
| Long Connector | Cost To Buy | 8.0 | 6.0 |
| Mass Driver | Cost To Op | 8.0 | 6.0 |
| Chemical Lab | Base Charge | 18.0 | 16.0 |
| Settlement Life | Power | -10 | +10 |

**What is still unknown in the module record.** The bytes `2C-2F`: `2C` is `01`
in 29 modules and `0B 05 0F 0B 09 0A` in Command, Life A, Short Connector, Long
Connector, Computer Lab and Pharmaceutic Lab, and `00` in Propulsion Unit and
Probe. The connectors have most bits set (`0F`, `0B`/`0E`), so one guess is a
connection mask; this is a hypothesis, not tested. The manual's Station Class and
Activity Class columns (`Sci`, `Com`, `Life`, `Tra`, `Con`; `Sci, Mat`, ...) were
not found as bytes in the record: the class may be worked out by code from the
technology and the name. The sixteen bytes at `30` look like picture (tile)
numbers: they rise by 4 with the module index (`24 25`, `28 29`, `2C 2D`, ...)
and `1E` fills the unused slots. The manual's Base Charge column for the first
nine modules is a graphic, not a number.

### 1.3 The other arrays

**Technologies (64 bytes)**, from the name: 16 records. Offsets `10`, `14`:
`07 D0` (2000) in all; `1A-1B`: a 16-bit number near 10,000 that is different on
the disk, in memory and from mission to mission (hypothesis: a start value that
the program rewrites); `1C` and `20`: two small numbers per technology, not in
the manual (hypothesis); `30-33`: four `A` (`41`), `38-3B`: four `32` (50): the
same letter and number as a module's `tech_letter`/`tech_number`, so probably
one level per player (hypothesis); `3C-3F`: four small numbers that look like
links to other technologies (`64` for none) (hypothesis). The module field
`tech_index` selects a technology by its position here (measured, 21 modules).

**The byte at `$2C`.** The program writes this byte of each technology record.
On disk it is `20` (all 16, Research and Shuttle!), `5` (Dry Dock, Mars Rescue,
Lunar Base, Space Colony) or `2` (Search Life); in memory, in 58 of the 378
images, it is the fixed table `2,10,5,2,10,2,5,5,5,25,5,5,10,2,2,5` whichever
mission was loaded (measured, d2 `T02-T05` against the images). The 16 values
add up to exactly 100, so the byte is probably a **percentage share or weight of
each technology** (inferred; the sum is measured, the meaning is a guess). It is
not the module bytes at `2C`, which never change in any image (measured). The P2
note called it a status field; "a per-technology weight written after loading"
fits better because the disk value is only a placeholder.

**Shuttles (16 bytes)**: a length-prefixed name in 14 bytes and a 16-bit number:
`0264`, `0296`, `0250`, `0287`, `0278`, `0250`, `0232`, `0232` for the first
eight shuttles, `0200` for the next 16, `0400` (`0401` for A and B) for the SD/HLV
vehicles (measured). It may be cargo space or a launch number; the manual says
only "cargo space available" and gives no figure (hypothesis).

**Planets (512 bytes)**: name at 0; at `40` fourteen 10-byte name slots (a
length byte and 9 characters; an empty slot is `09` and nine spaces): Earth has
Low Earth, Lagrnge 1, Lagrnge 2 and The Moon (sic; measured), Jupiter has 14
names (Almaltheo ... Sinope), Pluto has Pluto and Charon (measured, 9 of 9).
Four `07D0` at `20`, then `00`/`64` cells from `CC` (hypothesis). Also at `13`
the values `0,2,5,9,B,D,F,11,15` and at `17` `F7,F8,F9,F8,FA,FB,F8,F8,FC`
(hypothesis; not understood).

**Players (640 bytes)**: name; at `14` the value `07D0` (200.0 credits) in six
missions and `2710` (1000 credits) in **Mars Rescue**, which agrees with the
manual's "each Space Director has 1000 credits" (inferred cash, one mission); `01`
x 20 at `1B8`; and from `1E0` twenty 32-bit numbers, twice: **the base charges
of modules 9-28**, Solar Collector to Dry Dock, in module order (20 of 20 equal
the module field `28`) (inferred meaning: a per-player table of prices).

**Mission header**: the byte at `39` is 8 in Research (the manual: two years),
16 in Shuttle! (Spring 1996 to Spring 2000), 14 in Mars Rescue (Fall 1999), 40 in
Search Life and 0 in the other three, so it is probably the length of the
mission in quarters (inferred from three missions). `18` differs per mission
(204, 495, 223, 495, 495, 495, 3055; hypothesis: a target score). The byte at
`31` is `01` on disk and `00` in memory (hypothesis).

### 1.4 What differs between disk and memory, and between missions (measured)

* Technology bytes `1A-1B` (32 per record) differ between the disk and every
  image I compared: the program rewrites them.
* The technology `$2C` byte, above.
* Mission byte `31` in d3 (`01` on disk, `00` in memory), and in d2 record 6 24 planet
  bytes differ between the disk and its best image (`I2a3cfbf8`).
* Between missions: in d2 records 5 and 6 (Space Colony, Search Life) module 27
  (Space Hospital) has a different cost (`1E-1F`) and base charge (`2A-2B`), the
  only module difference; the planet bytes differ from d3 in records 1-6 (252 to 705
  bytes), including the mission text at `2F8`; the techs differ in `1A-1B` and `2C`.
* In d2 record 3 (Mars Rescue) the byte at `2F8` is `FF`, where the other records hold the
  length of the mission text: unexplained.

### 1.5 What is not known

* The meaning of module bytes `2C-2F` and of the `tiles`.
* The real use of the technology numbers at `1A`, `1C`, `20`, `3C`.
* The shuttle number at `0E`, the planet `00`/`64` cells and bytes `13`, `17`.
* Whether `crew` and the player price table are what they seem; the game code
  that uses them has not been read (P4).

## 2. Text and references

(T18)

## 3. Sectors that are not yet explained

Status: P3 (T19), 2026-12-15. Input: `unexplained.tsv` (T16): the 264 loaded,
non-uniform sectors with fewer than 64 claimed bytes (d1 128, d2 34, d3 102).
Each claim is marked **measured** (from the disk bytes, a RAM image, or a
tool's output; the command is in the `labels.tsv` row), **inferred** (my
reading of measured data) or **hypothesis** (a guess with a reason).
Sectors are written `Tnn Sxx` (track, logical sector, hex). `WORK` is the work
directory of the P3 tasks (`.../p3-work/work`, images `I<hash>`); image ids are in
`images.tsv`.

Method: the sectors were sorted by their fingerprint (`unexplained.tsv`:
entropy, top byte, even/odd entropy, legal-opcode share, longest run), then
looked at with `view.py png` (2, 20, 22, 40, 320 bytes a row), `view.py hgr`,
`view.py hex` and `xxd`. Tracks load downward on d1 (S0F is the lowest address
of its track, S00 the highest); on d3 they load upward (S00 lowest). The
first view of a screen must use that order: `view.py hgr --kb --at` reads
ascending sectors and so shows noise for d1 T20-T21.

### 3.1 The groups

All 264 sectors are in exactly one group. "Where" is every sector.

| Group | Sectors | Where | What | Class of the claim |
| --- | --- | --- | --- | --- |
| A | 30 | d1 T07 S0A-S0F; d1 T08 all 16; d1 T09 S08-S0F | Counter-XOR coded block, `$4000-$67FF` (code, BRK op lists, text) | measured |
| B | 32 | d1 T20 all 16; d1 T21 all 16 | Hi-res title picture, `$2000-$3FFF` | measured |
| C | 26 | d1 T14 S06-S0F; d1 T1F all 16 | Bitmap 22 bytes wide: the EOS logo and its surroundings, `$6000-$7FFF` | measured (logo), unresolved (rest) |
| D | 3 | d1 T00 S04-S05,S07 | Disk code of track 0 (RWTS), not in any snapshot | static |
| E | 11 | d1 T01 S00-S02; d1 T02 S08-S0F | Padding and pattern pages in the `$A000-$BFFF` load image | inferred |
| F | 16 | d1 T05 all 16 | Track 5: sixteen identical sectors | measured |
| G | 3 | d1 T0E S03-S05 | Icon table, 14 x 16 pixels, 32 bytes each | inferred |
| H | 1 | d1 T0C S05 | BRK op table, disk copy | measured |
| I | 1 | d1 T0F S0B | BRK op lists and routines, one page at `$B400` | measured |
| J | 5 | d1 T18 S02-S03,S05-S06,S08 | Speaker routine and its (probable) data, `$5600-$5DFF` | static (code), hypothesis (data) |
| K | 31 | d2 T02 S02-S05; d2 T07 S02-S05; d2 T0C S02-S05; d2 T11 S02-S05; d2 T16 S02-S05; d2 T1B S02-S05; d2 T20 S02,S04-S05; d3 T02 S02-S05 | Technology records, 16 x 64 bytes (names Energy ... Construction) | measured |
| L | 4 | d2 T1C S0E-S0F; d2 T21 S0E-S0F | Array of 20-byte records holding the name "New" | hypothesis |
| M | 1 | d2 T1E S0B | 24-byte numeric records after the body table of d2 T1E S0A | hypothesis |
| N | 6 | d2 T12 S0D; d3 T1B S01,S05,S09,S0D,S0F | Ends of `*`-terminated messages, then `$FF` fill | inferred |
| O | 1 | d2 T21 S0D | A hi-res-like fragment (bit 7 set bytes) followed by the text "Summer *" | unresolved |
| P | 8 | d3 T0E S07-S0E | Sprite sheet, 40 bytes a row, picture and filled twin | inferred |
| Q | 11 | d3 T0F S02,S05,S0D; d3 T10 S01-S02,S06; d3 T11 S06,S0A,S0D-S0E; d3 T15 S0D | Overlay code and BRK op lists, parts of `$E000-$EFFF` | inferred |
| R | 5 | d3 T0F S00; d3 T11 S00; d3 T13 S03-S05 | Overlay data tables | inferred |
| S | 5 | d3 T12 S0E-S0F; d3 T13 S0E-S0F; d3 T15 S0F | Icon sets, 16 x 32 bytes, at `$EE00-$EFFF` of overlay parts | inferred |
| T | 64 | d3 T1F all 16; d3 T20 all 16; d3 T21 all 16; d3 T22 all 16 | Bitmaps 22 bytes wide, `$E100-$EBFF` pass-2a images | inferred |

Reasons, group by group:

* **A** (30 sectors, measured): Decoded with the rule of 3.2; the result equals RAM images and a plain copy on d3. Labels `encoded_block_4000_67FF`, `init_vectors`, `set_hires_graphics`, `menu_television_4280`, `menus_messages_6100`, `rwts_write_address_field`. They looked like unexplained high-entropy data because the raw bytes do not match RAM.
* **B** (32 sectors, measured): Space shuttle on its pad, caption "a game by karl buiter". Label `title_screen_hgr`.
* **C** (26 sectors, measured (logo), unresolved (rest)): Label `eos_logo_22wide`. Only the rows from `$6756` are legible; see 3.4.
* **D** (3 sectors, static): S04 `nibble_buffer_6bit` and S05 `rwts_read` are labelled by P2; S07 (`$0900`) is the read-data routine, label `rwts_read_data`.
* **E** (11 sectors, inferred): T01: `$FF` pages with a few bytes (`ff_padding_a000`); T02 S08-S0F: `$FF` with `D5 AA` runs (`pattern_fill_b000`, hypothesis); all overwritten later by code of T0F/T10.
* **F** (16 sectors, measured): Label `track05_filler` (P2, hypothesis): `$36 $00` and `$37 $00` pairs; read in burst B4, never found in RAM.
* **G** (3 sectors, inferred): S04, S03 are labelled `icons_14x16` (P2); S05 is the part below `$1B00` (`icons_14x16_more`).
* **H** (1 sector, measured): Label `brk_op_table_main` (P2): the disk copy is an earlier form of the table at `$9000`; why it has no claim was not checked.
* **I** (1 sector, measured): Label `bytecode_oplists_b400`: equal to page `$B400` of image I008c9dc7.
* **J** (5 sectors, static (code), hypothesis (data)): S08 `sound_routine_5700` toggles `$C030`; S03, S05, S06 `sound_data_5c00` (`$FF`-ended groups of bytes `$26-$5F`); S02 is `$FF` fill.
* **K** (31 sectors, measured): Label `technology_records`; seven copies on d2, one on d3 T02; T17 gives the fields.
* **L** (4 sectors, hypothesis): Label `new_name_records`.
* **M** (1 sector, hypothesis): Label `numeric_records_24`.
* **N** (6 sectors, inferred): Labels `text_tail_ff_pad`, `text_tails_ff_pad`. The messages begin in the sector before.
* **O** (1 sector, unresolved): d2 T21 S0D: `E5 81 80 80 ...` (bytes with bit 7 set, then `$FF` from offset `$6D`) up to offset `$76`, then `$A9` and the text "Summer *". Not understood; not labelled.
* **P** (8 sectors, inferred): Label `sprite_sheet_40wide`; never found in an image (loads.tsv: absent).
* **Q** (11 sectors, inferred): High share of `$00` (BRK) and op bytes `$11-$1F`, JSR chains, `$FF` list ends (d3 T10 S01 `20 33 E1 20 B0 E1 ...`); some bytes executed (X flags in T0F S05, S0D, T10 S02, T11 S0A, S0D); too few claimed bytes (under 64) because most of each sector never ran in the recordings.
* **R** (5 sectors, inferred): T0F S00 is `$00` except a few bytes; T11 S00 `steps_u16be`; T13 S03-S05 `pair_lists` and `list_pointers_8`.
* **S** (5 sectors, inferred): Label `icon_set_14x16`; T13 S0E-S0F equal T12 S0E-S0F, T15 S0F equals T13 S0F.
* **T** (64 sectors, inferred): Label `bitmaps_22wide`; located by pass 2a only (code-map section 2), no image of pass 2b holds them.

Sum: A 30, B 32, C 26, D 3, E 11, F 16, G 3, H 1, I 1, J 5 = 128 (d1);
K 27 on d2 plus L 4, M 1, N 1, O 1 = 34 (d2); K 4 on d3 plus N 5, P 8, Q 11,
R 5, S 5, T 64 = 102 (d3); 264 together.

### 3.2 The coded block `$4000-$67FF` (the main finding)

`notes/code-map.md` section 4 says that ten sectors of d1 T07 (S09-S00) are
stored with every even byte XORed with a counter and land at `$9600-$9FFF`.
The same coding covers **forty** sectors (measured):

* The rule: bytes at even addresses are XORed with `k`; odd bytes are copied.
  `k` takes the values 1, 2, ..., L, then starts again at 1 with L one larger.
  `k` advances once per even byte.
* The start: at `$4000` (d1 T07 S0F, the lowest address) `k = 1` and `L = 3`.
  This is found by running the rule backwards from `k = $1F`, `L = $27` at
  `$4600` (the state code-map section 4 gives for T07 S09): 768 steps back
  land exactly on a restart, which is a check on its own.
* The stream is continuous over T07 S0F..S00 (`$4000-$4FFF`), T08 S0F..S00
  (`$5000-$5FFF`), and T09 S0F..S08 (`$6000-$67FF`). Running the rule forward
  1280 even bytes from `$4600` gives `k = $24`, `L = $40` at `$5000`; the raw even
  bytes of T08 S0F are `24 25 26 ...` (the data there is zero, so the counter
  shows): `xxd -s 0x8F00 -l 16 d1_boot.dsk` prints `24 00 25 00 26 20 67 60 ...`.
* The end: from `$6800` (T09 S07) the even bytes are not coded. The even-byte
  entropy of a page is 4.5-5.6 raw and 6.1-6.6 decoded from `$6800`, but 6.1-6.7
  raw and 2.8-6.2 decoded up to `$67FF`; the decoded code runs on into the raw bytes
  (`A9 2A 8D 1E E8 | A9 4A 8D 21 E8 ...`, `$67F8-$6804`).
* First bytes after decoding, `$4000`: `AD 83 C0 AD 83 C0 20 D6 45 A9 00 8D FE FF
  A9 93` (raw on disk, `xxd -s 0x7F00 -l 16 d1_boot.dsk`: `AC 83 C2 AD 80 C0 21
  D6 47 A9 03 8D FA FF A8 93`).
* Checks (measured): the decoded `$4000-$4BFF` and `$5000-$67FF` equal image
  Id195c12b (`eos` frame 592) in 9,222 of 10,240 bytes; every page matches
  except `$4C-$4F`, where that image holds other text. `$4600-$4FFF` matches
  Ie77921dd `$9600-$9FFF` in 2,470 of 2,560 bytes, as in code-map section 4.
  The text decoded at `$6100` equals d3 T14 S01 byte for byte (a plain copy, in
  `strings.tsv`), which is a check that does not use RAM.
* What is in it: `$4000-$48FF` code that runs (X flags in `$407A`, `$40B2`, ...,
  `$4600-$48FF`; the start-up code sets the BRK vector `$9300` and the
  warm-start vector `$42FA`); BRK op lists (`00 op args FF`, for example
  `$6620`: `A9 03 8D 10 E0 00 00 55 16 1C 00 15 1F 06 10 ... FF`);
  op routines that read arguments through `($E0),Y`; a write-address-field routine
  at `$6400` (`D5 AA 96`); text: `$4280` (the television question) and
  `$6100-$6387` (menus and the message from EOS Central, signed "Robert Kann,
  Director of the Federation"); small tables at `$5000`.
* What it changes: `transforms.tsv` row `t9600` covers only `$4600-$4FFF`.
  The same transform with start state `k=1 L=3` at `$4000` covers `$4000-$67FF`
  (rows to add; T19 does not edit that file). Text and claims in these sectors
  were invisible to `textfind`, `sigscan` and the code claims because they read the
  raw bytes. The decoded text blocks are listed in the labels (`$4280`, `$6100`).
  The coded sectors that remain `unexplained` are exactly the 30 of group A.

### 3.3 Packed data: what was looked for

(Measured, over all three disks.) Entropy of every non-uniform sector: the
highest is 7.28 (d1 T0D S0D, code), then 7.17 (d1 T00 S0C, the RWTS tables),
7.13 (d1 T07 S0A, coded by 3.2), 7.12 (d3 T0F S06), 7.01 (d3 T14 S0F), 7.01 (d1 T09
S00); the last two sectors and d3 T0F S06 are explained already (not in `unexplained.tsv`). **No sector reaches 7.5**, which is where a compressed
stream would be; for 256 random bytes the expected entropy is about 7.2.

* Run-length scheme (escape, count, value): not found in the unexplained
  sectors that have high entropy: the longest identical run in group A is 3
  bytes in the raw sectors (`unexplained.tsv`, `longest_run`). One weak sign
  in the bitmaps: `$6000-$6755` (T14 S0F..S08, group C) has 21 `$80 n v` triples
  with `n` in 3, 4, 7, 8, 11 and `v` 00 or E1, against 7 expected by chance;
  expanding them gave no picture at 22, 40 or 44 bytes a row. Inconclusive.
* Token dictionary (bytes `$80-$FF` standing for words): not found. The text in
  d1, d2, d3 is plain 7-bit ASCII (`strings.tsv`); the unexplained text sectors
  (group N and the decoded text of 3.2) have text bytes only below `$80`; the `$FF` bytes in group N are the fill.
* Bit-packed character set: not found. The only table that looks like a
  character set is the character to glyph index map at d1 `$7C00` (T0A S03,
  `char_to_glyph_index`) and the width table after it; both are plain bytes.
* The only coding found is the counter XOR of 3.2. The 22-byte bitmaps of
  groups C and T are plain bitmaps; the bands between the legible pictures are
  not understood (a second row width, or a coding, are both possible).

No decoder was written for this task.

### 3.4 The areas the plan names

* **d1 T14 (`$6000-$6FFF`).** A bitmap, 22 bytes (154 pixels) a row, read as
  data (T14 S00-S05 have read flags and `data-obs` claims). From `$6756` it
  shows the logo "EOS" with "earth orbit station" under it (view.py png of
  image I17ea75be, label `eos_logo_22wide`). The rows above it and
  below it, and `$7000-$7FFF` (T1F, dither fill at the end), are not legible
  at 22 or any other width tried. Verdict: the logo, loaded with T1F as one
  8 KB block at `$6000-$7FFF` (18 images hold exactly these 8192 bytes).
* **d1 T08-T0B.** T08 (all), T07 S0A-S0F and T09 S08-S0F are the coded block
  (3.2): code and BRK op lists, tables at `$5000`, text. T09 S07-S00 (`$6800-$6FFF`)
  is plain code, T0A and T0B are plain: UI text (`$7000`: "What Space Station?*A
  new station license costs 250$*...", labels such as "Crew*Life*...Deliver by",
  `$8100` "Use L Qtr*in Commerce*To Operate*...", all in `strings.tsv`), the
  character to glyph map and widths at `$7C00-$7CFF`, and code. Verdict: not
  data of one kind: the first 2.5 tracks are coded; the rest are the plain
  continuation.
* **d1 T18 (`$5600-$5DFF`).** S08 is code that toggles the speaker (`STA $C030`
  at offsets `$07` and `$17`, adds table bytes `$4E00,X`, `$4F00,X`): a
  sound routine (static). S03, S05, S06 are `$FF`-ended groups of bytes
  `$26-$5F` (a few `$80-$9F`): probably tune data for it (hypothesis). S02 is
  `$FF` fill after 6 bytes. Verdict: sound code and data.
* **d1 T1F-T21.** T20 and T21 (`$2000-$3FFF`) are the hi-res title picture (a
  shuttle on the pad, caption "a game by karl buiter"; `view.py hgr --image
  WORK/I588159a2 --addr 2000`). T1F is the lower half of the logo block
  (`$7000-$7FFF`), see T14.
* **d3 T04-T0D.** T04 S00-S05 are uniform. T05 and T07-T0D contain only the
  byte values `$00` and `$64` (100); T04 S06-S08 and T06 S0E-S0F have a few other
  small values. Runs are 144 x `$64`, then 176 x `$00`, so a row is 320 bytes
  (autocorrelation peak). That is a grid of 320-byte rows with the values 0
  and 100 (label `raster_0_100_320`). T13 classed it `data`, so it is not in
  `unexplained.tsv`. What it is (a map, a mask, a table of percentages) is not
  known: no byte in it can be tied to anything yet.
* **d3 T0E.** S00-S05 continue that grid, S06 ends it (it begins with
  `03 4E 65 77`, the same "New" pascal string as group L). S07-S0E hold two
  pictures of a round module with an antenna dish, side by side in 40-byte
  rows: the outlined one and a filled one, probably its mask (label
  `sprite_sheet_40wide`). Read, but never found in any image
  (`loads.tsv`: absent).

### 3.5 What is still open

* Group A: the coded block is not yet in `transforms.tsv`; its code and op
  lists, and the text at `$4280`, are not yet in `strings.tsv` or `claims.tsv`.
* Groups C and T: the pictures are only partly legible; the bands between the
  22-byte rows are not understood.
* Group F, E (T02 part), J (data), L, M, O, Q, R: purpose not known.
* d3 T04-T0D: meaning of the 0/100 grid not known.
