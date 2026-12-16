# EOS: data, text and tables

Status: P3 (T17, T17b, T18, T19), 2026-12-15. Section 1 is T17, section 2 is
T18, section 3 is T19, section 4 is T17b. Where the game files and the manual
disagree the disk wins; see [`manual-differences.md`](manual-differences.md).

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
footnote says costs change during the game). The disk value is what the game
uses. The permanent list, with disk coordinates and manual pages, is
[`manual-differences.md`](manual-differences.md); this table is kept as T17 wrote it:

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
(204, 495, 223, 495, 495, 495, 3055; first read as a target score; refuted by T17b: the save code packs Goodies toggles into `1A-1B`, see section 4 and `manual-differences.md`). The byte at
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

Status: P3 (T18), 2026-12-15. Inputs: `strings.tsv` (T16, 1,423 rows), the
steady and final images (below), `tables.tsv`, `notes/bytecode.md`. Claims are
marked **measured**, **inferred** or **hypothesis** as in section 1. `WORK` is
`/home/kjaget/eos/p3-work` (images in `WORK/work`, T18 output in `WORK/t18`).

### 2.1 How good is `strings.tsv` (measured, hand check)

Thirty rows were drawn with `random.Random(18)`: for each format
(`cstr hi hiend list lo pascal`, the six with at least 5 rows) in that order,
`rng.sample(rows_of_that_format_in_file_order, 5)`. The script is
`WORK/t18/draw.py`; its output (`draw.txt`) is the table below. Each row was
read with `xxd` on the `.dsk` file (24 bytes before, the row, 16 after).

