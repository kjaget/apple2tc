# EOS: disk and store ops (P4 T7)

Status: P4 T7, 2026-12-15. Each claim is marked **observed** (a probe, trace or
image shows it), **inferred** (read from code or data) or **hypothesis**.
Scratch: `/home/kjaget/eos/p4-work/t7`. Images are in `p4-work/work`; image
`Icf9ed653` holds the resident code, `I02ce945b` the code of `$EA9E`. The disk
keys are `disk:track:sector`, hex; the routines at `$9600-$9FFF` are coded on
disk (`t9600` in `transforms.tsv`), so a label key there names the coded bytes.

## 1. Summary

* Every disk op ends in the RWTS entry `$0B04` with the parameter block
  `$0B00` drive, `$0B01` track, `$0B02` sector, `$0B03` command (1 read, 2
  write). The ops never set `$0B00`.
* **Part `P`** (the overlay window `$E000-$EFFF`) is **track `P` of the mounted
  mission disk, sectors `00-0F`**: the loader list at `$939F` is
  `0F P 00 01 10 E0`. Parts used are `$0F-$18` and `$1F`.
* **Data block `b`** (0-15) is the ten sectors starting at sector number
  `70 + 10 b` (`track = (70+10b) div 16`, `sector = (70+10b) mod 16`), read or
  written at `$8600-$8FFF`. Row (record) `n` of 0-127 is in block `n>>3`.
  `$3C` in `27 $3C 02` is the zero-page cell, not a block number.
* The checksum at `$920B` is `$32`. It is read once, in the make-mission
  routine; it is not a part number. `$EF00 ^= $BA00` is a temporary mask that
  is undone; no `transforms.tsv` row.

## 2. The ops

All lengths are from `ops.tsv`; the routines are in the resident `$9400-$BBFF`
(image `Icf9ed653`, disassembled).

### 0F `track sector cmd n page` (length 6; `$9BCA`) (observed)

Copies the first three arguments to `$0B01-$0B03`, `n` to a counter at `$9BC9`,
`page` to `$51` (`$50` = 0). Then `n` times: `JSR $0B04` (on carry it repeats
the same sector, forever), `page+1`, `sector+1`; at sector `$10` it sets sector
0 and `track+1`. Returns Y = 6. Command 2 writes; the same op is both read and
write. Callers seen in `disk-write.probe` output: `$9BE5` (after `JSR $0B04`).

* Part load (the list at `$939F`, patched at `$93A1` with the part from
  `$9200,Y`): `0F P 00 01 10 E0`: track `P`, sector 0, read, 16 sectors, pages
  `E0-EF` (observed in `eos.trace`: parts `10 11 13 14 15`; bursts B8-B13 in
  `notes/boot.md`).
* Make mission disk: `0F 00 00 02 46 40` (70 sectors `T00 S00 - T04 S05` from
  `$4000`) and `0F 14 00 02 10 E0` (part `$14`, 16 sectors from `$E000`)
  (observed, `notes/data.md` 4.3).
* Block I/O: the nested `0F tt ss cc 0A 86` made by op 27.

### 27 `block cmd` (length 3; `$9C31`) (observed)

`$3C` = block (the resident-block number). X = block; the loop at
`$9C41-$9C5A` runs `block+1` times adding 10 to a sector starting at track 3
sector `$0C`, so sector number `70 + 10 block`. It then runs the list
`0F track sector cmd 0A 86` (ten sectors, page `$86`, so `$8600-$8FFF`) and
returns Y = 3. Examples: block 0 is `T04 S06`; 4 is `T06 S0E`; 8 is `T09 S06`;
12 is `T0B S0E`; 15 is `T0D S0C`. Block `b` ends in the sector before block
`b+1`; block 15 ends at `T0E S05`.

### 3F `n` (length 2; `$9C03`) (observed; the row meanings are inferred)

Row `n` (0-127) is in block `n>>3`, row `n&7` in the block. If `n>>3` differs
from `$3C`: `27 <$3C> 02` (write the resident block back, unconditionally),
then `27 <n>>3> 01` (read the new one). Then `11 07 n` and `11 08 (n&7)`:
op 11 kind 7 copies 20 bytes from `$7C00 + 20 n` to `$F460`; kind 8 copies
from `$8600 + $140 (n&7)` (the 320-byte row; code at `$9D22`, `$9EE2`, `$9EFD`)
(inferred; the `$F460` and `$8600` values are in the disassembly). Returns Y = 2.

