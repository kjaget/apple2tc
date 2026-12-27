# EOS: shared and unowned routines (P7 T16)

Reader of the 117 routines of `$WORK/t10/shared.txt`: 37 `shared` (reached from
several screen groups) and 80 `rest` (reached from none and not a handler).
Every routine was listed with `view.py dis --image $IMGDIR/<image>
[--bank B] --from <ram> --to <end> --symbols $WORK/t10/syms/<image>.txt --ops
$KB/ops.tsv`; bank 1 and bank 2 of the `$D000` area were listed whole
(`--from D000 --to DFFF`) to follow the code around a key. No probe was run:
everything below is `inferred` from code and screen text unless a row says
`hypothesis`. Scratch (not committed): `$WORK/t16` (`subsys.add.tsv`,
`labels.add.tsv`, `vars.add.tsv`, `manual.add.tsv`).

## 1. Summary

* Of the 117 routines, 27 are `ui` (screen parts, picture variants), 48 are
  `boot` (copy protection, the television tune, early loader), 20 are
  `storage` (the `$0800` sector loader), 5 `interp`, 4 `util` (not code), and
  only **13** are game logic: `economy` 5, `construction` 4, `activities` 4.
  There is no game logic for `setup`, `turn`, `events`, `opponents` or
  `scoring` in this group; the "shared" routines of the quarter end are the
  ones T11 follows from the handlers.
* **Station class** (`classify_station`, `$D69B` in bank 1): counts the modules
  of each type on the 12x12 grid, and sets one class bit for each of five
  module families that has 7 or more modules. The family of bit 0 is exactly the
  five modules the manual names for Sci Lab (HC14). ShuttlePort counts three
  times in the fourth family.
* **Commerce figures** (`compute_commerce_figures`, bank 2 `$D374`): the seven
  values of the Charging screen (50) are a short chain of u32 operations on
  per-module counters of the player record; Receive is Expect x % use / 100 and
  Profit is Receive - operating cost. The same routine feeds the Income Summary
  (`sum_income_figures`), which also sets the **loan limit**
  `max(500, profit / 5)` (HF3, HA5).
* **EOS Bank** (`apply_bank_transaction`, `check_bank_amount`): the four
  transactions are cash/savings/loans moves of one amount, and each is limited
  by a different balance.
* The big `$0B04` loader, `$0856`, `$092A`, `$0986`: the 6-and-2 sector loader
  that op 0F calls, with its seek, nibble and delay helpers. Same code on the
  three disks.
* Everything at `$0500-$07FF` and `$AA45-$ABC0` of track 1 is a copy-protection
  check: a nibble-pattern test of a track and two small obfuscated byte-code
  interpreters (operands EOR-ed with `$03`, `$D9`, `$4C`). Not game logic; rows
  are `boot`, `hypothesis` (what the interpreted program does is not read).

## 2. Routines

`key name subsys confidence what`. Routine keys are those of `routines.tsv`;
rows whose key starts inside a routine say so. Twin rows (the same address with
different hashes, or a `static` row beside an `obs` row) have the same name.

