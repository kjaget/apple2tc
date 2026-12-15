# EOS: the `BRK` bytecode, first reading

Status: P3 (T20), 2026-12-15. Written from the seven interpreter traces of T16
(`eos`, `eos_menu_1` (run under the name `eos_menu_0` before the key fix; relabelled 2026-12-15), `eos_menu_2`-`eos_menu_6`, 500,000 frames each; 36.6 M
op lines), `ops.tsv`, the memory images of the P3 work directory (mainly
Icf9ed653, `eos_menu_2` frame 32325), disassembly of the op routines, and two
probe runs: `analysis/interp-trace.probe` (T15) and
`analysis/interp-read.probe` (this task). Each claim is marked **measured**
(from a trace, a probe, an image or the disassembly of bytes that ran) or
**inferred** (my reading of measured data), as in `notes/boot.md`. Addresses
are CPU addresses in Icf9ed653 unless another image is named. Ops are
written in hex.

## 1. Summary

* **Every op has a fixed length** (measured): in 36.6 M executions of 84 ops,
  each op always used the same number of bytes, whatever its arguments. No op
  has a count byte, a terminator or a sub-op that changes its length. Lengths
  are 1 to 10 bytes (op byte included); `ops.tsv` `len_min` is the rule.
* **There is no control flow inside an op list** (measured). No op routine
  ever changed the bytecode pointer `$E0/$E1` (all 36.6 M ops of the seven
  recordings checked), no op returned a length other than its fixed one, and no
  op routine writes the saved registers that the handler restores before
  `RTI`. Every `flow` mark in `ops.tsv` (59 ops) is the end of a list: the byte
  after the op is `$FF`, and the next op at that depth is in another list.
  Lists are straight-line "macro calls"; all decisions are 6502 code between
  `BRK`s, which reads the results the ops leave in memory.
* **The program is a menu machine** (measured). Op 08 is the main loop. It
  reads the keyboard or joystick, moves a selection box between up to 12
  "slots" (rectangles with a grid of cells, set by op 09), and on Return or
  `G` runs `BRK <op> 01 FF`, where `<op>` is the slot's handler op. The
  handlers are 2-byte "screen" ops: `<op> 00` draws a screen and sets its
  slots, `<op> 01` acts on the selected slot `$66` and cell `$67`.
* **The key alphabet is fixed** and lives in a 6502 table at `$9766`, not in
  bytecode (measured): ←/`J`, ↑/`I`, →/`K`, ↓/`M` move, Return/`G` select,
  Space/`W` go to the next slot. A screen's "alphabet" is therefore its slots
  and their handler ops (op 09 arguments), plus a few 6502 tests of `$03`
  (`G` versus Return as a step size).
* **Text** (measured): op 18 draws the length-prefixed string at an address
  given in its two argument bytes; ops 14 + 15 draw item *n* of a
  `*`-separated list chosen by number from a table of 8 lists at `$9F18`.
  Checked against the screen at `eos_menu_2` frame 32325 (section 5).

## 2. The op list format

From `notes/code-map.md` section 3 (measured there) and this task:

* A list is `BRK`, then ops, then `$FF`. Each op is one op byte followed by a
  fixed number of argument bytes. The handler at `$9300` runs the ops in order
  and resumes the 6502 code after the `$FF`.
* The routine of op A is entered with `Y = 1` and `$E0/$E1` pointing at the op
  byte, so the first argument is `($E0),1`. It returns the length in Y
  (measured: every routine read ends in `LDY #n` or a loop `CPY #n`).
* Ops `$00-$3F` are resident (`$9400-$BBFF`); `$40-$4F` are overlay `$0C`
  (language-card bank 1), `$50-$5F` overlay `$0D` (bank 2), `$60-$7F`
  overlay `$0E` (high-RAM parts at `$E000`, loaded on demand by op 0F).
* **Op routines nest**: many routines are themselves 6502 code with `BRK`
  lists inside (op 0B *is* a list, `$99BD`). The handler keeps a pointer and
  saved registers per depth (`$36`; depths 1-6 occur, measured).
