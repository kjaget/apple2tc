# EOS: data, text and tables

Status: P3 (T17), 2026-12-15. Section 1 is T17; sections 2 and 3 are filled in by
T18 and T19.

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

(T19)