| key | name | subsys | confidence | what |
| --- | --- | --- | --- | --- |
| `d1:01:04:12` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:04:1D` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:04:2E` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:04:43` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:04:49` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:04:4C` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:04:4F` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:04:52` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:05:45` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:05:72` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:05:82` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:05:C2` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:05:C5` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:05:CF` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:05:DD` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:05:E9` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:05:FA` | - | boot | hypothesis | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator draw_row $48, operand $42; dispatch table $AA60); part of the boot/protection code |
| `d1:01:06:70` | - | boot | hypothesis | counter step: INC $AC60, wrap at $AC61 (image Id195c12b) |
| `d1:01:07:98` | `clear_text_ram` | boot | inferred | zeroes $0400-$07FF |
| `d1:01:0A:00` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `d1:01:0A:10` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `d1:01:0A:38` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `d1:01:0A:52` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `d1:01:0A:55` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `d1:01:0A:5F` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `d1:01:0A:6D` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `d1:01:0C:00` | `prot_entry` | boot | inferred | JMP $0569: entry of the protection check, which swaps $50-$5F with $07E5 via $06E0 |
| `d1:01:0C:03` | `prot_check_nibbles` | boot | inferred | copy-protection check of a track: reads with $C0EC, finds D5 AA AD, expects 86 + 256 nibbles equal to $AF, then DE AA; C=0 when all match |
| `d1:01:0C:FE` | `prot_find_address_field` | boot | inferred | finds D5 AA 96 on the track (slot 6 $C0EC), decodes three pairs into $50 and returns the sector in X; C=1 on mismatch |
| `d1:02:03:00` | - | boot | inferred | existing label early_stub_bc00 (JMP $BCD4 and JMP $BF00) |
| `d1:07:05:40` | `idle_timeout_check` | interp | inferred | if idle_timer is 0 calls $9AF4 (idle timeout), then reloads idle_timer with $05FF |
| `d1:07:0A:D6` | `init_interp_state` | interp | inferred | clears $00-$FF, sets input_code $80, clears the key strobe, $31 = $90, op_table_ptr high = $D0, $38 = 1, $39 = $FF, text_max = $FF, $62 = $FF and idle_timer = $05FF |
| `d1:07:0D:6D` | `boot_title_tail` | boot | hypothesis | tail of the boot/television code at $4000-$42FF; the key starts after the end of a routine (bytes DEY DEY BNE ... RTI) and the dossier lists the ops of the whole region |
| `d1:07:0D:B4` | `clear_text_screen` | ui | inferred | fills $0400-$07FF with $A0 (blank) and sets TEXT mode ($C051) |
| `d1:07:0D:CB` | `checksum_boot_code` | boot | inferred | self-checksum: ADC $42CB,X and $434F,X over 256 bytes, ADC $43B2,Y, EOR #$A5, repeated Y times |
| `d1:07:0F:BB` | `protection_call` | boot | inferred | LDA $C08A, BIT $C0E9 (drive on), LDA #5, JSR $BC00, JSR $0500 (protection check), LDA $C08B x2; RTS |
| `d1:08:08:28` | `set_class_bit_if_enough` | construction | inferred | A >= 7: $F46A \|= $9220,X; then X++; called five times by classify_station with X = 2..6 |
| `d1:08:08:5B` | `find_module_at_cell` | construction | inferred | tail of the routine entered at $D737 (key d1:08:08:37): C=1 when the grid cell (row $8D, column $8E) holds a module; returns anchor cell $90, module index $91, rotation $92, owner/state nibble $93 and the 2x2 tile byte $94; fails (C=0) for row or column outside 0-11, for cell value $64 and when $F46E is not 0 |
| `d1:08:09:9B` | `classify_station` | construction | inferred | counts the modules of each type on the 12x12 grid into $D058+type, then sets bits of the station class $F46A for the five specialised classes (7 or more modules in a family) and copies it to $08; see note section 4 |
| `d1:08:0C:74` | `station_grid_tail` | construction | inferred | end of the screen 41 draw ($D338): loop over the 144 cells ends at $D374, then classify_station and the op 09 slot list; the key starts inside the routine |
| `d1:08:0C:8C` | `draw_module_cell` | ui | inferred | draws the module picture of grid cell $80: op 20 build_picture (module $F2A0+cell, rotation low nibble of $F330+cell), colour byte $9200+(high nibble of $F330+cell), x from $D0B8, y from $D0AC, adjusted by -6 or -$2A for some rotations, op 22 draw_picture_colour |
| `d1:0B:0C:74` | `compute_commerce_figures` | economy | inferred | figures of the Charging screen (50) for module type $0B: modules in commerce, modules last quarter, % use, Expect, Receive, Total Op, Profit/Loss; see note section 4 |
| `d1:0C:02:00` | - | interp | inferred | existing label brk_handler |
| `d1:0C:02:7A` | - | interp | inferred | existing label brk_op_dispatch |
| `d1:0D:0C:04` | `rwts_sector_io` | storage | inferred | sector I/O of the $0800 loader: $0B00 drive (1/2), $0B01 track, $0B02 sector, $0B03 mode (2 = write, else read), 4 tries; A on error 2 seek, 3 data read, 4 write; C=0 ok; seeks with $0BE1, reads the address field with $0986, sector via skew table $0AD2 |
| `d1:0D:0C:E1` | `rwts_seek_track` | storage | inferred | A = target half-track; moves the head from the track in $0BF9,X to it (step_head $09DC) and stores it |
| `d1:0D:0D:0F` | `rwts_phase_on` | storage | inferred | AND #3, ROL, ORA #$60, TAX, LDA $C080,X: turns on one stepper phase (A = phase number, $52 low bits at $0A0F) |
| `d1:0D:0D:11` | `rwts_phase_on` | storage | inferred | AND #3, ROL, ORA #$60, TAX, LDA $C080,X: turns on one stepper phase (A = phase number, $52 low bits at $0A0F) |
| `d1:0D:0D:1D` | `rwts_delay` | storage | inferred | delay loop: A x about 13 cycles x 255 |
| `d1:0D:0D:E2` | `rwts_motor_on` | storage | inferred | LDX #$60; reads $C08E (read mode), $C089 and $C0E9+drive ($0B00): drive on and selected |
| `d1:0D:0E:12` | `rwts_decode_6and2` | storage | inferred | combines the 86 two-bit values of $0800 with the 256 six-bit values of $0700 into 256 bytes at ($50) |
| `d1:0D:0E:2A` | `rwts_read_data_field` | storage | inferred | finds D5 AA AD, reads 86+256 nibbles through the $09D2 table into $0800 and $0700, checks the checksum and the epilogue DE AA; C=1 on failure |
| `d1:0D:0E:86` | `rwts_read_address_field` | storage | inferred | finds D5 AA 96 (up to 3 x 256 tries), decodes volume, track, sector, checksum into $2C-$2F, checks DE AA; C=1 on failure |
| `d1:0D:0E:D6` | `rwts_read_nibble` | storage | inferred | waits for bit 7 of $C08C,X |
| `d1:0D:0E:DC` | `rwts_step_head` | storage | inferred | steps the head by phases from the track in $0BFE to $52 with the delays $0A1D, one half-track per call |
| `d1:0D:0F:56` | `rwts_write_sector` | storage | inferred | writes the data field: sync bytes, prologue D5 AA AD, 342 nibbles from $0800/$0700 through the table $0A28 with running XOR, epilogue DE AA EB FF; returns C=1 when the disk is write protected |
| `d1:0D:0F:E3` | `rwts_write_nibble` | storage | inferred | three entry points of one write-with-delay routine: CLC / PHA PLA (delay) / STA $C08D,X; ORA $C08C,X |
| `d1:0D:0F:E4` | `rwts_write_nibble` | storage | inferred | three entry points of one write-with-delay routine: CLC / PHA PLA (delay) / STA $C08D,X; ORA $C08C,X |
| `d1:0D:0F:E6` | `rwts_write_nibble` | storage | inferred | three entry points of one write-with-delay routine: CLC / PHA PLA (delay) / STA $C08D,X; ORA $C08C,X |
| `d1:0D:0F:ED` | `rwts_encode_6and2` | storage | inferred | the inverse: splits the 256 bytes at ($50) into $0700 and $0800 before a write (called when $0B03 = 2) |
| `d1:0F:0F:E7` | `draw_world_row` | ui | inferred | screen 36 (pick a world): draws one row; the key starts inside the routine |
| `d1:10:02:39` | `view_menu_store_tail` | ui | hypothesis | tail of the store op at $AD3B (SBC #9, patches $AD43) |
| `d1:10:02:7C` | `draw_view_menu_item` | ui | inferred | View menu (34): item "EOS Bank" with ops 14/15/17 |
| `d1:10:09:34` | `picture_rotate_c` | ui | inferred | ASL/ROL bit shuffle of $C5-$D1 and $C4-$D0 pairs into (draw_dest),Y; orientation variant of op 20 build_picture; the body runs on into the next routine at $A6B3 (text-buffer copy with ORA #$80) |
| `d1:10:0A:50` | `picture_copy_a` | ui | inferred | copies the 28 bytes at $C4-$DF into the screen rows at (draw_dest) with stride 7 and ends with JMP $A546; one of four orientation variants of op 20 build_picture (rotation 0-3 of a 14x16 module picture) |
| `d1:10:0A:69` | `picture_rotate_a` | ui | inferred | shifts the bytes $C4-$DF bit by bit (ASL/ROL) into screen bytes at (draw_dest),Y; orientation variant of op 20 build_picture; ends JMP $A546 |
| `d1:10:0A:E7` | `picture_rotate_b` | ui | inferred | LSR/ROL bit shuffle of $C4-$DF into (draw_dest),Y, X counts $1B..0; orientation variant of op 20 build_picture; ends JMP $A546 |
| `d1:18:07:17` | - | boot | hypothesis | television-question tune code ($4700-$4900): builds 4 x 64-byte wave tables at $4E00 / $4F00 from the note tables $4844 and $4887; tagged hgr because $4E00-$4FFF is inside HGR page 2 |
| `d1:18:08:4F` | - | boot | hypothesis | television-question tune code ($4700-$4900): builds 4 x 64-byte wave tables at $4E00 / $4F00 from the note tables $4844 and $4887; tagged hgr because $4E00-$4FFF is inside HGR page 2 |
| `d1:18:08:9F` | - | boot | hypothesis | television-question tune code ($4700-$4900): builds 4 x 64-byte wave tables at $4E00 / $4F00 from the note tables $4844 and $4887; tagged hgr because $4E00-$4FFF is inside HGR page 2 |
| `d1:18:08:C7` | - | boot | hypothesis | television-question tune code ($4700-$4900): builds 4 x 64-byte wave tables at $4E00 / $4F00 from the note tables $4844 and $4887; tagged hgr because $4E00-$4FFF is inside HGR page 2 |
| `d3:15:0B:26` | `draw_news_item` | ui | inferred | EOS News (69): header with "From:" and "Topic :", then the item chosen by the type $E006; EB57 copies the news record from (gen_ptr) to $E004-$E010 |
| `d3:15:0C:91` | `news_type_dispatch` | ui | inferred | JMP ($ECA5) through the word table $ECA7 indexed by the news type $E006; handlers include $EE63 and $ECBD |
| `d3:15:0C:BD` | `news_text_a` | ui | inferred | news item text: op 1F item list, load_record kind 4, op 3C print_str_wrap |
| `d3:15:0E:63` | `news_text_b` | ui | inferred | news item text: op 0F read_sectors then op 1F item |
| `d3:1F:01:00` | `class_picture_load` | ui | inferred | op 0F read_sectors of a bitmap into $E400 and op 26 blit; one of the per-class loaders |
| `d3:1F:01:40` | `class_picture_dispatch` | ui | inferred | after clearing the panel (op 0C) selects by $F46A - 8 one of the bitmap loaders at $E100-$E188 (advanced classes) |
| `ram:00F3:-:6e340b9c` | - | util | hypothesis | not code: zero-page bytes calc_a/calc_b (image I058d89f9) that the dossier builder read as a BRK list; no routine |
| `ram:00F6:-:6e340b9c` | - | util | hypothesis | not code: zero-page bytes calc_a/calc_b (image I058d89f9) that the dossier builder read as a BRK list; no routine |
| `ram:00F9:-:6e340b9c` | - | util | hypothesis | not code: zero-page bytes calc_a/calc_b (image I058d89f9) that the dossier builder read as a BRK list; no routine |
| `ram:00FC:-:6e340b9c` | - | util | hypothesis | not code: zero-page bytes calc_a/calc_b (image I058d89f9) that the dossier builder read as a BRK list; no routine |
| `ram:064D:-:3e679d82` | `prot_check` | boot | inferred | calls $05FE then, if C=0, $0503; adds the result to $07E2; touches $C0E0-$C0E6 (steppers off) |
| `ram:0681:-:4c4aebca` | `prot_delay` | boot | inferred | delay loop |
| `ram:06A6:-:c49adc74` | `prot_swap_return` | boot | inferred | JSR $06E0; CLC; RTS |
| `ram:06B3:-:0a97afb8` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `ram:06B3:-:462fc5c7` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `ram:06E0:-:f9644d14` | `prot_swap_zp` | boot | inferred | swaps zero page $50-$5F with $07E5-$07F4 |
| `ram:078A:-:81893224` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `ram:07A2:-:b5199504` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `ram:07AD:-:e7621e9d` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `ram:07B9:-:acc13fe7` | - | boot | hypothesis | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with $03/$D9/$4C, accumulator $56, pointer $52, operand $54); this row is one op or helper of it |
| `ram:0856:-:75004232` | `rwts_write_sector` | storage | inferred | writes the data field: sync bytes, prologue D5 AA AD, 342 nibbles from $0800/$0700 through the table $0A28 with running XOR, epilogue DE AA EB FF; returns C=1 when the disk is write protected |
| `ram:0856:-:e3b0c442` | `rwts_write_sector` | storage | inferred | static twin |
| `ram:ADD1:-:09335aee` | `op_return_2` | ui | hypothesis | LDY #2; RTS: end of an op routine that uses 2 bytes |
| `ram:D613:2:81b219a6` | `draw_demand_screen` | ui | hypothesis | screen 51 (Demand, Index): static row; body is the op list at $D629 |
| `ram:D728:2:47612945` | `random_delta_sign_part` | economy | hypothesis | middle of the op 55 routine $D6E5: zeroes calc_a+1..3, then op list on $D0BC / $F418; part of a random change of a technology record field (not read in full; see note section 6) |
| `ram:D75B:2:69734468` | `load_module_use_counts` | activities | inferred | copies the four u16 counters of module type $0B ($F106+2m, $F12E, $F156, $F17E: in research, in research last quarter, enhancements, breakthroughs) to $80-$87 and computes $88 = counter0 x op_cost_copy ($F3E4); used by the Research Goal screen (52) and by op 59 |
| `ram:D967:2:23df8046` | `draw_tech_level_screen` | ui | inferred | screen 53 Tech Level: letter and number of the player ($F430+p, $F434+p) and Tech Points = ((letter-A)*100 + number) * weight($F42C) / 100 |
| `ram:DACF:2:e3dc938f` | `draw_demand_words` | ui | inferred | prints two consecutive words of the Demand list ("Demand ", "Up over 10%", ...) three times at $DA72-1 and $DA72 |
| `ram:DAEF:2:1d34b895` | `draw_modules_in_activity` | ui | inferred | Modules In Activity: and the names of the up to four modules (+$3C-$3F of the technology record, $64 = none) |
| `ram:DAEF:2:a5711588` | `draw_modules_in_activity` | ui | inferred | Modules In Activity: and the names of the up to four modules (+$3C-$3F of the technology record, $64 = none) |
| `ram:DAEF:2:e3b0c442` | `draw_modules_in_activity` | ui | inferred | static twin |
| `ram:DB52:2:098d51e0` | `select_activity_module` | activities | inferred | clamps $0B to 9-27 (else 9), patches it into the load_record op ($DB6A) and the build_picture ops ($D494, $D812), then loads the module record into $F3C0; shared by the commerce and research screens |
| `ram:DB52:2:79e8767f` | `select_activity_module` | activities | inferred | clamps $0B to 9-27 (else 9), patches it into the load_record op ($DB6A) and the build_picture ops ($D494, $D812), then loads the module record into $F3C0; shared by the commerce and research screens |
| `ram:DB52:2:e3b0c442` | `select_activity_module` | activities | inferred | static twin, see the observed row |
| `ram:DBB5:2:f66d0942` | `draw_bank_balances` | ui | inferred | EOS Bank (56): Cash/O/Hand $F012, Savings(7%) $F01A, Loans(10%) $F01E, Loan Limit $D0F4 |
| `ram:DC5D:2:a93c764d` | `check_bank_amount` | economy | inferred | EOS Bank: accepts the changed amount $D0DC only when it fits: Deposit <= cash, Withdrawal <= savings, Pay Loan <= cash and <= loans, Make Loan <= loan limit - loans; otherwise show_selection and no change; then copies $D0DC to $D0D8 and redraws it |
| `ram:DCDD:2:2e17ffcd` | `apply_bank_transaction` | economy | inferred | EOS Bank: applies $D0D8 to cash $F012 and savings $F01A or loans $F01E according to $DB6D: 0 Deposit (cash-, savings+), 1 Withdrawal (cash+, savings-), 2 Pay Loan (cash-, loans-), 3 Make Loan (cash+, loans+) |
| `ram:DD41:2:f66d0942` | `draw_bank_menu_slots` | ui | inferred | EOS Bank (56): frame and op 09 slot for the Up/Dn/Ok keys |
| `ram:DEF6:2:2e6bcd5c` | `sum_income_figures` | economy | inferred | income summary feed: sums Expect ($D0C0) and Receive ($D0C4) over the commerce modules 9-27 into $D0E0/$D0E4, operating cost of all module types into $D0E8, profit $D0EC, loan limit $D0F4 and loan room $D0F8 |
| `ram:E7DB:-:f722651c` | `draw_tech_level_grid` | ui | inferred | Who Winning (61): for the 16 technology records and 4 players draws a coloured box per level letter (colour $9204+($44 - letter) = 11, 44, 22, 33 for D, C, B, A) |
| `ram:E867:-:c4a41344` | `draw_player_scores` | ui | inferred | Who Winning (61): player name, then "Tech" with u16 $F022 and "Mission" with u16 $F024 of the player record; E90B is the "No Winner" variant |
| `ram:E90B:-:9527bb73` | `draw_player_scores` | ui | inferred | Who Winning (61): player name, then "Tech" with u16 $F022 and "Mission" with u16 $F024 of the player record; E90B is the "No Winner" variant |
| `ram:EC03:-:4d5ff313` | `return_to_main_loop` | interp | hypothesis | JMP ($900E): jump through a vector in the interpreter page |
| `ram:ECEF:-:543ff783` | `check_disk_signature` | storage | inferred | compares $F540-$F542 with "EOS" and $F543 with the table $EC3A indexed by the wanted kind $E020; on success stores the kind in $37+drive ($0B00) and returns A=0 |
| `ram:ECEF:-:71ac20dd` | `check_disk_signature` | storage | inferred | compares $F540-$F542 with "EOS" and $F543 with the table $EC3A indexed by the wanted kind $E020; on success stores the kind in $37+drive ($0B00) and returns A=0 |
| `ram:ED58:-:f95dbb5b` | `start_game_ask_disk` | boot | hypothesis | main-menu code (static row): waits for a key or the buttons, sets quarter_no and drive to 1, calls $E400, writes "EOSN" at $F540-$F543 and runs ops 5A (ask) and 0F (read) for drive 1 and 2 |

## 3. Variables

New rows for `vars.tsv` (the file `vars.add.tsv` has the evidence column).
`$80-$8F` are scratch of the screen ops (they are named `tv_tune_state` in
`vars.tsv` for the boot television loop); in the game they hold the figures
that a screen prints.

| addr | width | name | meaning | confidence |
| --- | --- | --- | --- | --- |
| `0005` | 1 | `cur_player` | index (0-3) of the current player: read as the player number by the Who Winning code ($E867 STA $E90E patches load_record kind 6) and as the index into the per-player bytes $F430+p, $F434+p of a technology record ($D988) | inferred |
| `0008` | 1 | `station_class_copy` | copy of the station class $F46A made by classify_station at $D71C-$D71E (bank 1) | inferred |
| `000B` | 1 | `cur_module` | module type index of the commerce and research screens: $DB52 clamps it to 9-27 (else 9); $DEF6 loops it 9..27; patched into load_record kind 1 and into build_picture | inferred |
| `000C` | 1 | `place_rotation` | rotation 0-3 of the module being placed on the station grid: set from the low nibble of $F330+cell ($D5F5) and tested at $D64E-$D656 | inferred |
| `000D` | 1 | `cur_tech` | index of the technology record kept by the Tech Level and Research screens: patched into the load_record kind 3 ops at $D62B, $D97F, $DA6D (bank 2) | inferred |
| `0060` | 1 | `screen_op_last` | op number of the screen drawn last; a screen compares it with its own number to redraw only the changing part ($D7A1 against $52, $D432 against $50, $DB2A stores $53 / $38 / $37) | inferred |
| `D002` | 1 | `grid_has_module` | bank1: $FF when the 12x12 station grid has at least one module ($D36B), else 0 ($D343); classify_station only recomputes the class when it is not 0 | inferred |
| `D014` | 1 | `grid_advanced_class` | bank1: 1 when the station class $F46A is in 8-$1F (advanced class), set at $D354; 0 otherwise | inferred |
| `D058` | 40 | `module_type_count` | bank1: number of modules of each type 0-39 on the station grid, zeroed and counted by classify_station ($D69B-$D6BC); cells whose high nibble of $F330+cell is 2 are not counted | inferred |
| `D09E` | 14 | `grid_row_base` | bank1: table 0, 12, 24, ... 156: index of the first cell of grid row 0-12 ($F2A0 + row base + column); also searched to find the row of a cell | inferred |
| `D0AC` | 12 | `grid_row_y` | bank1: pixel y of grid rows 0-11: $11, $1F, $2D ... $AB (step 14) | inferred |
| `D0B8` | 12 | `grid_col_x` | bank1: x of grid columns 0-11 as passed to op 22: 2, 4, 6 ... $18 (step 2) | inferred |
| `D0C0` | 4 | `commerce_expect` | bank2: u32be "Expect": modules last quarter ($82) x last charge ($88); first output of compute_commerce_figures | inferred |
| `D0C4` | 4 | `commerce_receive` | bank2: u32be "Receive": Expect x % use / 100 | inferred |
| `D0C8` | 4 | `commerce_total_op` | bank2: u32be "Total Op": modules last quarter x op_cost_copy ($F3E4) | inferred |
| `D0CC` | 4 | `commerce_profit` | bank2: u32be Receive - Total Op; when negative it is replaced by Total Op - Receive and the label "Loss" is shown | inferred |
| `D0E0` | 4 | `income_expect_sum` | bank2: sum of commerce_expect over the commerce modules 9-27 (income summary feed) | inferred |
| `D0E4` | 4 | `income_receive_sum` | bank2: sum of commerce_receive over the commerce modules 9-27 | inferred |
| `D0E8` | 4 | `income_op_sum` | bank2: sum over all 40 module types of u16 $F078+2m x op_cost_copy ($F3E4) (loop $DF30-$DF68; less the research modules of sponsored technologies, op 59: finance.md 4.5, `bank_capture.py` case `sponsored`) | observed |
| `D0EC` | 4 | `income_profit` | bank2: $D0E4 - $D0E8 (profit of the last quarter); when negative the Loss label is used and it becomes $D0E8 - $D0E4 | inferred |
| `D0F4` | 4 | `loan_limit` | bank2: u32be loan limit: max(500, $D0EC / 5), and 500 (50.0) when the quarter was a loss; shown as "Loan Limit.." on the EOS Bank screen (inside fin_summary) | inferred |
| `D0F8` | 4 | `loan_room` | bank2: u32be max(0, loan_limit - loans $F01E): how much more may be borrowed (inside fin_summary) | inferred |
| `DB6D` | 1 | `bank_txn` | bank2: EOS Bank transaction chosen in the first slot: 0 Deposit, 1 Withdrawal, 2 Pay Loan, 3 Make Loan (cell 0-3, stored at $DD5D; loan_amount is cleared at the same time); 4 is Leave Bank | inferred |
| `F012` | 4 | `player_cash32` | u32be cash of the current player (player record +$12; cur_player_cash $F014 is its low half): "Cash/O/Hand.." on the EOS Bank screen; Deposit and Pay Loan subtract from it, Withdrawal and Make Loan add | inferred |
| `F016` | 4 | `player_value_16` | u32be at player record +$16 (2000 at the start, as the structs player.value_18); added to $D0EC by the income summary ($DF7B) to give $D0F0 when not negative | hypothesis |
| `F01A` | 4 | `player_savings` | u32be savings of the current player (record +$1A): "Savings(7%).." | inferred |
| `F01E` | 4 | `player_loans` | u32be loans of the current player (record +$1E): "Loans(10%).."; Pay Loan subtracts, Make Loan adds | inferred |
| `F022` | 2 | `player_tech_score` | u16be of the player record printed under "Tech" on the Who Winning screen (61) | inferred |
| `F024` | 2 | `player_mission_score` | u16be of the player record printed under "Mission" on the Who Winning screen (61) | inferred |
| `F028` | 80 | `player_mod_count_a` | 40 u16be, one per module type m at $F028+2m (record +$28): minus the research counter it gives "in Commerce" on screen 50 ($80 = A[m] - $F106+2m) | hypothesis |
| `F078` | 80 | `player_mod_count_b` | 40 u16be, one per module type m at $F078+2m (record +$78): minus $F12E+2m it gives the "Last Quarter" count ($82) on screen 50; the income summary multiplies it by op_cost_copy for all 40 types | hypothesis |
| `F118` | 40 | `player_research_n` | 20 u16be for the commerce modules 9-28 ($F106+2m): modules of that type in Research; screen 52 "in Research" | inferred |
| `F140` | 40 | `player_research_n_prev` | 20 u16be ($F12E+2m): the same for the last quarter ($82 on screen 52 "Last Quarter") | hypothesis |
| `F168` | 40 | `player_enhance_n` | 20 u16be ($F156+2m): "Enhncmnts" counter of the Research Goal screen (52) | hypothesis |
| `F190` | 40 | `player_breakthru_n` | 20 u16be ($F17E+2m): "Breakthrus" counter of the Research Goal screen (52) | hypothesis |
| `F1B8` | 20 | `player_research_goal` | one byte per commerce module 9-28 ($F1AF+m): research goal of the module type, sel_cell + 1 on screen 52 (1 Enhncmnts, 2 Breakthrus); 1 for all 20 in a fresh record | inferred |
| `F1CC` | 20 | `player_use_pct_last_qtr` | one byte per commerce module 9-28 ($F1C3+m): "% Use L Qtr" shown and used as the percentage for Receive on screen 50; 0 in a fresh record | inferred |
| `F1E0` | 80 | `player_charge` | 20 u32be ($F1BC+4m, m = 9-28): the price now ("Charging") of the commerce module type; printed with one decimal ($84 on screen 50) | hypothesis |
| `F230` | 80 | `player_charge_last` | 20 u32be ($F20C+4m): the price charged last quarter ("Charged", $88 on screen 50); Expect = modules last quarter x this | hypothesis |
| `F2A0` | 144 | `station_grid` | 12x12 cells of the station on screen (row x 12 + column): module type 0-39, $64 = blocked cell, $28 and more = empty or a marker; stamped by $D636-$D69A from the 4x4 tile list at module_buf+48 with the rotation in $0C | inferred |
| `F330` | 144 | `station_grid_state` | one byte per grid cell: high nibble = state 0-3 (index of the colour byte $9200+n: 55 11 44 22; value 2 is not counted by classify_station), low nibble = rotation 0-3; $30 is OR-ed in while a module is being placed | hypothesis |
| `F46A` | 1 | `station_class` | class code of the station on screen: 7 is kept by classify_station; 8-$1F advanced classes (no grid recount); classify_station sets $20 \| bits (bit 0 Sci Lab family ... bit 4 ConstBase family, one bit per family with 7 or more modules) | inferred |
| `F46C` | 1 | `station_start_quarter` | quarter_no copied at $D2D9 when the station record is set up (HC11: start date of construction) | hypothesis |
| `F46E` | 1 | `station_flag_46E` | a non-zero value makes find_module_at_cell fail for every cell ($D75B BNE $D747); set where is not shown | hypothesis |

## 4. Rules

### 4.1 Station class (`classify_station`, bank 1 `$D69B`; settles HC14, partly HC13)

1. Zero the 40 counters `$D058+type`. For each grid cell 143 down to 0 with
   `$F2A0+cell` below `$28` (a module): if the high nibble of `$F330+cell` is
   not 2, add 1 to the counter of that module type. Only the anchor cell of a
   module holds the type (cells it covers hold the reference `$6E` + anchor,
   which is `$28` or more, see 4.5), so a module counts once. (Read from the
   code, not checked with a state of a mass 2 or 4 module.)
2. Only when `$D002` is not 0 (at least one module on the grid) and `$F46A` is
   not 7: `$F46A = $20`; then for five families, `n >= 7` ORs the bit
   `$9220+X` (X = 2..6: `$21 $22 $24 $28 $30`, so the result is `$20` plus
   one bit per family; the byte is `$20` when no family qualifies):
   * bit 0, Sci Lab: types 10-14 (Energy Platform, Chemical Lab, Space
     Telescope, Weather Center, Computer Lab): `n = sum of the counters`.
   * bit 1: types 15-16 (Communications, Deep Space Relay).
   * bit 2: types 17-21 (Resource Platform, Forestry, Agriculture, Biology,
     Pharmaceutic Lab).
   * bit 3: type 22 (ShuttlePort) counted 3 times plus type 23 (SpaceTug).
   * bit 4: types 24-26 (Space Alloys Lab, Fabrication Lab, Building Platform).
3. `$08 = $F46A` and `$921E = $D07E` (the count of type 38, Propulsion Unit;
   HC20 asks for one Propulsion module).
4. The class names for 2-6 in the string list are Sci Lab, Com Base, Life Sci,
   TransBase, ConstBase, in the order of the five families (inferred from the
   list order and from the Sci Lab match; the mapping from `$20|bits` to the
   name is not in this group's code, nor is "Class 1" for two or more bits).
5. `screen_41` ($D338) does not call it when `$F46A` is 8-`$1F` (advanced
   class: `$D014` = 1, op 4C draws instead, return at `$D35A`).

Constants: 7 (families), 3 (ShuttlePort weight), `$20` (base).

### 4.2 The seven values of the Charging screen (50) (`compute_commerce_figures`, bank 2 `$D374`; settles HA5)

For the module type `m = $0B` (clamped to 9-27, else 9, by `$DB52`):

1. `$8C` = % use last quarter = byte `$F1CC+(m-9)`.
2. `$80` (in Commerce) = u16 `$F028+2m` - u16 `$F106+2m` (owned or counted
   minus in Research); `$82` (Last Quarter) = u16 `$F078+2m` - u16 `$F12E+2m`.
3. `$84` = u32 `$F1BC+4m` (Charging, the price now); `$88` = u32 `$F20C+4m`
   (Charged, the price last quarter).
4. Expect `$D0C0` = `$82` x `$88`; Receive `$D0C4` = Expect x `$8C` / 100
   (integer division); Total Op `$D0C8` = `$82` x op_cost_copy (`$F3E4`);
   Profit `$D0CC` = Receive - Total Op, shown as Loss and negated when
   negative.
5. `$D49E = ($A0 - $8C) / 2` is only the height of the use bar.

All numbers are u32 tenths of a credit (printed with one decimal).

### 4.3 Income summary and loan limit (`sum_income_figures`, bank 2 `$DEF6`; settles HF3, HT5 in part)

1. Clear `$D0E0-$D0FF`; for `$0B` = 9..27 run the commerce figures and add
   Expect and Receive into `$D0E0` and `$D0E4`.
2. For the 40 module types add u16 `$F078+2m` x op_cost_copy into `$D0E8`
   (operating expenses of all modules, not only commerce ones).
3. `$D0EC = $D0E4 - $D0E8` (profit; actual earnings minus expenses); the
   unnamed u32 at `$F016` is added and the sum goes to `$D0F0` when not
   negative (0 otherwise).
4. Loss (`$D0EC` negative): the Loss label is used, `$D0EC = $D0E8 - $D0E4`
   and the loan limit is 500. Profit: `$D0F4 = $D0EC / 5`, and if that is
   below 500 it is 500. So **loan limit = max(500, profit / 5)** (50.0
   credits at least).
5. `$D0F8 = max(0, $D0F4 - $F01E)`: the room left for Make Loan.

### 4.4 EOS Bank (`check_bank_amount`, `apply_bank_transaction`; screen 56)

* The transaction `$DB6D` is the cell of the first slot: 0 Deposit, 1
  Withdrawal, 2 Pay Loan, 3 Make Loan (cell 4 leaves the bank); choosing one
  clears `$D0D8`.
* Ok.. (slot 7, cell `$20`) runs the transaction below. Up and Dn (slot 7, cells `$00` and `$10`) patch the op at `$DC49` to add_imm
  (`$28`) or sub_imm (`$29`) with the step in `$DC4D` (100 when the input is
  `$82` or `G`, else 1); a negative result is made 0.
* The new amount `$D0DC` is accepted only if: Deposit: amount <= cash
  (`$F012`); Withdrawal: amount <= savings (`$F01A`); Pay Loan: amount <= cash
  and amount <= loans (`$F01E`); Make Loan: amount <= `$D0F4 - $F01E`.
  Otherwise the selection is shown again and nothing changes. On success
  `$D0D8 = $D0DC` and it is redrawn.
* The transaction (`$DCDD`): cash and the second balance change by the same
  `$D0D8`: Deposit cash -, savings +; Withdrawal cash +, savings -; Pay Loan
  cash -, loans -; Make Loan cash +, loans +.
* The text says 7 % on savings and 10 % on loans; no interest code is in this
  group (HF1, HF2 stay open).

### 4.5 Finding a module under a grid cell (`find_module_at_cell`, bank 1 `$D737`)

Row `$8D` and column `$8E` must be 0-11. Cell = `$D09E[row] + column`; the
cell must not hold `$64`, and `$F46E` must be 0. A value of `$F2A0+cell` that
is `$65` or more (in practice `$6E` or more) is a reference: anchor cell = value - `$6E`. The module record
of the anchor is loaded (op 11 kind 1), the distance (rows `dr`, columns `dc`)
from the anchor to the clicked cell must be below 2 each, and the tile byte is
`module_buf+44 + (2dr + dc)` or `(2dc + dr)` by the rotation (`$92` 0 or 2:
first form; 1 or 3: second): so bytes `$2C-$2F` of the module record (the
unknown `bits_2c .. byte_2f` of `structs.tsv`) are the four tile bytes of a
2x2 module, one per tile, in the order of the rotation. This is `inferred`
from the index arithmetic; their meaning (connection bits) is a guess.

### 4.6 Tech Level (screen 53, `draw_tech_level_screen`)

`Tech Points = ((letter - 'A') x 100 + number) x weight / 100` with letter =
`$F430+p`, number = `$F434+p` (p = `$05`) and weight = `$F42C` of the
technology record: the "Tech Points per Level" of op 73, with values of its
own in each mission (`structs.tsv` technology weight). This confirms that
`level_letter` (+$30) and the number field at +$34 (`pad_34` in the structs) are
per player, and that +$34 is not padding. Not tied to a manual id.

### 4.7 Other

* `activities`: `$DA2D` (op 59) scans the technology records 15..0 for the one
  whose byte `+$2D` equals `$05`, then checks whether module `$0B` is one of the
  four bytes `+$3C..+$3F` (`$64` = none): the technology record `ids` field of
  `structs.tsv` is a list of **module types that work for that technology**.
  `inferred` (code `$DA2D-$DA6E` in image I4d953e86, bank 2).
* Research Goal (screen 52, bank 2 `$D93F`): choosing a cell stores
  `sel_cell + 1` in `$F1AF+m` (1 Enhancements, 2 Breakthroughs).
* The grid's cell byte `$F330+cell`: high nibble indexes the colour byte
  `$9200+n` (`55 11 44 22`), low nibble is the rotation (hypothesis for the
  meaning of the nibble).

## 5. Differences from the manual

None found. The code agrees with HC14, HA5, HF3 (see `manual.add.tsv`). To
check against the manual text, not done here: the weight of 3 for ShuttlePort
in the fourth class family, and the minimum loan limit of 50.0.

## 6. Open

* `ram:D728:2:47612945` (`economy`, `hypothesis`) is the middle of the op 55
  routine at `$D6E5`: not read to its end (a random number below a record byte,
  its third, a sign chosen by the low bit and a value for the technology
  record's `$F418` field); T11 can name it.
* The meaning of `$F46E`, `$F016`, the sign of `$F330` high nibble 2 and how the
  class code `$20|bits` becomes the printed class name are not shown here.
* "in Commerce" is `owned - in Research`: the Inactive use (screen 47) is not
  subtracted in that code. Whether `$F028+2m` already excludes inactive modules
  is not known (HT7 stays open).
* HT5 (what the Income Summary reports) is partly seen (profit, expenses,
  `$D0F0` total cash) but the text of op 57 was not read; open.
* The two byte-code interpreters of the copy protection are only classified;
  what they compute is not read (rows `boot`, `hypothesis`).
* `ram:ED58:-:f95dbb5b` and `d1:07:0D:6D` are `boot`, `hypothesis` (static
  row; key starting after a routine's end).
* All 13 game-logic routines have a row in `labels.add.tsv`; the name of
  `ram:D728:2:47612945` is `hypothesis`.