* **Arguments are often patched at run time** (measured, many places): the
  6502 code stores a value into an argument byte of a list just before running
  it. Examples: `$98F4` (the op of the selection call), `$93A1` (the overlay
  part), `$9C20`, `$AAC8`, `$B502`, `$D5B8`. So the bytes of a list on disk
  are not always the bytes that run; P4 must read the code around a list.
* A list never ends early: `$FF` is only a terminator where an op byte is
  expected, and appears freely inside arguments.

## 3. Lengths and control flow

### Lengths (measured)

All 84 ops in `ops.tsv` have `len_min = len_max`. The distinct argument sets
per op (from `$WORK/interp-instances.tsv`) show that this is not a lack of
variety: for example 16 (853 instances, 801 argument sets), 11 (604 sets),
02 (375 sets), 01 (209), 14 (195), 2C (118) are all of one length. The
routines read agree (section 7). So **0 ops are variable, 84 fixed**. The
lengths of untraced resident ops, from their code: 04 = 3, 05 = 2, 07 = 2;
op 08 never returns, so it has no length (inferred: it is never followed by
anything that runs).

### Control flow (measured)

* `interp.py`'s rule marks an op `flow` when the next op at the same depth is
  not at `IP+USED`. Over all seven traces, for every such case of every op,
  the byte at `IP+USED` is `$FF` (inside the 8 traced bytes, or, for ops 09
  and 0A, which are 10 and 9 bytes long, in the memory images: 16 distinct
  places, all `$FF`). Script: `$WORK/t20/flow.py`, `flow2.py`.
* `interp-read.probe` saves `$E0/$E1` per depth when an op is called (`$9337`)
  and compares when it returns (`$933A`). In all seven full recordings no op
  moved it ("moved" lines: 0; 36.6 M ops, 4-5 M per recording). The run's
  `--hash-frames` for `eos` equals T16's run without a probe.
* No op routine writes `$94-$97,X` (the saved Y, X, A, P), and the handler
  restores all four before `RTI`. So an op cannot steer the 6502 code through
  the flags or registers either; results go through memory (inferred from the
  code; e.g. op 2F leaves its number in `$F7`, and `$43BE` reads it).

So the answer to "which ops are jumps, calls or returns" is: **none in the
bytecode**. What the bytecode has instead:

| Op | What it does to the flow | How known |
| --- | --- | --- |
| 08 | the main loop; never returns; calls a handler op per selection | measured (probe), section 4 |
| handler ops (31, 33, 35, 37, 3A, 3B, 40-48, 50, 56, 5B, 5C, 64-66, 6B, 6E) | called by 08 as `BRK op 01 FF`; may call other screens' `op 00` | measured (probe `S` lines) |
| any op | may run nested lists (a call one depth down) | measured (trace depths) |
| 0F (and 0E, 27) | disk reads; 0F loads the overlay parts | inferred (code) |

