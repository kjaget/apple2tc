# EOS: where the code and data are, and how far the P2 claims can be trusted

Status: P2 (T14), 2026-12-14. Written from the T13 run: the 378 images of
`images.tsv` (377 of them with access flags; the first, `eos` frame 1, has none), the access flags, the reach, dispatch, gaps and
datafind outputs of the 17 `steady` and `final` images, and the
knowledge base as T13 committed it. Each claim is marked **measured** (from
the images, the access flags, the disk bytes or a tool's output) or
**inferred** (my reading of measured data), as in `notes/boot.md`.

Addresses are CPU addresses in the image named. "Icf9ed653" is the largest
`steady` image (`eos_menu_2`, frame 32325), used throughout unless another
is named. Disk coordinates are `disk Ttrack Ssector` in the `.dsk` file's
order, as in `sectors.tsv`.

## 1. Summary

* **The program is a bytecode machine called through `BRK`** (measured). The
  `BRK` handler at `$9300` reads op codes and their arguments from the bytes
  after the `BRK`, up to `$FF`, and calls a 6502 routine for each. Ops `$40`
  and up are in language-card overlays, loaded on demand from d3. This
  explains the `BRK`s that the EOS README counts, and the repeated d3 bursts
  into `$E000` of `notes/boot.md`. Section 3.
* **Ten pages of resident code (`$9600-$9FFF`) are stored encoded** on d1 T07
  (measured): every even byte is XORed with a counter. They cannot be
  projected onto the disk by content. Section 4.
* **The code claims are far below the code that ran** (measured). `access.tsv`
  has 6,422 executed bytes (`X` or `x`) on d1 and 3,191 on d3; `claims.tsv`
  has 2,388 and 44 `code-obs` bytes. Reach ran only on the 17 `steady` and
  `final` images. The d3 overlays run during loading, in `settle`, `pre` and
  `periodic` images (244 images have `X` flags in `$E000-$FFFF`, none of them
  steady or final), so their code never becomes a claim.
* **`table` and `text` claims are mostly wrong; `code-obs` is right; the
  static code claims are right where they come from executed code, and wrong
  where they come from `ptrtab` seeds** (measured on a hand-checked sample,
  section 5). `text` rows cover 70,745 bytes; all claim rows together cover
  116,044 (a byte may be in several rows).
* `keys.tsv` was not written: `dispatch.py keys` found no keyboard compares in
  any image (all 34 outputs are empty). Section 7.

## 2. The disks, by track

From `sectors.tsv` (classes after T13's `classify`), `loads.tsv` (where the
sectors land, all recordings) and the checks of this note. "Class" counts are
the T13 classes; see section 5 for how far `text` and `data` can be trusted.

### d1 (boot)

| Tracks | Lands at | What it is | How known |
| --- | --- | --- | --- |
| 00 | main `$0800-$BFFF`, high RAM `$F000+` | Boot and disk code. S05 is disk read and seek code in the style of DOS 3.3 RWTS; S0C its motor and nibble tables; S04 a 6-bit prenibble buffer copy of S0C | measured: disassembly of disk bytes (S05, S0C); 252 of 256 bytes of S04 equal S0C's shifted right by 2. S04, S05, S0C never appear in a snapshot |
| 01-02 | `$A000-$BFFF` (early) | Mixed code and data, overwritten later | T13 classes `mixed`, `text` |
| 03-04, 06, 11-13, 15-16, 19-1E, 22 | - | Not read in any recording | `sectors.tsv` |
| 05 | - | 16 identical sectors (`$36 $00` / `$37 $00` pairs). Read in burst B4, never in RAM | measured; inferred: not program data |
| 07 S09-S00 | `$4600-$4FFF`, then `$9600-$9FFF` | Resident code, encoded (section 4) | measured |
| 07 S0A-S0F, 08-0B | `$4000-$8FFF` | Not examined in P2 beyond the T13 classes (`loaded`, `text`, `mixed`) | - |
| 0C S05-S02 | `$9000-$93FF` | The `BRK` op tables and handler (section 3) | measured |
| 0C S01-S00 | `$9400-$95FF` | Resident code | measured: `X` flags, exact match |
| 0D-0E | `$0800-$1FFF` | T0E S04 and S03 (at `$1B00-$1CFF`): 16 icons, 14 by 16 pixels, 32 bytes each | measured: `view.py png` at 2 bytes per row |
| 0F, 10 | `$2000-$3FFF` early; T10 SF-S0 also `$A000-$AFFF`, T0F SF-S4 `$B000-$BBFF` in the steady images | Resident code (`$A000-$BBFF`) | measured: content search of the steady image's pages |
| 14 | `$6000-$6FFF` | 4 KB, half the bytes `$00`, many with bit 7 set. Not a bitmap at 32 or 40 bytes per row. Unknown | measured (not identified) |
| 17 S0B-S0C | `$8300-$84FF` | Mostly `$D5 $AA` alternating (a solid colour on the hi-res screen) | inferred: graphic; hypothesis |
| 18, 1F-21 | `$5000-$5FFF`, `$7000-$7FFF`, `$2000-$3FFF` | Not examined in P2 | - |

### d2 (archive)

The disk is **seven records of five tracks** (measured, from `loads.tsv`):
tracks `00 05 0A 0F 14 19 1E` land at `$4xxx`, the next track of each at
`$5xxx`, the next at `$6xxx`, the next at `$7xxx` (with a few sectors into
high RAM `$E000-$FFFF`), and the fifth is mostly not read. The record's third
track, sector 06, holds 16-byte names: Enterprise, Columbia, Challenger 7,
Discovery, Atlantis, ... (measured, in all seven records). The copies of
sectors S02-S05 of that track at `$6200-$65FF` differ from the disk only at
offsets `$2C`, `$6C`, `$AC`, `$EC` (measured: one byte per 64-byte record).
d3 T00-T03 have the same layout (names in T02 S06), and T00-T02 land at the
same addresses; T03 is not located (measured). Inferred: d2 is an archive
of seven saved states (or scenarios) in the format of d3 T00-T03, and the
program loads one into `$4200-$74FF`.

No byte of d2 was executed (measured: no `X` flag in `access.tsv`).

### d3 (mission)

| Tracks | Lands at | What it is | How known |
| --- | --- | --- | --- |
| 00-03 | `$4200-$6FFF` (T03 not located) | One record in the d2 format | measured (layout, names) |
| 04-0D | `$8000-$8FFF` (T04, T06) or not located | Mostly long runs of `$64` and `$00`. T13 classed them `text` because a run of `d` counts as letters; that is wrong. Unknown data (inferred: a map or grid of values) | measured: disk bytes |
| 0E | not located | Read, never found in a snapshot | measured |
| 0F-15 | high RAM `$E000-$EFFF` | The `BRK` overlay parts `$0F`-`$18` (section 3): code executed during loading | measured: `X` flags in 244 images; part numbers in `$9200` |
| 1B-1C | high RAM `$F000+` | Partly located | `loads.tsv` |
| 1F-22 | high RAM `$E100-$EBFF` (`eos_menu_2`, frames 16242-16484) | Located by the dense pass 2a snapshots, but no image of pass 2b holds them: overwritten before the next image frame | measured |
| 16-1A, 1D-1E | - | Not read | `sectors.tsv` |

## 3. The `BRK` handler (T14 step 2)

### What it does (measured, disassembly of Icf9ed653 and its `X` flags)

* The IRQ/BRK vector at `$FFFE` in language-card high RAM is `$9300` in 371
  of the 378 images; the other 7 are the earliest (`eos` before frame 592),
  where it is `$FFFF`.
* `$9300`: pushes A, X, Y; saves the pointer `$E0/$E1` on a small stack
  (`$E0,X` with X = 2 × `$36`, then increments the depth `$36`); pulls Y, X, A,
  P into `$94-$97 + 4 × $36`; pulls the return address and subtracts 1, so
  `$E0/$E1` points at **the byte after the `BRK`**.
* Loop at `$932F`: `LDA ($E0),Y`; if it is `$FF`, stop; else `JSR $937A`, then
  add Y to `$E0/$E1`. So **after a `BRK` comes a list of op codes with their
  arguments, ended by `$FF`**, and each op routine returns in Y the number of
  bytes it used.
* At the end (`$9349`) it skips the `$FF`, pushes that address and the saved
  P, restores A, X, Y, pops its stack level and returns with `RTI`. **The
  return address is adjusted**: execution goes on after the `$FF`.
* `$937A`, op A: Y = 2A. If A ≥ `$80`, jump through the current overlay
  table, `($32),Y`. Else if `$9100,Y` is 0, the routine is the word
  `$9000,Y`. Else `$9100,Y` is an overlay number N (`$0C`, `$0D`, `$0E`):
  if `$9101,Y` is not 0 the overlay is not in memory and the code at `$9399`
  loads it (it writes the part number `$9200,Y` into the arguments of a
  `BRK` call at `$939F`, op `$0F`, and clears the flags of every op of that
  part); then the page `$93E3+N` and the bank `$93E7+N` (0: bank 1 by
  `$C08B`, else bank 2 by `$C083`) give the table, `($32),Y`. The routine is
  entered by `JMP ($0034)` with Y = 1.
* Overlay `$0C` is in language-card bank 1 (`$D000-$DFFF`), `$0D` in bank 2,
  `$0E` in high RAM at `$E000`. Each op of `$0E` has a part number `$0F`-`$18`
  in `$9200,Y`.
* Op routines may themselves begin with a `BRK` call (op `$05` at `$96A5`:
  `BRK $30 ...`): the handler is reentrant through `$36`.

Inferred: the "part" loads are the bursts B8-B13 of `notes/boot.md`, which
read d3 T10-T15 into `$E000-$EFFF` again and again; the loader is op `$0F`.

### `--inline-call` cannot describe it (measured)

`reach.py --inline-call` takes a JSR target and a fixed count of inline bytes.
A `BRK` is not a JSR, and the count is not fixed: it is the length of the op
list up to `$FF`, and `$FF` may also be an argument byte. So no
`--inline-call` file was made. `reach.py` already stops at a `BRK` and does
not trace the bytes after it (its `brk-return` rows), which is correct here.
The code after a list is reached in the images through its own `X` flags.

### What was recorded

* `analysis/brk_ops.py` reads the tables above from an image and writes, per
  image and bank, the address of every op routine in memory;
  `analysis/brk-ops.txt` is its output for the 17 images (14 have the handler
  and the final table; 3 do not and give no rows). 2,062 rows: 1,764 resident
  (main), 112 bank 1, 126 bank 2, 60 high RAM.
* `labels.tsv`: `brk_handler`, `brk_op_dispatch`, `brk_op_table_main`,
  `brk_op_overlay`, `brk_op_part`.
* The `$9000` table on disk (d1 T0C S05) is an earlier form: 118 of its bytes
  differ from the table in the steady images, and match the table in image
  I1ab8870c (`eos` frame 472) (measured). The program rewrites it after it
  moves the `$9600` code. 27 of the 63 resident op routines were not reached
  by T13's reach in Icf9ed653.

### Re-running T13 steps 9-10 with these seeds (measured)

Three runs on the same 17 images, with `coverage.py collect` into scratch
copies of this knowledge base:

| Run | Seeds and dispatch | Icf9ed653 static bytes (bank 1 / 2) | bad ops (bank 2) | code bytes on d1 / d2 / d3 | `table` bytes |
| --- | --- | --- | --- | --- | --- |
| C | no `BRK` seeds; `indirect`, `rts` | 917 / 858 | 2 | 2,595 / 14 / 83 | 0 |
| B | `BRK` seeds; `indirect`, `rts` | 4,971 / 3,830 | 3 | 4,951 / 14 / 991 | 0 |
| A | `BRK` seeds; `indirect`, `rts`, `ptrtab` (T13's step 9 as written) | 5,684 / 4,532 | 177 | 6,626 / 7,080 / 5,830 | 98,291 |

B and C start from empty P2 claims; A is merged into the T13 claims, as
`collect` adds and never removes. The `BRK` seeds alone add about 3,000
static bytes in the largest image and about 900 code bytes on d3 (the high-RAM
op routines), with one more bad op. `ptrtab` then adds 700 more static bytes,
174 bad ops, 7,066 "code" bytes on d2 (which never executes anything) and
93,000 `table` bytes, and `classify` changes 517 sectors. Run A's claims were
**not** merged into this knowledge base: by the sample of section 5 most of
what `ptrtab` adds is wrong, and plan rule 9 says a wrong claim is worse than
an unclaimed byte. `claims.tsv` is still T13's.

## 4. Sectors that did not project (T14 step 4)

`collect` reported 111,145 claimed image bytes that map to no disk sector.
A page-by-page search of all 378 images for every read, non-uniform sector
(full 256 bytes, odd bytes only, even bytes only, any 64-byte quarter) gives
(measured):

| Disk | found whole | odd bytes only | even bytes only | a quarter only | nowhere |
| --- | --- | --- | --- | --- | --- |
| d1 | 262 | 17 | 0 | 10 | 4 |
| d2 | 389 | 24 | 0 | 2 | 4 |
| d3 | 327 | 5 | 1 | 16 | 85 |

"Found whole" in some image does not mean the bytes the program uses are
there: d1 T07 is found whole (raw, just after it is read) but the code that
runs is the decoded form.

**The counter-XOR encoding** (measured). d1 T07 S09, S08, ..., S00 become
`$9600-$9FFF`: odd bytes are copied, and the byte at each even address is
XORed with a counter k. k counts 1, 2, ..., L, then restarts at 1 with L one
larger. At `$9600`, k = `$1F` and L = `$27`; at the end of `$9FFF`, L = `$40`.
Decoding the ten disk sectors with this rule gives the bytes of image
Ie77921dd (`eos` frame 14894) at `$9600-$9FFF` in 2,470 of 2,560 places; the
other 90 are in pages `$96`-`$9C` and are variables inside the code that the
program writes. The decode happens at `$4600-$4FFF` (frame 592: pages
`$46`-`$4B` decoded, `$4C`-`$4F` not yet) and the result is moved to `$9600` by
frame 938. **For P3 or later:** project claims in `$9600-$9FFF` back to d1
T07 through this rule; until then those 2,560 bytes of executed code have no
disk claims.

The other groups (measured, cause partly inferred):

* **d2 records (24 "odd bytes only")**: T02, T07, T0C, T11, T16, T1B
  S02-S05 land at `$6200-$65FF` with one byte changed per 64-byte record
  (offsets `$2C`, `$6C`, `$AC`, `$EC`). Inferred: a status field that the
  program sets after loading. Not an encoding.
* **d1 T05 (16 "odd bytes only")**: chance. The sectors are 128 `$00` bytes at
  odd offsets, and match any page with zeros at odd offsets.
* **d3 T1F-T22 and part of T1B, T1C (85 "nowhere")**: located by pass 2a at
  `$E100-$EBFF` in `eos_menu_2`, but overwritten before any pass 2b image
  frame (section 2). A timing gap in the image frames, not a transformation.
* **d3 T02 S03-S05, T0E S07-S0E**: `absent` in `loads.tsv` and nowhere in an
  image. Not explained.
* **d1 T00 S04, S05, S0C**: the RWTS code and tables (section 2); never in a
  snapshot. Inferred: used only before the first snapshot that could hold
  them, then overwritten.

## 5. Hand check of the claims (T14 step 1)

33 claims in 27 rows (rows 25 and 27 are 4 claims each), checked by disassembling the bytes in the image (and the code
around them) or reading the disk bytes. "Right" means the bytes are what the
claim says.

| # | Kind | Where (image or disk) | Bytes | Verdict | Why |
| --- | --- | --- | --- | --- | --- |
| 1 | code-obs | d3 T11 S03 `B1` | `00` | right | an executed `BRK` in an overlay part |
| 2 | code-obs | d1 T10 S04 `1C-30` | `ADC $F291` ... | right | executed |
| 3 | code-obs | d1 T0C S01 `66-7D` | `SBC #$48` ... | right | executed |
| 4 | code-static | Icf9ed653 `$934D-$934E` | `INC $E1` | right | carry arm of the handler |
| 5 | code-static | `$9399-$939F` | overlay load, ends in `BRK` | right | the not-in-memory arm of `$937A` |
| 6 | code-static | `$9A10-$9A13` | `JSR $4314`; `RTS` | right | taken arm of the executed `BEQ` at `$99E3` |
| 7 | code-static | `$4314-$4318` | `"les to deliver modules"` | **wrong** | text; reached by `JSR $4314` from 6. `$4200-$74FF` holds other contents at other times |
| 8 | code-static | `$6F6D` | `$64` | **wrong** | reached by a `JSR $6F6D` decoded from the text of 7 |
| 9 | code-static | `$0FBE-$0FBF` | `LDX $42`, then illegal `$0C` | **wrong** (probably) | fall-through of a loop at `$0FBC` into an illegal opcode; reach keeps the bytes before a bad op |
| 10 | code-static | `$92A8` | `$00` in the zero part of `$9200` | **wrong** | seed from `ptrtab` |
| 11 | code-static | `$96A6-$96A7` | argument bytes of `BRK $30` | **wrong** | `ptrtab` seed one past the table entry `$96A5` |
| 12 | code-static | `$A057-$A0A4` | from the middle of `LDA ($E0),Y` | **wrong** (start) | `ptrtab` seed one past the table entry `$A056`; later bytes are real code |
| 13 | code-static | `$0914-$0929` | boot-sector nibble decoding code | right bytes, wrong path | reached by `JSR $0920` decoded from spaces at `$F590`, a `ptrtab` seed |
| 14 | code-inferred | `$0901-$0911` | boot code, from the operand of `LDA $0800,X` | right (start off by 2) | - |
| 15 | code-inferred | `$9D9B-$9DA7` | `LDY #$3F` ... `JMP $9E3D` | right | - |
| 16 | code-inferred | `$A7A6-$A7A8` | `LDY #$03`; `RTS` | right | end of an op routine (returns Y = 3) |
| 17 | code-inferred | I0bd3b087 `$ABFF-$AC27` | `BPL` / `CMP #$AA` disk read | right (start mid-instruction) | - |
| 18 | code-inferred | I0bd3b087 `$A100-$A112` | `LDA $C0EC` / `CMP #$D5` | right | - |
| 19 | code-inferred | I1a93baf4 `$0A0A-$0A1C` | `CLD`; `JSR $0A1D` ... | right (start mid-instruction) | - |
| 20 | code-inferred | Icf9ed653 bank 1 `$D5C3-$D5C9` | `STA $82` ... `RTS` | plausible | not checked further |
| 21 | code-inferred | Icf9ed653 bank 1 `$1716-$1718` | `BPL` to the next byte; `RTS` | **wrong** | data (`$7F $74 $71` ...) |
| 22 | code-inferred | I0bd3b087 `$BDBD` | `RTS` | **wrong** | one byte inside a table `$50 $54 $58 $5C $60 $64 $68` |
| 23 | code-inferred | I1ab8870c `$79EF` | `RTI` | **wrong** | one byte inside data |
| 24 | code-inferred | I1ab8870c `$2FFF-$303D` | starts in text (`"tion"`) | doubtful | `$3003` on may be code |
| 25 | table | d1 T02 S0D, T0F S0E, T0A S06, T0A S08 (4 rows) | `$FF`, `$00` fill, sparse words | **wrong** (4 of 4) | `ptrtab` split tables on fill |
| 26 | text | d2 T02 S06 `41-49` | `Atlantis` | right | - |
| 27 | text | d2 T21 S01 (2 rows), d1 T10 S09, d1 T07 S02 | `dddd...`, code bytes | **wrong** (4 of 4) | a run of `$64` passes the letter test; code bytes in high ASCII |

(Rows 25 and 27 are 4 claims each; the `table` and `text` claims were drawn
with `random.Random(14)` from `claims.tsv`.)

**What makes the wrong claims** (measured from the cases above):

1. **`dispatch.py ptrtab`.** It finds split and word tables in zero page,
   the stack, the text screen and fill bytes (Icf9ed653: "tables" at
   `$0000-$0041`, `$01F8-$01FF`, `$0631-$0665`), and its seeds are off by
   one for the `$9000` word table, whose entries are the addresses themselves.
   Every `ptrtab`-derived claim in the sample is wrong. Run A of section 3
   shows the scale.
2. **`reach.py` follows a call into a region with no `X` flags in the
   image** and claims what is there now (7, 8). In EOS the buffer
   `$4200-$74FF` holds data in one phase and code in another.
3. **`reach.py` keeps the bytes before a bad op** (9): a path that runs into an
   illegal opcode is evidence that the path is not code.
4. **`gaps.py` claims 1- and 2-instruction candidates** (21-23) on a single
   cross-reference, which in data is often a coincidental word.
5. **`datafind.py strings`** counts any 4 bytes with 3 letters, so fill
   (`$64` = `d`) and high-ASCII code bytes pass.

The `code-obs` claims are reliable. The static claims are reliable where the
path starts at executed code and stays in bytes that executed in the same
image. The `table` and `text` claims are not reliable and should not be used
for sector classes until 1 and 5 are fixed; most `text` and `data` classes of
T13 rest on them (for example all of d3 T05-T0D).

## 6. The largest unclaimed ranges (T14 step 3)

The T13 report's top 40 are all whole d1 sectors (measured, `coverage.txt`):

| Sectors | What it probably is | How known |
| --- | --- | --- |
| T00 S04 | 6-bit prenibble buffer, a copy of S0C shifted right by 2 | measured: 252 of 256 bytes; label `nibble_buffer_6bit` |
| T00 S05 | Disk read and seek code (RWTS style) | measured: disassembly; label `rwts_read` |
| T00 S0C | RWTS delay code, motor and nibble tables | measured: disk bytes; label `rwts_tables` |
| T05 S00-S0F | The same 256 bytes 16 times; never in RAM | measured; inferred filler; label `track05_filler` |
| T07 S01 | Encoded resident code (`$9E00` after decoding) | measured; label `encoded_code_9600` |
| T0E S03-S04 | 16 icons, 14 × 16 pixels | measured; label `icons_14x16` |
| T14 S00-S0F | 4 KB at `$6000-$6FFF`; not a bitmap at 32 or 40 bytes per row | unknown |
| T17 S0B-S0C | Hi-res colour patterns (`$D5 $AA`) | inferred; label `hires_colour_data` |

None of these has an access flag in any image. The other T07 sectors are not in
the list only because some of their bytes have false `text` claims.

## 7. Keys and dispatch tables

* **Keys** (measured): the keyboard is read at `$93FE` (`LDA $C000`;
  `EOR #$80`; `BMI`; `STA $03`; `BIT $C010`), and `$93FE` is the code after
  the `BRK` at `$93F7` and its list `$2F $00 $00 $00 $10 $FF` at `$93F8`
  (P3 T15 trace: IP `$93F8`, USED 5, depth 1). Op 08 compares `$03` with a
  12-byte key table: `CMP $9766,X` at `$97C7` (P3 T20, measured; the one
  `CMP #$80` at `$98C5` is separate). So the main menu's key alphabet is known;
  see `notes/bytecode.md`, section 4. `dispatch.py keys` does not see table
  compares, so `keys.tsv` does not exist. (Plan section 3.5 defines it, but no
  tool writes it to the knowledge base.)
* **Dispatch tables** (measured): the `BRK` op tables of section 3:
  `$9000` (words), `$9100` (overlay and flag), `$9200` (part), the
  overlay tables at `$D080-$D0FF` in each language-card bank and at
  `$E080-$E0FF` for the high-RAM part in memory. `dispatch.py indirect`
  rejected the `JMP ($0034)` at `$938F` and `$93EC` because the pointer is
  written in the interval, which is correct: the target is the op table entry.
  No `rts` table was found.

## 8. What is not known

* What the bytecode ops do; the argument length of each op (needed to trace
  the bytecode and to find the code after each list statically).
* d1 T14 (`$6000-$6FFF`), d1 T08-T0B, T18, T1F-T21 beyond their load
  addresses; d3 T04-T0D (the `$64`/`$00` data).
* Why d3 T02 S03-S05 and T0E S07-S0E are never found in an image.
* ~~The meaning of the byte at offset `$2C` of each 64-byte d2 record.~~ It is the
  per-technology share (`notes/data.md` 1.3; `notes/manual-differences.md` section 4).
* Which screens the code belongs to.

**HGR page 2 is never shown (measured, P3 T17b).** `$4000-$5FFF` is the second
hi-res page, and the state record and the decoded block live there, so this was
checked. No instruction in the three disks, the decoded block of section 4 or the 377
memory images touches `$C055`, and none calls the Monitor HGR2 routine `$F3D8`;
the display set-up at `$407A` uses `$C054` (page 1). In 29,671 snapshots (every
7th frame to 20,000, then every 499th, of eight recordings) the page-2 bit of
`vid_control` is never set (hi-res page 1 from frame 224). Details and the commands
in `notes/data.md` section 4.6. So `$4000-$5FFF` is memory, not screen.

## 9. For the next phase

* Run `reach.py` on every image with `X` flags, at least for the claims of
  kind `obs`, so that the d3 overlays and the loading code get `code-obs`
  claims; `access.tsv` already shows they ran.
* Fix or turn off `dispatch.py ptrtab` (rule 1 of section 5) and the letter
  test of `datafind.py strings` (rule 5), then rebuild `claims.tsv` from empty
  and re-run `classify`: `collect` only adds, so the wrong rows of T13 stay
  until the file is rebuilt.
* Project `$9600-$9FFF` back to d1 T07 through the counter-XOR rule.
* Read the bytecode: the op list after each executed `BRK` is in the images,
  and the op routines are in `analysis/brk-ops.txt`.