Seen: `eos_menu_1, 4, 5, 6` write four blocks after frame 32,000: 0, 4, 8, 12
(`T04 S06`, `T06 S0E`, `T09 S06`, `T0B S0E`), and `$3C` holds 4, 8 or 12 in 110
of 436 images, 0 in 319.

### 0E `a b` (length 3; `$9BB3`) (hypothesis)

`$3E = a`, `BIT $C0E9` (motor on), then `JSR $BC03` with A = b until the
result is Z, then `BIT $C0E8` (motor off). Six calls, once each, at `$4097-$40AE`
in the start-up list: `(a,b)` = `(20,20) (30,21) (60,14) (80,17) (50,18)
(70,1F)`. `$BC03` is `JMP $BF00` only in the early images `I0bd3b087`,
`I1ab8870c`, `I3612df6f`, `Id195c12b`, `Ie7fe2daf` (d1 T02 S03, S00); later the
text overwrites it, so op 0E cannot be used after start-up. It is a disk
positioning op; the `$BF00` code was not read further.

### 3E (length 3; `$9D52`) (observed)

See section 4.

## 3. Part and block names

Table: block or part, disk sectors, RAM.

| Name | Disk (d3 unless said) | RAM | How seen |
| --- | --- | --- | --- |
| part `P` (`$0F-$18`, `$1F`) | `T<P> S00-S0F` | `$E000-$EFFF` | observed (`0F P 00 01 10 E0`) |
| part `$14` | `T14 S00-S0F` | `$E000-$EFFF` | a copy of the RAM made by `$EA9E` (`data.md` 4.1); ops `5A-5D, 61, 63, 6F, 7A` |
| state | `T00 S00 - T04 S05` | `$4000-$85FF` | observed (70 writes) |
| block 0-15 | sector `70+10b` + 10: block 0 `T04 S06`; 4 `T06 S0E`; 8 `T09 S06`; 12 `T0B S0E`; 15 `T0D S0C - T0E S05` | `$8600-$8FFF` | observed 0, 4, 8, 12 and all 16 at make |
| row `n` 0-127 | block `n>>3`, row `n&7` of 320 bytes (`d3 T04 S06 - T0E S05` is `128 x 320`) | `$8600 + 320 (n&7)` | inferred |
| record `n` | `T04 S00-S05` area of the state block, 20 bytes each | `$7C00 + 20 n` | inferred (op 11 kind 7) |

Parts per op (the table `$9100,Y` = `0E`, part `$9200,Y`, `Y = 2 op`, image
`Icf9ed653`): `0F`: ops `6A-6E`; `10`: `60 62`; `11`: `64-68`; `12`: `42 49
4A`; `13`: `5E`; `14`: `5A-5D 61 63 6F 7A`; `15`: `69`; `16`: `72`; `17`: `70
73`; `18`: `71 76 77`; `1F`: `4C`. Ops `40-48, 4D-4F` are overlay `$0C`, `50-57,
59` overlay `$0D`; `4B` has part 0; `5F` has type `FF`.

Not part of the table: `$9200-$927F` for ops `00-3F` is not a part list (values
`55 11 44 22 ...`; read by `$9399` and `$93A9` only when `$9100,Y` is nonzero),
so `bytecode.md` section 4's "part number of op 05" for `$920B` is wrong, and
`data.md` 4.3's `27 $3C 02` is op 27 with the value of zero-page `$3C`.

## 4. `$EF00 ^= $BA00` (op 3E) (observed)

`LDY #0; EOR $BA00,Y into $EF00,Y; DEY; BNE` for 256 bytes, then `LDY #3`.
Both arguments are ignored. Probe (installed at `$9D52` and `$9D60`, `eos`):

| Call | ip | `$EF00` before | `$EF00` after | `$BA00` |
| --- | --- | --- | --- | --- |
| 1 | `$40A3` | `601C44CCFCC18D71` | `123607A391B1F805` | `722A436F6D707574` |
| 2 | `$40A8` | `123607A391B1F805` | `601C44CCFCC18D71` | `722A436F6D707574` |

The `$EF00` bytes before call 1 are `d3 T14 S0F` (and `d1 T09 S00`); `$BA00` is
`d1 T0F S05` (`*Computer*Class...`). Op 3E is called only twice and brackets
op `7A 32` (`$40A6`): the page is masked during that op and restored. Net
result: identity, so RAM equals the disk; **no `transforms.tsv` row** (no
decoding check is possible: RAM never holds the transformed bytes except for
the span of op 7A). Why (hypothesis): the page is hidden from the code of op
`7A`, or it is a tamper check of the resident page; not shown.