Op 08 is entered once, by `JMP ($9010)` (op 08's table entry) at `$43EF` in
the start-up code at `$4200-$43FF` (image I17ea75be), with `SP = $FF` and
depth 0 (measured: `$WORK/t20/menuentry.probe`, and no other reference to
`$975C` in any image). Just before, `$43E0-$43EC` sums the pages `$4000` and
`$9000` into `$920B` (the part number of op 05 in the `$9200` table): a
checksum that breaks op 05 if the code is changed (inferred).

## 4. The input loop, the slots and the keys

### Reading the input (measured: code, probe)

`$93F7` is `BRK 2F 00 00 00 10 FF` (a random number below 16) followed by:
`LDA $C000; EOR #$80`; if a key was pressed, `$03` = the key in 7-bit ASCII,
strobe cleared, `$69 = 0`. Otherwise `$03 = $80` plus the two button bits
(`$C061`, `$C062`), the paddles (`$C064`, `$C065`) move a pointer `$00`
(x, 0-255) / `$02` (y, 0-$B8) and `$69 = 1`. Op 08 calls `$93F7` at the top
of each pass (`$975C`).

### The slots (measured: code; probe for slot and cell values)

`$96FC` holds 12 slots of 8 bytes, set by op 09 (`09 s x y w h dx dy grid op`):

| Byte | Meaning |
| --- | --- |
| 0, 1 | x, y of the first cell (pixels; x 0-255) |
| 2, 3 | width, height of a cell |
| 4, 5 | step to the next column, to the next row |
| 6 | grid: (columns-1) << 4 \| (rows-1) |
| 7 | handler op; `$FF` = slot off |

Op 0A sets the current box and `$66`/`$67`; op 0B draws it (op 02 is an XOR
rectangle, so drawing twice erases). Ops 0C and 0D turn slots 10 and 7-9 off.

### The key table (measured)

Op 08 compares `$03` with the 12 bytes at `$9766` (`CMP $9766,X`, `$97C7`);
the action is `X / 2`:

| X/2 | Keys (hex) | Action |
| --- | --- | --- |
| 0 | `08` ←, `4A` J | column - 1; past the edge, the slot in `$9772` |
| 1 | `0B` ↑, `49` I | row - 1; past the edge, the slot in `$9772` |
| 2 | `15` →, `4B` K | column + 1; past the edge, the slot in `$977D` |
| 3 | `0A` ↓, `4D` M | row + 1; past the edge, the slot in `$977D` |
| 4 | `0D` Return, `47` G | select: `BRK <byte 7 of the slot> 01 FF` (`$98F3`) |
| 5 | `20` Space, `57` W | next slot in the order of `$9788` |

(Slot 10 wraps inside its own grid instead of leaving it.) A joystick button
also selects; the pointer selects the slot cell under it. Any other key is
ignored by op 08 and the loop goes on. Lower-case letters are not in the
table.

`interp-read.probe` over the seven recordings: keys matched `0D` (1,695),
`4D` M (1,355), `49` I (234), `4B` K (141), `57` W (114), `4A` J (24),
`15` → (6), `08` ← (3), each at the index above; keys `4C` L, `51` Q, `3B` ;
were not matched (141 times). `0B`, `0A`, `47` and `20` are in the table but
no recording sent them (inferred to work the same).

Three handlers test `$03` themselves after a selection (measured, code
`$D5A4`, `$DC35` bank 2, `$E4DC` high RAM): `$82` (button 1) or `G` gives a
step of 10 or 100 for a "Chrg Up"-style value, Return a step of 1. So `G`
and Return are not quite the same key.

### The main menu (measured: probe, image I02ce945b)

The first menu after the television question is drawn by `5B 00` (routine
`$E932` in a high-RAM part): the list at `$E938` prints list 0 items 01
"Start A..", 0A "New Game", 0B "Old Game", sets slot 7
`09 07 C7 1E 4A 08 00 09 01 5B` (x `$C7`, y `$1E`, cell 74 × 8, rows 9
apart, 1 column × 2 rows, handler 5B) and selects its first cell. With only
slot 7 on, the key alphabet is: ↑/`I` and ↓/`M` (New Game / Old Game),
Return/`G` (choose: `5B 01` with `$67` = 0 or 1), Space/`W`, ←/`J`, →/`K`
(stay in slot 7). In `eos_menu_2` Return chose cell 0 (`S select slot=7
cell=00 op=5B`). The mission list that follows (handler 5C, slot 7, names
from `$F500`: Research, Dry Dock, Shuttle!, Mars Rescue, Lunar Base, Space
Colony, Search Life) is moved with `M` and chosen with Return (`cell=02` =
"Shuttle!", then "Loading Shuttle!" is drawn). The television question
("(C) COLOR / (B) B & W", list 7 at `$4280`) is printed by ops 14/15 but its
key is **not** read by op 08 (no `K` line before it); which code reads `C`
or `B` is not known.

## 5. Text output

### The ops (measured: code; probe for 14, 15, 16, 17, 18, 19, 1F)

| Op | Bytes | What it draws |
| --- | --- | --- |
| 16 | `16 xlo xhi y` | sets the text position: x in pixels (0-279), y the top row |
| 17 | `17 xlo xhi dy` | x as 16, y = y + dy |
| 18 | `18 lo hi` | the length-prefixed string at hi:lo, from the text position |
| 19 | `19 lo hi` | the same, right-aligned at x |
| 1C | `1C lo hi` | the same, centred on x |
| 3C | `3C lo hi` | the same, with a new line if it does not fit |
| 14 | `14 list item` | copies item *item* of list *list* to `$0FC0` (no drawing) |
| 15 | `15` | draws `$0FC0` |
| 1F | `1F list item` | draws a list item word by word, wrapping (`BRK 17 0E 00 09`) |
| 1A, 1B, 1D, 1E, 3D | `lo hi [n]` | a big-endian number in decimal (1B, 1E with one decimal, "20.0"); drawn by a nested 18 or 19 from `$A129` |
| 23 | `23 n` | an icon (14 × 14) at the text position |

All drawing goes through `$9FA4`: a proportional hi-res font with glyph
indexes at `$FC00,X`, widths at `$FC80,X` and 8-byte glyphs from `$FD00`;
at most `$5D` characters (then `$5D` = `$FF`).

A string is named in two ways (measured):

* **By address** (18, 19, 1C, 3C): mostly a record buffer filled by op 11:
  `$F3C0` (the current module's name), `$F500`, `$F000`, `$F440`, `$F460`;
  and `$A129` (a number just formatted).
* **By list number and item number** (14, 1F): the word table at `$9F18`
  gives 8 lists of `*`-terminated items:

| List | Address | Contents (Icf9ed653) |
| --- | --- | --- |
| 0 | `$B81B` | the interface words, 91 items (`$00`-`$5A`): "Select A New ", "Start A..", ..., "Tools Menu" (`$40`), ...; list 1 follows directly (d1 T0F S07 offset `$1B`, inferred from the T0F load) |
| 1 | `$BB3C` | station classes and module kinds: "Free Form", "Class 2", ... |
| 2 | `$BC07` | messages: "What Space Station?", "A new station license costs 250$", ... |
| 3 | `$0200` | a buffer (`$FF` in this image) |
| 4 | `$F500` | a buffer (a record here) |
| 5 | `$D100` | language-card text (overlay `$0C`/`$0D`), e.g. "Use L Qtr", "Charging" |
| 6 | `$E100` | high-RAM part text, e.g. "Trade..*Trade With..*Up*Down*" (d3 T0F S01) |
| 7 | `$4280` | start-up text: "What type of*Television?*(C) COLOR*(B) B & W*" |

### The checked example (measured)

`eos_menu_2`, run to frame 32325 (the frame of image Icf9ed653) with
`interp-read.probe`. The screen (`view.py hgr --image Icf9ed653 --addr 2000`)
shows a module screen with "Solar Collector" at the top left of the panel and
"tools Menu" in the right-hand list. The last text lines of the probe:

```
T 3132 ip=D490 op=18 ptr=F3C0 x=07.0 y=12 n=15 'Solar Collector'
T 3172 ip=B35C op=15 ptr=0FC0 x=64.1 y=73 n=10 'Tools Menu'
```

* `$D490` holds `18 C0 F3` (instances file): op 18 with the address `$F3C0`,
  the module work buffer, whose length byte is `$0F` and text "Solar
  Collector" (image). Drawn at x = 2 × `$07` = 14, y = `$12` = 18: the panel
  title.
* `$B359` holds `14 00 40 15`: item `$40` of list 0 is "Tools Menu" (count
  of `*` from `$B81B`), drawn by the 15 at `$B35C` at x = 2 × `$64` + 1 =
  201, y = `$73` = 115: the bottom of the right-hand list. (The font draws
  some capitals as lower case: "tools", "Goodies View".)

All 42 strings drawn after the selection that opened this screen are on it,
at matching places (checked by eye on the picture): "Select A New " + "Module", "Tools", "Goodies",
"View", the ten module names (cut to 13 characters by `$5D`), the numbers.

## 6. Records and numbers (inferred: code)

* **Op 11** `11 kind index` copies record *index* of a kind into a work
  buffer; **op 12** `12 kind` copies the buffer back. Kinds: 0 a 512-byte
  block `$4000+512i` → `$F000`; 1 a 64-byte record `$5400+64i` → `$F3C0`
  (the module table of `tables.tsv`, d3 offset `$1400`); 2 4 bytes
  `$5E00+4i` → `$F47C`; 3 64 bytes `$6200+64i` → `$F400` (technologies); 4
  16 bytes `$6600+16i` → `$F440`; 5 20 bytes `$67EC+20(i+1)` → `$F450`; 6
  `$280` bytes from a table at `$9ECB` (`$7200`, `$7480`, `$7700`, `$7980`:
  players) → `$F000`; 7 `$140` bytes `$84C0+$140(i+1)` → `$F280`; 8 20 bytes
  `$7BEC+20(i+1)` → `$F460`. The index is kept in `$11, $0B, $0E, $0D, $10,
  $0F, $05, $07, $06` for kinds 0-8.
* **Ops 28-2F** are a 32-bit big-endian calculator: A = `$F4-$F7`, B =
  `$F8-$FB`. 28/29/2A/2B add, subtract, multiply, divide A by a 4-byte
  constant; 2C loads A from memory (`2C lo hi n`: n+1 bytes, big-endian), 2E
  stores it, 2D loads B and applies one of add, subtract, multiply, divide
  (its fourth argument); 2F gives a random number below a 4-byte constant.
  This matches the big-endian, scaled-by-10 numbers of the state record
  (`notes/data.md`); the number print ops 1B/1E show one decimal.
* **Graphics**: 00 colours, 01 fill, 02 XOR, 03 frame, 20-22 a module
  picture built into `$0680` and drawn, 23 icons, 26 a block copy to the
  screen; 06 a tone.

## 7. The ops so far

Length = bytes including the op byte (measured from the traces for all
traced ops; from the code for 04, 05, 07). "How" is how the name is known:
P = probe (`interp-read`), C = reading the routine, - = not named.

| Op | Len | Name | How | Op | Len | Name | How |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 00 | 2 | set_colours | C | 20 | 3 | build_picture | C (hypothesis) |
| 01 | 7 | fill_rect | C | 21 | 3 | draw_picture | C (hypothesis) |
| 02 | 7 | xor_rect | C | 22 | 3 | draw_picture_colour | C (hypothesis) |
| 03 | 8 | frame_rect | C (hypothesis) | 23 | 2 | draw_icon | C |
| 04 | 3 | (not traced) | C | 24 | 3 | - | |
| 05 | 2 | (not traced) | C | 25 | 3 | print_quarter | C (hypothesis) |
| 06 | 4 | tone | C | 26 | 7 | blit | C (hypothesis) |
| 07 | 2 | (not traced) | C | 27 | 3 | - (disk) | |
| 08 | - | menu_loop | P | 28-2B | 5 | add/sub/mul/div_imm | C |
| 09 | 10 | set_slot | P | 2C | 4 | load_a | C |
| 0A | 9 | set_selection | C | 2D | 5 | op_mem | C |
| 0B | 1 | show_selection | C | 2E | 4 | store_a | C |
| 0C | 1 | clear_panel_c | C (hypothesis) | 2F | 5 | random | C |
| 0D | 1 | clear_panel_d | C (hypothesis) | 30-3B | 2 | screen handlers | P (31, 33, 35, 37, 3A, 3B); C (39 menu_bar) |
| 0E | 3 | disk_0E | C (hypothesis) | 3C | 3 | print_str_wrap | C |
| 0F | 6 | read_sectors | C | 3E | 3 | - | |
| 10 | 7 | copy | C | 3F | 2 | - | |
| 11 | 3 | load_record | C | 40-48, 4C | 2 (46, 4C: 1) | overlay `$0C` ops; 40-42, 44, 45, 47, 48 handlers | P |
| 12 | 2 | store_record | C | 50-5E | 2 (59: 1) | overlay `$0D` ops; 50, 56 handlers; 5B start menu, 5C missions | P |
| 14 | 3 | get_list_item | P | 60-7A | 2 (62: 6, 67: 3) | high-RAM part ops; 64-66, 6B, 6E handlers | P |
| 15 | 1 | print_item | P | | | | |
| 16 | 4 | text_at | P | | | | |
| 17 | 4 | text_at_down | P | | | | |
| 18 | 3 | print_str | P | | | | |
| 19 | 3 | print_str_right | P | | | | |
| 1A, 1B, 1D, 1E | 4, 3, 4, 3 | print_num* | C | | | | |
| 1C | 3 | print_str_centre | C | | | | |
| 1F | 3 | print_item_wrap | P | | | | |

`ops.tsv` has the argument layout of each op in its `comment` column.
`ops.tsv` only has rows for ops that the traces saw, so 04, 05, 07, 08 and
34 are described only here.

## 8. Zero page

`vars.tsv` (23 rows): the interpreter (`$E0` op pointer, `$E2-$EB` saved
pointers, `$36` depth, `$32` overlay table, `$34` routine, `$3D` overlay,
`$98-$AF` saved registers), the input (`$00`, `$02` pointer, `$03` input,
`$69` source, `$66`, `$67` selection, `$6A`, `$6B` row and column), the text
(`$58` string, `$5A`, `$5B`, `$5C` position, `$5D` maximum) and the calculator
(`$F4`, `$F8`, `$FC`). `observed` rows rest on the probes; the others on the
code.

## 9. Corrections to earlier notes

* `notes/code-map.md` section 7 says no 6502 code compares `$03` with key
  constants and that the compares are probably bytecode arguments. Both are
  wrong: the compare is `CMP $9766,X` at `$97C7` (a table compare, which
  `dispatch.py keys` does not look for), and the bytecode has no compare op.
  The README's `keys.tsv` paragraph repeats the claim. Not edited in T20.
* `strings.tsv` row `d1:0F:07:1A` (`pascal`, 97 bytes) is the start of list
  0, which begins one byte later (`d1:0F:07:1B`) and is a `*` list of 91
  items, followed directly by lists 1 and 2 (inferred from the RAM image and
  the T0F load).

## 10. Open questions for P4

1. **The handler ops' selection code.** Each screen op (`xx 01`) decides
   on `$66`/`$67` in 6502 code. Reading these (resident 30-3B, overlay
   40-5F, parts 60-7F) gives each screen's actions. The slot definitions
   (op 09) give their layout; a table of screens → slots → handlers is the
   next step and is what P6 needs as "key alphabets".
2. **Patched arguments.** List every place where code stores into a list
   (`STA` into the bytes after a `BRK`), so a static list reader knows which
   arguments are not constants.
3. **Overlay ops** `$40-$7F`: only their lengths are known; routines of 42,
   4C, 5A-5E, 60, 62, 6F, 7A are not in the analysed images. 34 (a menu-bar
   handler) and 05, 07 never ran.
4. **The `C`/`B` television key** is not read by op 08; find the reader in
   `$4200-$43FF`.
5. **Op 11 kinds** 0, 2, 5, 7, 8: which arrays of the state record they are
   (`tables.tsv` has the modules, technologies, shuttles, players).
6. **Ops 0E, 27, 3E, 3F** (disk and the `$EF00`/`$BA00` page XOR) and the
   checksum into `$920B`: how the parts and the data blocks are named on disk.
7. A static list reader: with the fixed lengths of `ops.tsv` every executed
   list in the images can be decoded (`$WORK/t20/listdis.py` does this for one
   address); it needs the overlay that is mapped when the list runs.

## 11. How to see it again

```
KB=decoded/eos/kb
tools/re/rerun.py --kb $KB --a2run $A2 d1=... d2=... d3=... eos_menu_2 \
  -- --frames=32325 --probe=$KB/analysis/interp-read.probe --probe-out=OUT
python3 tools/re/view.py hgr --image $WORK/work/Icf9ed653 --addr 2000 --out s.png
```

The full runs (500,000 frames, about 35 s each) of the seven recordings with
this probe are in `$WORK/t20/read-*.txt`. Scratch scripts used above
(`dis.py`, `listdis.py`, `flow.py`, `flow2.py`, `menuentry.probe`) are in
`$WORK/t20` (`$WORK` = `/home/kjaget/eos/p3-work`).