| Row (disk track sector offset) | Format | What it is | Verdict |
| --- | --- | --- | --- |
| d1 0B 0D 7A | cstr | bank and loan menu items (`Loan Limit..*Deposit*...*Technolog`) | game text |
| d1 0A 0B C0 | cstr | `Infinite Device*` between `$FF` fill | text (use not known) |
| d1 0F 07 7B | cstr | middle of list 0 (`k*Archive Disk*New Game*...`) | game text, starts mid-item |
| d3 14 01 55 | cstr | `Error!*VICTORY!*...MESSAGE FROM EOS CENTRAL..*` | game text |
| d2 21 0D F8 | cstr | ` Plant*F` then data | text fragment (cut off by the next record) |
| d1 10 07 B2 | hi | `F5 A5 F4 E5 F8` = `STA $F4 / LDA / SBC` | **wrong**: code |
| d2 15 06 74 | hi | `C4 C5 C6 C7` after `48 49 4A 4B`: module tile numbers | **wrong**: data |
| d3 0F 02 B6 | hi | `BD C9 F0 E9` = `LDA $F0C9,X / SBC` | **wrong**: code |
| d1 10 07 AC | hi | `F6 A5 F5 E5 F9`: code | **wrong**: code |
| d2 10 08 F4 | hi | `C8 C9 CA CB`: tile numbers | **wrong**: data |
| d1 01 05 E5 | hiend | `48 4C 45 AA` = `PHA / JMP $AA45` | **wrong**: code |
| d1 02 05 88 | hiend | `OFFSET  Y` in an assembler listing (`ISORG-ISOBJ`) | leftover (authors' source) |
| d3 18 01 4E | hiend | the library text on the planets and moons, 2,910 bytes | game text (starts 3 characters late, ends on a stray byte) |
| d1 01 05 D9 | hiend | `HLE*` again (`48 4C 45 AA`) | **wrong**: code |
| d1 01 04 A6 | hiend | `HLE*` again | **wrong**: code |
| d3 11 01 9C | list | `Shuttle Mission*Launch*Own*Ton*...Orbital*` | game text |
| d1 0A 0F 86 | list | `/Built * Sup Crew* Mis Crew*/Orbiting:*...` | game text |
| d3 13 01 00 | list | `is building his station..*is changing status on modules..*` | game text |
| d3 1E 04 00 | list | the 16 company names (`Valley Energy*Middle Fork Chemical*...`) | game text |
| d3 17 08 71 | list | ` * * *Mines ores used to refuel Cargoliners*` | game text |
| d1 18 03 00 | lo | `VIVVPVVIVVLUUIUULUUIUU` (sound data, group J of section 3) | **wrong**: data |
| d2 08 0C 2B | lo | `it wins!  *Focus research efforts in Construction ...` | game text, starts mid-sentence |
| d1 0E 0F D6 | lo | `tuvw`, the end of an alphabet table `abc..defg...` | **wrong**: data |
| d1 18 04 E4 | lo | `UUMVVIVVPVVIVVSRRsTISPS` (sound data) | **wrong**: data |
| d3 1A 02 64 | lo | ` protein crystal production in space*large quantities of pure hormones...` | game text |
| d3 1D 02 59 | pascal | `09 *Methane ` inside `...surface on` / `gases sublimed` | **wrong**: a piece of a longer text, `09` is not a length |
| d3 00 0E 00 | pascal | `Uranus` (planet record) | game data |
| d2 0C 06 30 | pascal | `Discovery` (shuttle record) | game data |
| d3 00 08 4A | pascal | `Phobos` (moon slot of a planet record) | game data |
| d2 0F 04 00 | pascal | `Venus` (planet record) | game data |

**12 of 30 are wrong** (hi 5, hiend 3, lo 3, pascal 1) and two more are
leftovers or fragments (one authors' listing; ` Plant*F`); 16 are game text or
game data. The 12 rows are `refuted` in `strings.tsv`, plus
`d1:0F:07:1A` (step 7, 2.6). The limit was 3.

**The rule that let them through** (measured: `word_test` of `textfind.py`,
applied to the text of the rows). A `hi`, `hiend` or `lo` string of 4 or 5
characters passes with one run of 3 letters that has a vowel (`u%tex` has
`tex`; `DEFG` and `HIJK` are runs of letters with a vowel; `HLE*` has `HLE`),
at least 75% letters, and no character repeated. Nothing asks for a space, a
second word, a neighbouring text, or that the bytes are not an ascending run.
The sound data `VIVVPVV...` and `UUMVV...` (22-25 characters) pass because
vowels (`I`, `U`) are between 15% and 70% of the letters, no character repeats
more than twice, and they are one 22-character "word" of capitals. A rule that
would have stopped 11 of the 12: for `hi`, `hiend` and `lo`, require at least
8 characters and a space or two words (none of the 11 has either). The 12th, `*Methane `, is a `pascal` row
whose length byte (`09`) follows printable text (`...surface on`): the tool
excludes a length byte only if it is itself printable (`$20-$7E`) and
`$09` is not. **The tool was not changed.** Among the live rows 33 of 43 `hi`,
10 of 26 `hiend` and 18 of 131 `lo` rows are 6 characters or fewer; they are
probably wrong in the same way, but only the drawn rows were checked, so only
those are refuted.

**What `strings.tsv` misses** (measured, a scan of every run of 12 or more
printable characters with 2 words that no live row covers: 28 runs). The
largest are real game text:

* d1 T0F S02-S06, 1,097 bytes, and S00, 693 bytes: the `*` lists 0, 1, 2 and the
  text before them. The first is rejected by the word test: it glues the items
  without a separator, so `rComputerClassOrbit...` (the first item is the end
  of a word cut by a sector, `Computer` follows it) and `LibEOS` are two
  "runs that are not Capitalized or CamelCase", and a string may have only one.
  The same happens to every long list of lower-case fragments.
* d1 T0A S0E+85 (379 bytes: `Crew*Life*GGym*Pwr*Buy*COH*Deliver by*...`), d3 T1E
  S0E (425 bytes of company news).
* d1 T0F loads downward: S07 is at `$B800`, S06 at `$B900`. `textfind.py` reads
  a track in ascending sector order, so text that continues into the sector
  loaded *above* (list 0, `Sa|ve Game`) is cut at the wrong end, and the `+cross`
  flag on d1 rows such as `d1:0F:07:7B` means the byte after in disk order, not
  in RAM order. Check the load direction (`loads.tsv`) before trusting `+cross`
  on d1.

### 2.2 Where the text is (measured, rows that are not refuted)

Formats of the 1,411 live rows: 1,194 pascal, 131 lo, 43 hi, 26 hiend, 11 list,
6 cstr. Most `hi`, `hiend` and many short `lo` rows are code or data (2.1); the
real text is in `pascal`, `list`, `cstr` and the long `lo` and `hiend` rows.
"RAM" is from `loads.tsv` (first load) and, for `$B800` and `$E100`, the images.

| Where | What | Kind | RAM |
| --- | --- | --- | --- |
| d1 T00-T01 | `NO LANGUAGE CARD INSTALLED`, `BLOAD ASM.CODE.1,A$D000`, `MONO,I,C` (boot messages, high bit set); `The authors all receive a program called LOADER.O ...` | boot messages; leftover | several loads (`loads.tsv`) |
| d1 T01-T02 (also T00) | the authors' assembler source and notes (`; FOR C05.O, BELOW "EQU $0500"`, `ISORG-ISOBJ`, `OFFSET  Y`) | leftover | `$A100-$BB00` (loaded, overwritten) |
| d1 T07-T09 | rows are junk: the text is in the counter-XOR block (`labels.tsv`: `$4280` television question, `$6100` menus and the message from EOS Central) | not found by `textfind` | `$4000-$67FF` |
| d1 T0A | menu words: `Inactive*Support*Research*Commerce*Deliver*...`, `/Built * Sup Crew*...`, `You need more*Life modules*...` | menus, messages | `$7000-$7400` |
| d1 T0B | bank, income summary, research: `Loan Limit..*Deposit*...`, `Tech Points*Chrg Up*...`, `INCOME S...` | menus (language-card overlay at `$D200`, bank 2) | `$8200-$8400`, `$D200-$D400` |
| d1 T0F | lists 0, 1, 2 (91, 23 and 37+ items): `Select A New *Start A..*...`, `Free Form*Class 2*...`, `What Space Station?*...`; `in station*Connect to*the modules*...` | the words of the interface (`$9F18` table) | `$B800-$BCxx` (first loaded at `$2000-$2F00`) |
| d1 T18, T0E, T10, T14, T1F | rows are sound or tile data, code, a character table | not text | - |
| d2 T00-T21, 7 mission records (5 tracks each) | per record: 40 module names, planets and locations, technologies (`Resource Platform`, `Communications`), shuttles; `New Player`; the mission text as one `B4`-prefixed string and again as a `*` text in the last 1,024 bytes | names, briefing | `$4000-$7FFF` (the state, section 1) |
| d3 T00-T03 | the same, for the Research mission | names, briefing | `$4000-$7FFF` |
| d3 T0F S01 | `Trade..*Trade With..*Up*Down*Trade Now*Leave Trading*Trade Module*New Module*...` | the trade menu | `$E100` (list 6) |
| d3 T11 S01 | `Shuttle Mission*Launch*Own*...*Type of Ad?*Pamphlet*NwsPapr*Magazine*Radio*Televsn*Holovsn*`; probe text `To launch a probe, you need 40.0`, `Probe is launched.  Select World to Explore..` | shuttle, advertising and probe menus | `$E100` |
| d3 T12-T13 | `is building his station..*is changing status on modules..*Module Summary for *`; `Space Station *1` | summaries | `$E100` |
| d3 T14 S01-S04 | `Write Error!`, `VICTORY!`, the message from EOS Central, `MISSION PROFILE` (a plain copy of d1 `$6100`) | messages | `$E100-$E400` |
| d3 T15 | the news screen: `From: *EOS Central*EarthPort*Wall Street*Space Center*Topic : *Shuttles*Technology*...` (2,384 bytes) | news menus and sentences | `$E100`, `$EA00` |
| d3 T16-T18 | EOS library: module, class and planet descriptions (3,000 to 3,300 bytes a track; `Engineering centers including power distribution, life support, and medical units`, `Venus is enveloped in a cloud of carbon dioxide and sulfuric acid 'rain'`, one sentence for each moon) | help, library | not seen in any image |
| d3 T19-T1C | quarterly company news, 16 company names, about 16 headlines a track in `*` text (`er output of solar collectors*highly efficient solar collectors are built using advanced superconductors*Valley ...`) | news | T1B-T1C read to `$F500` (list 4 is the buffer there), the others not seen |
| d3 T1D | planet and moon event sentences with a missing name at the end (`scover life on *Furthur study may discover life in the icy seas of *`); 28 rows | news templates | not seen |
| d3 T1E | company names (list of 16) and shuttle and station news (`made a perfect landing at Edwards AFB`) | news | not seen |

(Counts per track, from `strings.tsv`: d2 T00 49 rows, T01 50, T02 40, T03 6;
the same five rows five tracks later; d3 T16-T18 about 2-5 rows of
2,000-3,300 bytes each.) The text of one source differs by disk only where
section 1 says so: the briefing at `d3 T00 S02+F8` differs from mission to
mission in d2 (`First to build a Lunar Mining Settlement wins!`, `Search for
life in the Solar System.`).

### 2.3 Ten phrases from the manual (measured)

The manual's wording searched in the three images (7-bit, case-folded, in disk
order and in descending sector order per track):

| Phrase (manual line) | Found | Row in `strings.tsv` |
| --- | --- | --- |
| `Place Mod` (manual text, line 140 of `pdftotext -layout`) | d1 T0F S05+8D | none (lost: 2.1) |
| `Rotate It` (148) | d1 T0A S0E+D2 and d1 T0F S01+04 | none |
| `New Module` (77) | d3 T0F S01+42 | list `d3 0F 01 00` |
| `Tools Menu` (85) | d1 T0F S05+9C | none |
| `Launch Probe` (205) | d2 T1E S03+1F, d2 T21 S0C+27, d3 T11 S01+61 | pascal and lo rows |
| `Trade Now` (245) | d3 T0F S01+1D | list |
| `Next Quarter` (94) | d1 T0F S05+EC, d3 T1E S0F+49 | none |
| `Income Summary` (280) | d1 T0B S0C+65 (the title is upper case, `INCOME S...`; case-folded match) | list `d1 0B 0B FF` |
| `EOS News` (272) | d1 T0F S06+82, d3 T15 S01+03 | pascal on d3 |
| `Trade Modules` (245) | **not found**; `Trade Mods` is at d1 T0F S07+C1 | abbreviation |

Nine of ten are on disk as plain text; the tenth is an abbreviation (the menu
is `Trade Mods`). Two more checks: `Cash On Hand` is `Cash/On/Hand` (d1 T0B
S0D+BE), and `Newspaper` is `NwsPapr` (d3 T11 S02+62), as the 8-character
slots of the advertising menu need. Nothing the manual names was missing as
packed text. So the menu text is not packed. But 4 of the 9 phrases (`Place Mod`, `Rotate
It`, `Tools Menu`, `Next Quarter`) are found only where `strings.tsv` has no row
(d1 T0F, 2.1), so looking in `strings.tsv` alone would have said they are
missing.

### 2.4 Targets, tables and references

**Images** (all 14 `steady` and `final`, `images.tsv`): steady `If066d3f8`
(`eos`, frame 16744), `I1a93baf4` (`eos_menu_1` (run under the name `eos_menu_0` before the key fix; relabelled 2026-12-15)), `Icf9ed653` (`eos_menu_2`),
`I8fde9f5b` (`eos_menu_3`), `I963fdde0` (`eos_menu_4`), `I2514145a`
(`eos_menu_5`), `Ic50874c1` (`eos_menu_6`) and the seven `final` images at frame
499999 (`I49d17e99`, `If4d86e4a`, `Iec428127`, `Ie863fc0f`, `Ib3f17a91`,
`I5448db43`, `Ida62e5aa`). I took both kinds because the steady images are where
the code has reached a screen, and the final ones hold the overlays that were
loaded last; `reach` output exists for bank 1 of all 14 and for bank 2 only of
`Icf9ed653`.

**Targets** (`WORK/t18/targets.<id>.b1.tsv`): every `strings.tsv` row that is
not `refuted`, put into the image with `provenance.py ram` (`ok` in 514 rows of
`Icf9ed653`, `quarter` in 501, `none` in 391, `ambiguous` in 5); 102 record
starts (`tables.tsv`, d3 rows) and the `obs` code starts of the reach file.
Three things were wrong at first and cost a rerun:

1. A `lc2` target belongs to bank 2, not to bank 1: in the first run 17 `abs`
   references from `$D33C-$DA02` to the bank list at `$D27A` were found by the
   bank-1 run (reach file `b1`) over text that is in `lc2`; they disappeared
   when a target whose region is `lc1`/`lc2` was kept only for the matching
   `--bank` (inferred: bank-1 code at those addresses cannot be reading
   bank-2 text).
2. Record targets of 512 and 640 bytes, and text targets inside `$4000-$7FFF`
   (the state records), make any word in the data a "reference"
   (`$6400` and `$0064` are the `00/64` cell grid of the planets):
   `tabfind.py` printed 470-490 "tables" per image, all noise. With record
   *starts* (length 1) and the state area removed from the text targets the
   count is the same, because the grid words still hit `$6400`, the start of
   technology 8.
3. A `cstr` row counts its `$00` terminator in its length, so an operand
   `$0B00` falls inside `d1:0D:0D:F6` (`; ADD TO L`, 11 bytes at `$0AF6`):
   `LDY $0B00` at `$0AEA`, `$0B0C`, ... are 7 false `abs` references
   (98 reference-images, the most of any string).

**Tables found by `tabfind.py`** (measured): 320 to 490 word and split tables
per image with the first target files, and 323 to 490 with the filtered ones
(`WORK/t18/tabfind.*.tsv`, `WORK/t18/v3/tabfind.*.tsv`); all of them are
spurious: the `00/64` grid (words `$6400`, `$0064`: one `split-adj` of 136
entries at `$8598/$8620` and 140 `word` tables at `$42CE-$53F6`), 4-entry runs
of record names, and one `word-le` at `$9ECB` that hits four player records.
The real pointer table, `$9F18`, is not reported: `tabfind` needs 4 hits in a
row, and only 3 of its 8 words (list 0, list 4's buffer, list 6) are text
targets in an image, none of them next to each other. **`tabfind.py` found no
pointer table to text.** The one table I can show is in 2.5, found by
reading `notes/bytecode.md` and then confirmed with `xref.py`.

**References from `xref.py`** (14 images; `xref.py image` per image,
`collect`). Control: shifting the text targets by `$1234`, `$2345` or `-$0ABC`
gave 4 to 40 `abs` and 5 to 22 `word` references for the 15 targets of
`Icf9ed653`, the same as the real targets (27 `abs`, 18 `word`). So the references found by address
are at the noise level, except those that stay in the same place in all
images. After removing the three artefacts above, what stays:

| String | Who refers | Images | Verdict |
| --- | --- | --- | --- |
| list 0 (`d1:0F:07:1B`, `$B81B`) | word 0 of the table at `$9F18` | 4 | real |
| list 6 (`d3:15:01:00`, `d3:0F:01:00`, `d3:11:01:00`, `$E100`) | word 6 of the same table (`$9F24`) | 10, 2, 2 | real; which text it is depends on the part loaded |
| `d3:00:00:00` (`$F500`) | word 4 of the table (`$9F20`), the buffer of list 4 | 4 | the table is right; the string behind it is whatever the buffer holds |
| `d1:0F:07:7B` (`$B87B`, inside list 0) | word at `$F92C` | 4 | not a pointer (a buffer word that happens to equal it) |
| `d1:0F:00:00` (`$BF00`) | `$0F2D`, `$0F7D`, `$D27E` | 14 | not: `BF 00` ends the table of pixel masks `FE FD FB F7 EF DF BF` |
| `d1:0E:06:20` (`$1920`) | `$D0F3` | 14 | not: a junk `lo` row (`tutuh$p`) |
| `d1:0D:0D:F6` (`$0AF6`) | 7 `LDY $0B00` | 15 | not: variable `$0B00` is the `$00` terminator |
| `d3:1C:0A:00`, `d3:1C:0C:00` | words in the state area | 2 | not: coincidences in the records |

Only `refs.tsv` rows for the first two are kept (below). The filter was applied
to the *input* of `xref.py collect` (`WORK/t18/work/<id>.xref.tsv`, only
`word-le` words at `$9F18-$9F27` whose target is list 0 or list 6); `collect`
itself was not changed. I did not keep any `abs`, `imm-pair` or other `word`
reference, because every one of them was an artefact or at the noise level.
The ten most referenced strings, unfiltered (`WORK/t18/v3/xref.*.tsv`, sum
over the 14 images of distinct references) and what refers to them: (1) `d1:0D:0D:F6` 98, seven `LDY $0B00`-type operands (artefact);
(2) `d1:0F:00:00` 46, `BF 00` in the mask table and in code data (artefact);
(3) `d3:15:01:00` 20, `$9F24` word 6 of the list table (real) and four
state-area words (artefact); (4) `d1:0E:06:20` 18, words `$D0F3`, `$431D`,
`$52CB` (artefact, junk row); (5) `d3:1C:0A:00` 16, eight words in the state
area (artefact); (6) `d3:00:00:00` 8, `$9F20` word 4 of the table (the buffer
`$F500`; the target name is accidental); (7) `d3:1C:0C:00` 8, the same word
and `$585E` (artefact); (8-10) `d3:1C:00:00`, `d3:1B:04:00`, `d3:1B:0C:00`, 4 each,
only the buffer word `$9F20`; tied at 4 are `d1:0F:07:1B` (`$9F18`, real) and
`d1:0F:07:7B` (`$F92C`, artefact). Count: one string of ten is referenced by
a real pointer from code or data and it is the same table (`$9F18`) that
refers to all the others that are real.

### 2.5 Address or number? (measured and inferred)

Text is reached by **number** whenever it is a fixed menu word, and by
**address** only when the string is in a work buffer:

* **Number** (op 14, 15, 1F): `14 list item` reads the table at `$9F18`
  (8 words, in `tables.tsv` as `star_list_table`, in `labels.tsv`) and counts
  `*` to the item. In the 6,312 distinct op instances of T20
  (`WORK/interp-instances.tsv`), op 14 runs with list 0 4,709 times, list 2
  2,096, list 6 667, list 5 599, list 1 91 and list 7 28; op 1F with list 6
  and 4. The lists have no pointers inside: list 0 has 91 items of 801 bytes,
  list 1 has 23 of 203 bytes, and the only addresses in the data are the 8
  table words.
* **Address** (op 18, 19, 1C, 3C): 39 distinct instances in the trace. By
  executions, 2,147 go to the record buffers `$F000-$F5FF` (`$F3C0`,
  `$F460`, ...), 2,051 (op 18) and 1,676 (op 19) to the number buffer `$A129`,
  and 71 to fixed text: `$D004`, `$D008` (3-character strings `~  ` in the
  language card), `$E2CD`, `$E2D0` (the 2-character grades `A-`, `B-` in an
  overlay: `02 41 2D`), `$0400` (a pascal name, `Earth`) and `$4000` (the
  mission name). A scan of the 14 images for `18/19/1C/3C lo hi` with `hi:lo`
  equal to the start of a `strings.tsv` row outside `$4000-$7FFF` finds none;
  inside the state area it finds `18 00 44` at `$DAAC` (the planet name
  `Venus`, `$4400`). So no op 18 argument in the images is the address of a
  string of `strings.tsv` except names in the state records.
* **No pointer in 6502 code** reaches text: the `abs` and `imm-pair` kinds
  find no stable reference to a string, as in 2.4. The 6502 code that draws
  text gets its address from the op list (`18 lo hi`, a bytecode argument) or
  from the list number.

So the plan's expectation holds: the `*` lists and the length-prefixed
records are indexed by number (op 14/1F `list item`, op 11 `kind index`); the
only text addressed directly is a **copy in a work buffer**. P4 needs the
numbers, not addresses: a table of `(list, item)` to text, which is what list
0 and list 1 give.

### 2.6 What was changed in the knowledge base

* `strings.tsv`: 13 rows `refuted` (the 12 above and `d1:0F:07:1A`, the length
  byte before list 0); and one row added by hand, `d1:0F:07:1B`, `list`, 229
  bytes (the part of list 0 in this sector; the rest is in S06, S05 and S04
  00-3B, because d1 T0F loads downward), `observed`: the 91-item count is from
  image `Icf9ed653` (`$B81B-$BB3B` holds 91 `*`), item `$40` is drawn as
  `Tools Menu` (`notes/bytecode.md`). The old overlapping row `d1:0F:07:7B`
  is kept (it is correct text, cut mid-item).
* `tables.tsv`: `star_list_table` (`d1:07:00:18`, 8 words, `$9F18`). The word
  values were decoded from the disk with the `t9600` transform and equal the
  image.
* `labels.tsv`: `list0_interface_words` (`d1:0F:07:1B`), `list1_station_class_names`
  (`d1:0F:04:3C`, `$BB3C`), `list2_messages` (`d1:0F:03:07`, `$BC07`) and
  `star_list_table`; lists 5 and 6 are not labelled (list 7 is
  `menu_television_4280`; list 6 changes with the part).
* `refs.tsv` (new): 4 rows, from `d1:07:00:18` to list 0 and from
  `d1:07:00:24` to the three texts that `$E100` holds.

### 2.7 Open

* The `*` text of d1 T0F S02-S06 (and S00), d1 T0A S0E and d3 T1E S0E is not in
  `strings.tsv` (the word-test glue rule, 2.1). With it the pointer-free design
  of the lists could be checked row by row.
* Lists 5 (`$D100`) and 7 (`$4280`) and the content of list 2 beyond 431 bytes
  were not read item by item; a table of (list, item) to text for P4 is
  not made.
* The text of d3 T16-T1E has never been seen in an image, so which screens use
  it and how it is chosen (by number from a list, or from a record buffer at
  `$F500`) is not known; T1B and T1C are the two tracks read into `$F500`.
* Whether the bank-1 or bank-2 code touches text by address was tested only on
  `Icf9ed653` (bank 2): `abs` `D488` and `DF09` to `$D27A` were not checked
  by hand and are not in `refs.tsv`.

### 2.8 After T18b: the stricter `textfind.py` (measured, 2026-12-15)

T18's hand check (2.1) found 12 of 30 rows wrong, so `textfind.py` was changed
(P3 T18b) and `strings.tsv` rewritten with `textfind.py write --loads`: `hi`,
`hiend` and `lo` need 8 characters and a space between two letters or two words;
a `pascal` length byte with printable bytes on both sides is not a length;
tracks that load downward (d1 T01, T02, T07-T10, T14, T17, T18, T1F-T21
by `loads.tsv`) are scanned in descending sector order (`+crossdown`); the 10
sectors of the `t9600` transform are skipped. The run added 32 rows and retired
137 (`refuted`, evidence `...,retired`); 1,306 rows are live (d1 52, d2 987, d3
264). The `d1:0F:07:1B` row (hand) is still the only row for the start of list
0: the first item begins with the length byte `$60` (a backquote), and the tool
rejects a list with ``` ` ``` in it. `Tools Menu`, `Place Mod` and `Next Quarter` are
now inside the `list` row `d1:0F:06:EA` (633 bytes, 74 items, runs into S05-S04),
`Rotate It` inside `hiend d1:0A:0E:C9` and `lo d1:0F:02:FB` (long `*` runs
broken by one odd byte, so not lists). **Second hand check**
(`random.Random(181)`, 5 rows of each of `hi hiend list lo pascal` and 5 more
from the rest, script and table in `WORK/t18b/draw.py`, `draw.txt`): 2 of 30
wrong, both `hi` rows in d1 T1F S09 (`CaFm6Caa6`, graphics bytes with bit 7
set); they and their identical neighbour `d1:1F:09:4C` are `refuted`. Two more
rows are leftover text of the authors (`LISTING Y`, `Campus Drive`). Known
weakness: 8 `pascal` rows in d3 T1D-T1E (for example `d3:1D:02:5A`) are real
text, but the length byte is the `*` that precedes it (`$2A`), not a length;
the text is right and its end is not. The old row at `d3:1D:02:59` (the `$09`
before `*Methane`) is gone.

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

All 264 sectors are in exactly one group. "Where" is every sector. Two
sectors that fell below 64 claimed bytes only after T18b and the T21 rebuild
are added (J gains d1 T18 S04; U is new); see 3.6 for the counts now.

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
| J | 6 | d1 T18 S02-S06,S08 | Speaker routine and its (probable) data, `$5600-$5DFF` | static (code), hypothesis (data) |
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
| U | 1 | d1 T02 S05 | The authors' assembler source (leftover), in the `L02` load image | measured |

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
* **J** (5 sectors, static (code), hypothesis (data)): S08 `sound_routine_5700` toggles `$C030`; S03, S04, S05, S06 `sound_data_5c00` (`$FF`-ended groups of bytes `$26-$5F`); S02 is `$FF` fill. S04 was added after the T21 rebuild: it has the same form as S03 (`49 5F 46 FF 9F 4C 55 55 ...`), and its `lo` rows were retired by T18b.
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
* **U** (1 sector, measured): d1 T02 S05 is source text of a 6502 assembler, lines with a length byte and `$0D` ends: `BYTECNT`, `TEMP`, `ACC` equates to `$50-$56`, `OFFSET Y ISORG-ISOBJ`, `; SIGNATURE CHECKER.` (`xxd`). Like the other authors' notes on d1 T00-T02 (section 2), it is leftover, not used by the game. Its short `lo` rows were retired by T18b, so it fell below 64 claimed bytes.

Sum: A 30, B 32, C 26, D 3, E 11, F 16, G 3, H 1, I 1, J 5 = 128 (d1);
K 27 on d2 plus L 4, M 1, N 1, O 1 = 34 (d2); K 4 on d3 plus N 5, P 8, Q 11,
R 5, S 5, T 64 = 102 (d3); 264 together. With J 6 and U 1 (added after T21),
266 sectors have been listed.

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

### 3.6 After the T21 rebuild (measured)

After T17b (the `t4000` transform), T18b (stricter `strings.tsv`) and the
T21 `coverage.py collect --rebuild`, 198 read non-uniform sectors have fewer
than 64 claimed bytes: d1 100, d2 0, d3 98 (list:
`.../p3-work/t21/unexplained-now.txt`). All 198 are in a group of 3.1:

| Group | Listed | Still under 64 claimed bytes |
| --- | --- | --- |
| A | 30 | 0 (claimed through `t4000`) |
| B, C, D, E, F, G, H, I | 32, 26, 3, 11, 16, 3, 1, 1 | all |
| J | 6 | 6 |
| K, L, M, O | 31, 4, 1, 1 | 0 (claimed as `record` by `tables.tsv`) |
| N | 6 | 5 (d2 T12 S0D is now claimed) |
| P, Q, R, S, T | 8, 11, 5, 5, 64 | all |
| U | 1 | 1 |

Sum: 0 + 93 + 6 + 0 + 5 + 93 + 1 = 198.

## 4. The mission disk and saving

Status: P3 (T17b), 2026-12-15. Each claim is marked **measured**, **inferred**
or **hypothesis** as above. Disk is `d3_mission.dsk`; `WORK` is `/home/kjaget/eos/p3-work`
(`$WORK/t17b` holds the probe output and scratch scripts). Sectors are
`disk:track:sector`, hex. The question this section answers: is d3 a clean new
mission or a saved game, and how does the game write it?

### 4.1 d3 against d2 (measured)

d3 T00-T03 (16,384 bytes) against the Research record of d2 (T00-T03): **1,058
bytes differ**, in four places and nowhere else. Every other byte of the
mission header, the nine planets, the 40 modules, the 16 technologies, the
shuttles and the four players (`New Player`, cash 200.0) is identical.

| Offsets | Count | d2 (Research) | d3 | Field | Why (4.3) |
| --- | --- | --- | --- | --- | --- |
| `0031` | 1 | `00` | `01` | mission header `flag_31` | the mission-disk routine stores 1 there just before it writes (`LDA #$01 / STA $4031` at `$6B56`) |
| `0043` | 1 | `37` (`7`) | `4D` (`M`) | fourth letter of the tag at `0040`: `EOS7` in d2, `EOSM` in d3 | the same routine stores `M` at `$4043` (`LDA #$4D / STA $4043` at `$6B46`) |
| `1A-1B` of each technology record (`221A`, `225A`, ..., `25DA`) | 32 | `0000` | `2604` to `283D` (9,732 to 10,301) | technology number near 10,000 | a random draw: another run of the same routine has other values (4.3) |
| `3C00-3FFF` | 1,024 | the mission text, `*`-delimited, then `FF` | all `00` | the tail of the record | the routine first fills `$7C00-$8FFF` with zero (`$6B09-$6B1D`), then writes; the text is not copied |

Technology `$2C` bytes are the same in d3 and in d2 record 0 (`14` in all 16),
and not the table `2,10,5,...` that the program has in RAM; the other fields
that a running game would change (cash, the four player names, module state,
`quarters` at `39`) are the same as in d2.

The other d3 tracks (measured, sector by sector against all three disks):

| d3 sectors | What | Same as |
| --- | --- | --- |
| T04 S00-S05 | uniform zero (`$8000-$85FF`) | part of the 70-sector write (4.3) |
| T04 S06 - T0E S05 | the 0 / 100 grid: 128 rows of 320 bytes (`144 x $64`, then `176 x $00`); 124 of the 128 rows are exactly that row; the others start at disk offsets `4620`, `4760` (T04 S06, S07) and `6E20` (T06 S0E) and hold other small values, and one is in the zero area before the grid | only on d3 (no sector of d1 or d2 equals them, except d3's own repeats) |
| T0E S06-S0E | `New` string, then the sprite sheet of 3.4 (group P) | only on d3; **not written by the game** (4.3), so it is what was on the disk before the game wrote it (inferred) |
| T14 | a byte-for-byte copy of RAM `$E000-$EFFF` taken when the mission is made (measured: 0 bytes differ in the snapshot of 4.2), including the mission text read to `$E400` | S04 equals d2 T03 S0C (the mission text sector) and S05 equals d2 T03 S0D-S0F; S08, S09 and S0B-S0F equal d1 T09 S07, S06 and S04-S00 (the plain code of `$6800-$6FFF` as moved to `$E800-$EFFF`); S00-S03, S06, S07, S0A only on d3 (S0A is the part of the routine that the program patches at run time) |
| T0F-T13, T15-T22 | the overlay parts and bitmaps (T0F-T15 read at load, 3.1 groups Q-T) | not written by the routine (4.3); original disk content |

### 4.2 Fresh or played (inferred from the measured differences)

**d3 looks freshly created, not played.** The reasons, strongest first:

1. **The state at the moment of writing equals d3.** In `eos` (and the other
   recordings) the game makes the mission disk itself, once, at frame 4072 on
   (4.4). A snapshot at the first `JSR $0B04` of that routine (`--snapshot-at=EB71`)
   holds RAM `$4000-$85FF` and `$E000-$EFFF`. Compared with d3 T00-T04 S05 and
   T14: **26 bytes differ in 17,920** (exactly the sixteen technology numbers at
   `1A-1B`, which are drawn at random; Section 4.1) and **0 bytes differ in the
   4,096 of T14**. So d3 *is* what this routine writes, with a different random
   draw. (measured)
2. **The only changes from the template are the ones the routine makes**:
   tag letter `M`, flag byte 1, the technology draw and the zero fill of the
   tail (4.1). No player has played: names `New Player`, cash 200.0 (`07D0`),
   the price tables and the 20 commerce flags equal d2. (measured)
3. **No byte that a save writes is in a saved state.** Saving (4.3) packs the
   Goodies toggles into mission-header bytes `1A-1B` (`$401B` is replaced by
   a value made of the bits 0, 1 and `$10`; `$401A` by 0 or 2). In d3 byte `1B` is `CC`, the template value
   (d2 records 0-6: `CC EF DF EF EF EF EF`), which no save could leave. (inferred from the code at `$EC27`, `$EC06`)
4. The paged store T04 S06-T0E S05 is the template written by the routine
   (4.1). A game being played writes blocks back (4.4) and the rows would
   differ from the template; 124 of 128 rows are the template. (inferred)

Not shown: whether a saved game looks different in the places a played game
changes. Nothing is on d3 that proves what a played game looks like.
The date of the file is unknown; it may well have been made by the same
routine at the cracker's or the publisher's machine. The tag `EOSM` and the byte at
`$4043` agree with the code, so d3 is a mission disk made by the game. The
manual (PDF p.2: boot the game and "create a mission disk" with the Command
Summary Card; PDF p.6-7, Goodies: "Save Game: Saves mission data on your mission
disk. Each mission disk can only hold data for the current mission") and the menu agree.

### 4.3 How the game writes a disk (measured, code read in the images)

All disk I/O is the RWTS of d1 T0D, loaded at `$0800-$17FF`: parameter block
`$0B00` drive, `$0B01` track, `$0B02` sector, `$0B03` command (1 read, 2 write),
buffer `$50/$51`, entry **`$0B04`**. For command 2 it prenibbles with `$08ED` and
writes the data field with **`$0856`** (`D5 AA AD`, 342 six-and-two nibbles,
`DE AA EB`); `nib62-write` (`sigs.tsv`) is its translate table at `$0A28`. The address
field writer for formatting, `$6400` (label `rwts_write_address_field`), is **not**
called in any recording. Bytecode reaches the RWTS through op `0F` (`0F track
sector command n page`: n sectors, stepping the sector, buffer page + 1 each
time; routine `$9BCA`, call at `$9BE2`) and op `27` (`27 block command`: ten sectors
at `$8600`, block 0 at `d3:04:06`, i.e. sector number 70 + 10 x block).

There are three writers (the rows give disk coordinates of the code, which is the
same plain code on d1 T09 and in d3 T14; the RAM address is `$6x00` before it is moved to `$Ex00`):

| Writer | Code | What it writes | In the recordings |
| --- | --- | --- | --- |
| **Make the mission disk** | `$EA9E-$EBA5` (d1 T09 S05 +9E to S04 +A5; d3 T14 S0A-S0B). Entered once, with the op pointer `$E0 = $98F4`, whose op byte is `5C` (the mission list, `Missions..`) | clears `$7C00-$8FFF`, writes the 144-byte `$64` row, stores the records, sets `$4043 = M` and `$4031 = 1`, then: one sector `T00 S00` from `$4000` (direct `JSR $0B04` at `$EB71`); op `0F 00 00 02 46 40`: **70 sectors `T00 S00 - T04 S05` from `$4000` to `$85FF`**; op `0F 14 00 02 10 E0`: **16 sectors `T14 S00-S0F` from `$E000`**; then op `27 n 02` for `n` = 15 down to 0: **16 blocks of 10 sectors `T04 S06 - T0E S05`, from `$8600`** | yes: 247 sector writes per run (1 + 70 + 16 + 160) |
| **Save Game** (op `5D`) | `$EBA6-$EC05` (d1 T09 S04 +A6 to T09 S03 +05; d3 T14 S0B-S0C); reached by `BRK 5D 00 FF` at `$AD35`, the handler of menu item 8 of the Goodies screen | sets `$4031-$4035` from `$04` and `$920C-$920F`, calls `$EC27` (packs the toggles into `$401A-$401B`), stores the work records (`12 01`, `12 03`, `12 06`, `12 07`, `12 08`), then op `0F 00 00 02 46 40`: **the same 70 sectors, `T00 S00 - T04 S05` from `$4000`**, and `27 n 02` with `n` = the value of zero-page `$3C` (the resident paged block, ten sectors at `$8600`); it does **not** write T14 and does not rewrite all 16 blocks | **never**: op `5D` does not occur in any of the seven traces |
| **Paged store** (ops `3F` and `27`) | `$9C03` (op `3F n`; seen in the traces): when the block of record `n` is not the resident block `$3C`, runs `27 n 02` with `n` = zero-page `$3C` (write the old block back, unconditionally) then `27 new 01` (read the new one) | one block of ten sectors, `T04 S06 - T0E S05`, from `$8600` | yes, in `eos_menu_1, 4, 5, 6` from about frame 32,000: four blocks, 40 sectors, starting at `T04 S06`, `T06 S0E`, `T09 S06` and `T0B S0E` |
| **Archive / disk copy** | `$6D77-$6DD5` (d1 T09 S02 +77): sets `EOS` and `N` at `$F540-$F543`, writes that sector to `T00 S00` of drive 1, then loops over a table of track numbers (`00 1F 1B 17 13 0F 0B 07 03` at `$6D16`) with op `0F` read (command 1) and write (command 2) of 64 sectors at `$5000-$8FFF` | tracks of a disk copy | never (inferred: the menu items `Archive Disk`, `I Need A New Disk`) |

The disk type tag is checked by `$6CEF`: it reads `T00 S00` into `$F500` and
compares `$F540-$F542` with `EOS` and `$F543` with `table[$E020]`, where the
table at `$6C3A` is `4E 2A 4D 37` = `N * M 7` (`New`?, `*`?, `Mission`,
`archive 7`?). So `EOSM` is a mission disk and `EOS7` the archive (inferred
from the table and the two disks; the meaning of `N` and `*` is a guess).

### 4.4 What the recordings do (measured)

`tools/re/rerun.py ... eos -- --probe=decoded/eos/kb/analysis/disk-write.probe
--probe-out=OUT` prints one line per sector write. All seven recordings that
were probed (`eos`, `eos_menu_1, 2, 3, 4, 5, 6`; the `eos_menu_1` run was made
under the name `eos_menu_0` with the old key file, relabelled 2026-12-15; `eos_no_color_bw_select` has no key file and stops at
the colour question) **write to d3** (drive 2, after the
`F9` swap), in the emulator's copy of the disk; the image file is never changed
(`check-disks.sh` still gives three `OK`). The first write is at frame 4072 and
the last of the 247 by frame 6724, so it is part of the start-up the key file
performs: after `F9` (frame ~3,645) it presses RETURN in the mission list,
which (inferred) selects the mission, and `$EA9E` is entered with the op pointer
at the `5C` list. `eos_menu_1, 4, 5, 6` add 40 sector writes after
frame 32,000 (paged-store write-backs, in the menus; the same blocks).
The probe does not change the run: `--hash-frames` of 20,000 frames of `eos`
with and without it are identical (`cmp`).

| Writes | Sectors | RAM | Caller |
| --- | --- | --- | --- |
| 1 | `T00 S00` | `$4000` | `$EB74` (`JSR $0B04` at `$EB71`) |
| 70 | `T00 S00 - T04 S05` | `$4000-$85FF` | op `0F`, `$9BE5` |
| 16 | `T14 S00 - S0F` | `$E000-$EFFF` | op `0F` |
| 160 | 16 blocks of `T04 S06 - T0E S05` | `$8600-$8FFF` each | op `27` via op `0F` |
| (40) | four blocks, `eos_menu_1, 4, 5, 6` only | `$8600-$8FFF` each | op `27` |

**Consequence for earlier results.** In a session the `d3` that is read after frame
4072 is the one the game has just written. T04-T0E and T14 read at B7-B13
(`notes/boot.md`) are partly the game's own writes; the writes are the same bytes as
the file except for the technology draw, so the loads and the claims do not change.

### 4.5 A save recording for P4 (not made here)

No save is in any recording (op `5D` is never run). To see a real save
(for P4; `a2emu` windowed, a person records the keys): boot as `eos.keys` does
until the mission list, choose Research, play one or two turns (so the cash and the
quarter change), open **Goodies** (the menu with `EOS Bank`, `Trade Mods`,
`Trade Tech`, `Trade Cash`, `Shuttles`, `Sponsors`, `Ads`, `Sound`) and choose the
ninth item, `Save Game` (the list text ends `Sound*Sa*`; the code takes item 8 as op
`5D`; inferred), then leave. Replay it with
`disk-write.probe`: the expected lines are 70 writes `T00 S00 - T04 S05` from
pages `40-85` (caller `$9BE5`) and ten writes from page `86` for block `$3C`, and
no `T14` write. To get the saved bytes, a snapshot at the first `$9BE2` after the
op `5D` list (or a probe that prints `hash($4000,$85FF)` when `$0B03 == 2`) and
a comparison with d3 T00-T04 S05 gives every field a played turn changes (quarter,
cash, the toggles in `1A-1B`, the bytes `31-35`). The files are not touched by the
emulator, so the snapshot is the only way to see the data.

### 4.6 HGR page 2 (measured)

`$4000-$5FFF` is the second hi-res page, but **the game never shows it**:

* Instructions: in all three disks and in the decoded block of 3.2, the only
  instructions that touch the video switches `$C050-$C057` are at `$407A-$4083`
  (`LDA $C050`, `$C052`, `$C054`, `$C057`), `$4259` (`LDA $C050`) and `$42C7` (`LDA
  $C051`): graphics, full screen, **page 1 (`$C054`)**, hi-res, and text. Nothing
  reads or writes `$C055`, and nothing calls the Monitor HGR2 routine
  (`$F3D8`) or any `$F3D4-$F3F6` address. No indexed access to `$C054/$C055` exists in the 377 RAM images
  (`.ram` and the language-card `.lc` files); the one `$C055` hit in
  `I1ab8870c` (`eos` frame 472) is the raw, still coded bytes of d1 T07 S0D
  (`AD 55 C0` at file offset `+59`; the same place decodes to `AD 50 C0`), never executed (no `X` flag).
* Run time: `--snapshot-frames` at 3,819 frames of each recording (every 7th
  frame to 20,000, then every 499th to 500,000) records `vid_control` (a2io bit
  `A2_VC_PAGE2` = 4). Over `eos` and `eos_menu_1, 2, 3, 4, 5, 6` (3,819 snapshots
  each) and `eos_no_color_bw_select` (2,938; it has no key file): **the bit is set in none of the 29,671
  snapshots**. Values seen: `01` text (frames 7-217), `00` lo-res graphics
  (392-630), `09` text on (1,904-2,030), `08` hi-res page 1 (everything from frame 224).
* Limits: a sample cannot show a page flip that lasts less than the gap (7 frames);
  with the static result, the code has no instruction that could cause one.

So the state record at `$4000` and the coded block are not on screen at any
sampled time. (Same text in `notes/code-map.md` section 8.)

### 4.7 What is not known

* How a played game differs: no save was ever made (4.5).
* What `$04` (stored into `$4031` by a save), `$920C-$920F` (into `$4032-$4035`) and
  the header's `N` and `*` disk tags are. (hypothesis: the bytes `$920C-$920F` are the part numbers of the ops
  `0C-0F`, i.e. which overlay was in memory)
* Who exactly calls `$EA9E` (no `JSR` or `JMP` to it exists in any image;
  the probe shows it is entered while op `5C` runs) and what op `69` of the op
  table (`$EA9E` in `analysis/brk-ops.txt`) is.
* Whether T0E S06-S0E and the other tracks that nothing writes were put on the disk by
  the publisher or are leftovers of the mastering (they hold a sprite sheet).