## 5. The checksum at `$920B` (observed, inferred for the use)

* Made by `$43E0-$43EC` (start-up, `d1 T07 S0C +E0` coded): X is `$FF` from the
  loop above it; `CLC`; `ADC $4000,X` for X = `$FF` down to 1 (byte 0 is not
  added); then `SBC $9000,X` for X = 0, `$FF`..1 (256 bytes; no `SEC`, the carry
  chains); `STA $920B`. So it covers `$4001-$40FF` (the start-up code in the
  decoded block) and the resident op table `$9000-$90FF`, modulo 256.
* The value is `$32` (probe at `$43EC` on `eos`: A = `$32`; the same sums
  computed from a snapshot at `$43EC` give `$32`; `$920B` is `32` in every image
  after start-up: 424 of 436; the others are `03` before the sum is made (6) and `FF` (6, images taken before the table is built)).
* The only reader is `$EB8C` in `$EA9E` (make mission disk): `LDA $920B; CMP
  #$32; BEQ`; otherwise `DEC $921A`, which is a number variable (op `2D` reads
  it at `$8747`). It never failed in the recordings (inferred: no effect).
  Nothing else references `$920B` in any image (all absolute operands
  `$91F8-$9215` in main and language-card RAM were searched).
* Related: `$920C-$920F` are stored from `$4032-$4035` at `$E99E-$E9B0` and
  written back to `$4032-$4035` by the save routine (`$EBAB-$EBC0`).

## 6. For T8: rows for `ops.tsv`

| op | name | class | confidence | evidence |
| --- | --- | --- | --- | --- |
| 0E | disk_position | disk | hypothesis | `$9BB3`; six calls at `$4097-$40AE` in `eos.trace`; `$BC03` is `JMP $BF00` in early images; notes/storage.md 2 |
| 0F | sector_io | disk | observed | `$9BCA`; `disk-write.probe` caller `$9BE5`; `0F P 00 01 10 E0` at `$93A0` in `eos.trace`; notes/storage.md 2 |
| 27 | block_io | store | observed | `$9C31`; `27 b 02` at `$EB9C` x16 and the nested `0F tt ss cc 0A 86` at `$9C5D` in `eos.trace`; sector = 70 + 10 b |
| 3E | xor_page | other | observed | `$9D52`; probe at `$9D52/$9D60`, table in notes/storage.md 4 |
| 3F | load_row | store | observed | `$9C03`; `3F n` at `$B815`, `$D264` in `eos.trace`; writes of blocks 0,4,8,12 in `eos_menu_1,4,5,6` |

## 7. Not known

* What `$BF00` does and what the `(a, b)` of op 0E mean.
* Why op 3E masks the page around op `7A 32`.
* What `$921A` is for; what the Goodies save writes (no recording has op `5D`).
* Which drive the part loads read when only d1 and d2 are mounted (`$0B00`
  is set at `$AD8F`, not read).

## 8. How to see it again

* Writes: `tools/re/rerun.py --kb decoded/eos/kb --a2run $A2 d1=.. d2=.. d3=..
  eos -- --probe=decoded/eos/kb/analysis/disk-write.probe --probe-out=OUT`.
* Op 3E: a probe `pre`/`post` on `$9D52` and `$9D60` printing
  `peek8($EF00..$EF07)` and `hash($EF00,$EFFF)` (`--frames=6000`).
* Checksum: `--snapshot-at=43EC` (8000 frames of `eos`) and the sum above.

## 9. Limit of the emulator: disk writes are lost (observed for the effect, static for the code)

* Code (static): `lib/a2io/disk2.c` `access_switch` case 0xC stores a byte only when
  `$C08C` is written. The game, like standard DOS, stores with `STA $C08D,X` and then
  reads `$C08C,X`, and real hardware shifts out on either access.
* Effect (observed): in `a2emu`, `a2run` and `a2mcp` nothing the game writes to disk
  survives. A New Game that clears all 128 station bodies on the mission disk changes
  0 of its sectors (P12 T7 and its check). In-game saves and station body blocks that
  are not resident come back as they were on the disk image.
* Files and captures it touches: point `end` of the captures `computer-plan7-m00` and
  `computer-q1-m00` shows station bodies of the pristine disk (`eos-settle-replay`
  skips them there). Old root states hold left-over modules in station rows 0, 1 and 32.
* Not fixed in P12 (user decision, 2026-12-21). A fix would store on any access in write mode.
