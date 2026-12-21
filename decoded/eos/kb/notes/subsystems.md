# EOS: subsystem map (P7 T18)

A map of the game code by `subsys` value, written from the six reader notes
(`turn.md`, `construction.md`, `activities.md`, `finance.md`, `setup.md`,
`services.md`; sections 1 and 4, and section 2 only to look up a key's name),
`vars.md` section 1 and `screens.md` section 2. Nothing here is new evidence:
every statement is a summary of one of those notes, and its confidence is the
confidence given there (almost all `inferred`; the quarter settlement and a few
names are `observed` in `turn.md`). Where a number or rule matters, follow the
note named in the section.

Units as in `turn.md`: money is a u32 big-endian count of tenths of a credit
(2000 = 200.0); "m" is a module index (0-39), "t" a technology (0-15), "p" a
player (0-3; the record at `$7200 + $280p` is worked on in the buffer `$F000`).
Screens are the op numbers of `screens.md` (hex: `3A` Players, `31` Tools
Menu, ...).

## 1. How to read this map

* **Keys.** A key is `disk:track:sector:offset` or `ram:ADDR:BANK:HASH`.
  The entry tables below show one key per routine and say in column
  "variants" how many keys of `routines.tsv` carry the same name and role
  (the `ram:` keys of one address are the same code in other images, or runs
  that reached other paths). Only the first key is cited, in `routines.tsv`
  order of the notes (disk keys before `ram:` keys).
* **Tails.** Some keys begin inside another routine: the notes mark them as
  "tail" or "the key starts inside the routine" (for example `d1:07:0D:6D`,
  `d1:08:08:5B`, `d1:08:0C:74`, `d1:0F:0F:E7`, `d1:10:02:39`). They are not
  entry points; the entry is the routine they belong to.
* **Zero-page bytes.** The four `util` rows `ram:00F3:-:6e340b9c`,
  `ram:00F6:-:6e340b9c`, `ram:00F9:-:6e340b9c` and `ram:00FC:-:6e340b9c` are
  the bytes `calc_a`/`calc_b` of the calculator ops, not code. They are listed
  in the `util` section and nowhere as entry points.
* **Two values for one key.** `turn.md` (T11) and `setup.md` (T15) give
  different `subsys` values (and names) for the code that op 60 runs. The
  routines concerned are in section 3; they are not placed in a subsystem
  section below, because choosing one value would be a silent decision. The
  merge into `routines.tsv` (T17) is where it is settled.
* **Counts.** Rows below are those of section 2 of the six notes; the
  routines of `routines.tsv` that no note names are not in the map.

## 2. The subsystems

The service subsystems come first (`boot`, `interp`, `ui`, `storage`,
`util`), then the game logic (`setup`, `turn`, `economy`, `construction`,
`activities`, `events`, `opponents`, `scoring`).

### 2.1 boot

What it does: everything before the first game screen. The television
question and its tune (`$4700-$4900`), the early loader (`$BC00-$BF1F` reads
d1 track 2 with a nibble reader), a self-checksum of the boot code and the
copy protection: a nibble-pattern test of a track (`$0500-$07FF`) and two
small byte-code interpreters whose operands are EOR-ed with `$03`, `$D9`,
`$4C`. Not game logic. What the interpreted protection programs do is not
read (`hypothesis` in `services.md`).

Entry routines (the protection check is entered at `prot_entry`; the rest are
helpers and the interpreters):

| key | name | variants | what |
| --- | --- | --- | --- |
| `d1:01:04:12` | - | 17 | op or helper of a second obfuscated byte-code interpreter at $AA45-$ABC0 (pointer $46, accumulator... |
| `d1:01:06:70` | - | 1 | counter step: INC $AC60, wrap at $AC61 (image Id195c12b) |
| `d1:01:07:98` | `clear_text_ram` | 1 | zeroes $0400-$07FF |
| `d1:01:0A:00` | - | 13 | obfuscated byte-code interpreter of the copy protection at $06B3-$07E0 (operands are EOR-ed with... |
| `d1:01:0C:00` | `prot_entry` | 1 | JMP $0569: entry of the protection check, which swaps $50-$5F with $07E5 via $06E0 |
| `d1:01:0C:03` | `prot_check_nibbles` | 1 | copy-protection check of a track: reads with $C0EC, finds D5 AA AD, expects 86 + 256 nibbles equal to $AF,... |
| `d1:01:0C:FE` | `prot_find_address_field` | 1 | finds D5 AA 96 on the track (slot 6 $C0EC), decodes three pairs into $50 and returns the sector in X; C=1... |
| `d1:02:03:00` | - | 1 | existing label early_stub_bc00 (JMP $BCD4 and JMP $BF00) |
| `d1:07:0D:6D` | `boot_title_tail` | 1 | tail of the boot/television code at $4000-$42FF; the key starts after the end of a routine (bytes DEY DEY... |
| `d1:07:0D:CB` | `checksum_boot_code` | 1 | self-checksum: ADC $42CB,X and $434F,X over 256 bytes, ADC $43B2,Y, EOR #$A5, repeated Y times |
| `d1:07:0F:BB` | `protection_call` | 1 | LDA $C08A, BIT $C0E9 (drive on), LDA #5, JSR $BC00, JSR $0500 (protection check), LDA $C08B x2; RTS |
| `d1:18:07:17` | - | 4 | television-question tune code ($4700-$4900): builds 4 x 64-byte wave tables at $4E00 / $4F00 from the note... |
| `ram:064D:-:3e679d82` | `prot_check` | 1 | calls $05FE then, if C=0, $0503; adds the result to $07E2; touches $C0E0-$C0E6 (steppers off) |
| `ram:0681:-:4c4aebca` | `prot_delay` | 1 | delay loop |
| `ram:06A6:-:c49adc74` | `prot_swap_return` | 1 | JSR $06E0; CLC; RTS |
| `ram:06E0:-:f9644d14` | `prot_swap_zp` | 1 | swaps zero page $50-$5F with $07E5-$07F4 |
| `ram:ED58:-:f95dbb5b` | `start_game_ask_disk` | 1 | main-menu code (static row): waits for a key or the buttons, sets quarter_no and drive to 1, calls $E400,... |

Variables: the protection scratch (`$AC60`, `$AC61`, zero page `$50-$5F`
swapped with `$07E5-$07F4`). No game variable.

Screens: the television question only (C or B key read at `$462A`); nothing
else in `screens.md` is drawn by this group. `start_game_ask_disk`
(`ram:ED58:-:f95dbb5b`) is main-menu code and static.

### 2.2 interp

What it does: the op-list interpreter's small service routines: BRK handler
and op dispatch, interpreter initialisation (clears `$00-$FF`, `input_code`
`$80`, key strobe), the idle timeout, and the jump to the main loop through
`($900E)`. The interpreter itself (ops, dispatch) is described in
`bytecode.md`; this group holds only the five rows `services.md` found.

| key | name | variants | what |
| --- | --- | --- | --- |
| `d1:07:05:40` | `idle_timeout_check` | 1 | if idle_timer is 0 calls $9AF4 (idle timeout), then reloads idle_timer with $05FF |
| `d1:07:0A:D6` | `init_interp_state` | 1 | clears $00-$FF, sets input_code $80, clears the key strobe, $31 = $90, op_table_ptr high = $D0, $38 = 1,... |
| `d1:0C:02:00` | - | 1 | existing label brk_handler |
| `d1:0C:02:7A` | - | 1 | existing label brk_op_dispatch |
| `ram:EC03:-:4d5ff313` | `return_to_main_loop` | 1 | JMP ($900E): jump through a vector in the interpreter page |

Variables: `input_code`, `idle_timer`, `$31`, the page `$9600-$9A3F` (the
interpreter's own variables, scratch in `vars.md`).

Screens: none; every screen runs through it.

### 2.3 ui

What it does: parts of screens and picture drawing that are not the rule of a
screen: picture bit shuffles (`picture_rotate_a/b/c`, `picture_copy_a`), the
module picture builders (ops 20, 21), the "Adds / Uses" printer, the frames
of panels, the news item text, the class pictures, the Who Winning drawing,
the Income Summary and Module Summary screens, the Tech Level and Demand
screens, the EOS Bank balance panel. The same code often appears as several
`ram:` keys (variants in the column below). Entry points for P8 are listed
again in section 5.1.

| key | name | variants | what |
| --- | --- | --- | --- |
| `d1:07:0D:B4` | `clear_text_screen` | 1 | fills $0400-$07FF with $A0 (blank) and sets TEXT mode ($C051) |
| `d1:08:01:8A` | - | 1 | op 48 handler: "Did not <place/deliver/activate/deactivate>.." plus 3 reason lines from the code $6D... |
| `d1:08:03:5D` | - | 1 | draws the frame and fill of the Use-for panel (ops 03, 01) |
| `d1:08:06:5A` | - | 1 | prints "Adds " or "Uses " and the absolute value of $D97D (signed module column) |
| `d1:08:06:7E` | - | 1 | builds and draws the module picture (ops 20, 21) for module $0B rotation $0C |
| `d1:08:0C:8C` | `draw_module_cell` | 1 | draws the module picture of grid cell $80: op 20 build_picture (module $F2A0+cell, rotation low nibble of... |
| `d1:0F:0F:E7` | `draw_world_row` | 1 | screen 36 (pick a world): draws one row; the key starts inside the routine |
| `d1:10:02:39` | `view_menu_store_tail` | 1 | tail of the store op at $AD3B (SBC #9, patches $AD43) |
| `d1:10:02:7C` | `draw_view_menu_item` | 1 | View menu (34): item "EOS Bank" with ops 14/15/17 |
| `d1:10:09:34` | `picture_rotate_c` | 1 | ASL/ROL bit shuffle of $C5-$D1 and $C4-$D0 pairs into (draw_dest),Y; orientation variant of op 20... |
| `d1:10:0A:50` | `picture_copy_a` | 1 | copies the 28 bytes at $C4-$DF into the screen rows at (draw_dest) with stride 7 and ends with JMP $A546;... |
| `d1:10:0A:69` | `picture_rotate_a` | 1 | shifts the bytes $C4-$DF bit by bit (ASL/ROL) into screen bytes at (draw_dest),Y; orientation variant of... |
| `d1:10:0A:E7` | `picture_rotate_b` | 1 | LSR/ROL bit shuffle of $C4-$DF into (draw_dest),Y, X counts $1B..0; orientation variant of op 20... |
| `d3:0F:02:83` | - | 1 | prints "Adds n" or "Uses n" for a signed byte |
| `d3:0F:03:94` | - | 1 | redraws the offered level of op 6B |
| `d3:11:07:F1` | - | 1 | prints `Adds `/`Uses ` and the absolute value of the byte at `$E814` |
| `d3:12:06:01` | - | 1 | text_sys: prints "/Orbiting:"-style location text (print_record_str of the location record, then the moon... |
| `d3:15:0A:9E` | - | 1 | op 69 EOS News (text $F500, Next/Previous) |
| `d3:15:0B:26` | `draw_news_item` | 1 | EOS News (69): header with "From:" and "Topic :", then the item chosen by the type $E006; EB57 copies the... |
| `d3:15:0C:91` | `news_type_dispatch` | 1 | JMP ($ECA5) through the word table $ECA7 indexed by the news type $E006; handlers include $EE63 and $ECBD; all handlers and the sentence rules: [`news.md`](news.md) |
| `d3:15:0C:BD` | `news_text_a` | 1 | news item text: op 1F item list, load_record kind 4, op 3C print_str_wrap |
| `d3:15:0E:63` | `news_text_b` | 1 | news item text: op 0F read_sectors then op 1F item |
| `d3:1F:01:00` | `class_picture_load` | 1 | op 0F read_sectors of a bitmap into $E400 and op 26 blit; one of the per-class loaders |
| `d3:1F:01:40` | `class_picture_dispatch` | 1 | after clearing the panel (op 0C) selects by $F46A - 8 one of the bitmap loaders at $E100-$E188 (advanced... |
| `ram:ADD1:-:09335aee` | `op_return_2` | 1 | LDY #2; RTS: end of an op routine that uses 2 bytes |
| `ram:D613:2:81b219a6` | `draw_demand_screen` | 1 | screen 51 (Demand, Index): static row; body is the op list at $D629 |
| `ram:D8C9:2:4affebff` | - | 2 | the first 7 / 2 bytes of the two helpers only |
| `ram:D8C9:2:97200a13` | - | 1 | `$D8C9`: draws A icons of kind X in rows (x from `$65` step `$11`, wrap at `$BA` to next row, y from `$20`... |
| `ram:D8FE:2:7f3d8f38` | - | 1 | `$D8FE`: draws the Research Goal radio marks (`$7E` unselected, `$7F` selected at `$D005` / `$D009`) |
| `ram:D95A:1:5fbc79f9` | - | 3 | variant of the Adds/Uses printer (same code in another image) |
| `ram:D95A:1:e3b0c442` | - | 1 | static row: same entry address as the Adds/Uses printer in other images |
| `ram:D967:2:23df8046` | `draw_tech_level_screen` | 1 | screen 53 Tech Level: letter and number of the player ($F430+p, $F434+p) and Tech Points = ((letter-A)*100... |
| `ram:DACF:2:e3dc938f` | `draw_demand_words` | 1 | prints two consecutive words of the Demand list ("Demand ", "Up over 10%", ...) three times at $DA72-1 and... |
| `ram:DAEF:2:1d34b895` | `draw_modules_in_activity` | 3 | Modules In Activity: and the names of the up to four modules (+$3C-$3F of the technology record, $64 = none) |
| `ram:DBB5:2:6e340b9c` | - | 1 | `$DBB5` draws the balance panel and the slot 8 menu |
| `ram:DBB5:2:e3b0c442` | - | 1 | the same entry, 0 bytes seen |
| `ram:DBB5:2:f66d0942` | `draw_bank_balances` | 1 | EOS Bank (56): Cash/O/Hand $F012, Savings(7%) $F01A, Loans(10%) $F01E, Loan Limit $D0F4 |
| `ram:DD41:2:f66d0942` | `draw_bank_menu_slots` | 1 | EOS Bank (56): frame and op 09 slot for the Up/Dn/Ok keys |
| `ram:DDD9:2:42818bcc` | - | 2 | op 57 Income Summary |
| `ram:E601:-:f66d0942` | - | 1 | variant of text_sys (location text) in another image |
| `ram:E725:-:f1bc61ad` | - | 1 | op 61 Who Winning (d3 track $14) |
| `ram:E7DB:-:f722651c` | `draw_tech_level_grid` | 1 | Who Winning (61): for the 16 technology records and 4 players draws a coloured box per level letter... |
| `ram:E867:-:c4a41344` | `draw_player_scores` | 1 | Who Winning (61): player name, then "Tech" with u16 $F022 and "Mission" with u16 $F024 of the player... |
| `ram:E90B:-:9527bb73` | `draw_player_scores` | 1 | Who Winning (61): player name, then "Tech" with u16 $F022 and "Mission" with u16 $F024 of the player... |
| `ram:E90E:-:6e340b9c` | - | 1 | "Module Summary for <name>": per module 9-27 the name, modules in commerce, charge, modules in research,... |

Variables: screen scratch (`$80-$8E`, `$0400-$0BFF` text page, `$0F00-$0FFF`),
`draw_dest`, `$C4-$DF` (picture bytes), `$9200-$9207` colour tables, `$923E`
class icons. Game values are only read.

Screens: all of them draw through `ui` parts. Screens whose whole drawing is
a `ui` routine: View menu 34 (`draw_view_menu_item`), EOS News 69, Who
Winning 61, Income Summary 57, Module Summary 77, Tech Level 53, Demand 51,
Modules in Activity, world picker 36, class pictures (`class_picture_dispatch`).

### 2.4 storage

What it does: sector and track I/O. The `$0800` loader of op 0F (seek, nibble
read, 6-and-2 decode, write sector, encode) is the same code on the three disks.
The ops 0E, 0F, 27, 3E, 3F, the early boot-time nibble reader, and the two
disk checks (`check_disk_signature` reads the "EOS" signature of a mission
disk). Rules of the file layout are in `storage.md`.

| key | name | variants | what |
| --- | --- | --- | --- |
| `d1:02:00:1C` | `seek_then_read_track` | 1 | 3 bytes: JSR $BCD4 (seek to the track in A), then runs into the read-track routine at $BF1F; entered from... |
| `d1:02:00:1F` | `read_track_early` | 1 | Boot-time RWTS: reads the 16 sectors of the current track (loops BD21/BC10 until the table at $BF74 is... |
| `d1:02:02:04` | `step_head_phase` | 1 | Early RWTS: Y = ($BC0C AND 3)*2 OR $60, reads $C081,Y (switches on a stepper phase for the current half-track) |
| `d1:02:02:11` | `wait_head_delay` | 1 | Early RWTS delay loop (LDA #$28 then nested SBC loops, 14 bytes), run between head steps |
| `d1:02:02:21` | `read_address_field_early` | 1 | Boot-time RWTS: finds the address field (D5 AA 96), decodes the 4 bytes volume/track/sector/checksum into... |
| `d1:02:03:03` | `early_entry_table` | 1 | Jump table at the head of the early RWTS: JMP $BF00 (track read with seek), JMP $BD21 (address field), JMP... |
| `d1:02:03:10` | `read_data_field_early` | 1 | Boot-time RWTS: finds the data field header (D5 AA AD) in the slot 6 drive and decodes 342 nibbles through... |
| `d1:02:03:D4` | `seek_track_early` | 1 | Boot-time RWTS: steps the head with the phase table at $C080+offset (BD04/BD11 delays) from the track in... |
| `d1:07:02:52` | `op_3E_xor_page` | 1 | Op 3E: EOR $BA00,Y into $EF00,Y for 256 bytes (the arguments are ignored) |
| `d1:07:03:03` | `op_3F_load_row` | 1 | Op 3F n: row n>>3 is the block; if it differs from $3C runs 27 $3C 02 then 27 block 01; then op 11 kinds 7... |
| `d1:07:03:31` | `op_27_block_io` | 1 | Op 27 (block cmd): block number to $3C, builds sector number 70 + 10*block (track from $9C5E, sector from... |
| `d1:07:04:B3` | `op_0E_disk_position` | 1 | Op 0E (a b): sets $3E, motor on ($C0E9), JSR $BC03 until Z, motor off ($C0E8); positioning in the early... |
| `d1:07:04:CA` | `op_0F_sector_io` | 1 | Op 0F (track sector cmd n page): copies 4 bytes to $0B00-$0B03, n to $9BC9, page to $51 and $50 = 0; n... |
| `d1:0D:0C:04` | `rwts_sector_io` | 1 | sector I/O of the $0800 loader: $0B00 drive (1/2), $0B01 track, $0B02 sector, $0B03 mode (2 = write, else... |
| `d1:0D:0C:E1` | `rwts_seek_track` | 1 | A = target half-track; moves the head from the track in $0BF9,X to it (step_head $09DC) and stores it |
| `d1:0D:0D:0F` | `rwts_phase_on` | 2 | AND #3, ROL, ORA #$60, TAX, LDA $C080,X: turns on one stepper phase (A = phase number, $52 low bits at $0A0F) |
| `d1:0D:0D:1D` | `rwts_delay` | 1 | delay loop: A x about 13 cycles x 255 |
| `d1:0D:0D:E2` | `rwts_motor_on` | 1 | LDX #$60; reads $C08E (read mode), $C089 and $C0E9+drive ($0B00): drive on and selected |
| `d1:0D:0E:12` | `rwts_decode_6and2` | 1 | combines the 86 two-bit values of $0800 with the 256 six-bit values of $0700 into 256 bytes at ($50) |
| `d1:0D:0E:2A` | `rwts_read_data_field` | 1 | finds D5 AA AD, reads 86+256 nibbles through the $09D2 table into $0800 and $0700, checks the checksum and... |
| `d1:0D:0E:86` | `rwts_read_address_field` | 1 | finds D5 AA 96 (up to 3 x 256 tries), decodes volume, track, sector, checksum into $2C-$2F, checks DE AA;... |
| `d1:0D:0E:D6` | `rwts_read_nibble` | 1 | waits for bit 7 of $C08C,X |
| `d1:0D:0E:DC` | `rwts_step_head` | 1 | steps the head by phases from the track in $0BFE to $52 with the delays $0A1D, one half-track per call |
| `d1:0D:0F:56` | `rwts_write_sector` | 1 | writes the data field: sync bytes, prologue D5 AA AD, 342 nibbles from $0800/$0700 through the table $0A28... |
| `d1:0D:0F:E3` | `rwts_write_nibble` | 3 | three entry points of one write-with-delay routine: CLC / PHA PLA (delay) / STA $C08D,X; ORA $C08C,X |
| `d1:0D:0F:ED` | `rwts_encode_6and2` | 1 | the inverse: splits the 256 bytes at ($50) into $0700 and $0800 before a write (called when $0B03 = 2) |
| `ram:0856:-:75004232` | `rwts_write_sector` | 2 | writes the data field: sync bytes, prologue D5 AA AD, 342 nibbles from $0800/$0700 through the table $0A28... |
| `ram:ECEF:-:543ff783` | `check_disk_signature` | 2 | compares $F540-$F542 with "EOS" and $F543 with the table $EC3A indexed by the wanted kind $E020; on... |
| `ram:ECEF:-:e3b0c442` | `check_disk_id` | 1 | static; static; In image I30e3681a (E9D2 overlay, part $14) tests $F540-$F543 (news_text+64..67) for "EOS"... |

Variables: `$0B00` drive, `$0B01` track, `$0B02` sector (RWTS parameters),
`$0BF9`/`$0BFE` head position, `$0800`/`$0700` nibble buffers, saved quarter
`$4031`, `$4032-$4035` (permits copy), part `$14` of the make routine.

Screens: Save Game (5D) and Old Game (via 5B) use it; Make M-Disk (op 63,
not read). No screen draws from it directly.

### 2.5 util

What it does: very small helpers that belong to no screen: delay loops (a
loop count A x 65536 passes, or `$A0 x 256`), a copy of the stub that
`$E6B8` swaps into zero page to read the ROM id byte `$FBB3` with the
language card state saved, a swap of 13 bytes `$F0-$FC`, the calculator zero
test, a "charge to `$80` and `charge_prev`" copy.

| key | name | variants | what |
| --- | --- | --- | --- |
| `d1:08:0C:2D` | - | 1 | busy-wait delay (nested loop $A0 x 256) |
| `d3:12:06:B8` | - | 1 | runs the stub at $F0: reads ROM byte $FBB3 into Y (machine id) with the language card state saved and... |
| `d3:12:06:C4` | - | 1 | swaps 13 bytes between $F0..$FC and a table at $E6EE (the stub run by $E6B8) |
| `d3:13:08:FB` | - | 2 | delay: A x 65536 loop passes |
| `ram:00F0:-:6e340b9c` | - | 1 | zero-page copy of the stub swapped in by $E6B8 (bank switch plus ROM id read) |
| `ram:00F3:-:6e340b9c` | - | 4 | not code: zero-page bytes calc_a/calc_b (image I058d89f9) that the dossier builder read as a BRK list; no... |
| `ram:EFEB:-:b11a899c` | `test_calc_a_zero` | 1 | Returns Z set when calc_a ($F4-$F7) is 0 and Z clear otherwise |

The rows `ram:00F3:-:6e340b9c`, `ram:00F6:-:6e340b9c`,
`ram:00F9:-:6e340b9c`, `ram:00FC:-:6e340b9c` are zero-page data, not code, as
said in section 1; the one row above with 4 variants stands for them.

Variables: `calc_a`/`calc_b` (`$F4-$F7`, ops 28-2F), `$F0-$FC` stub.

Screens: none.

### 2.6 setup

What it does: starting and loading a game. Op 5B (`$E932`) the start menu
(New Game, Old Game); op 5C (`$E9D2`, part `$14`) the mission list and
**making the mission disk**: it reads the mission record from the archive
disk, prepares the state, asks for a disk (`5A 02`), shows the goal (`6F`) and
writes 70 sectors and the 16 blocks to the mounted disk (rule R1 of
`setup.md`); `EC06` loads the option toggles; `EE06` randomises planet data
(Search Life only). Op 3A (`$B5B3`) is the Players screen, op 3B the Player
Type? screen (type 0 opens 3B; type 1 Player, type 3 Apple/computer; a type 2
turns into 1 at the first settlement). The Goodies toggles (op 33: Shuttles,
Sponsors, Ads, Sound) flip bits of `$16 ^ $10`, `$19 ^ 2`, `$1A ^ 1`, `$1F ^ 1`
(R4 of `setup.md`). The routine that saves the game (op 5D, `$EBA6`) is in
`setup.md` R3 (that note names no key for it).

The mission start ends with the op-05 list `30 00 / 6F 02 / 3A 00`, which
runs op 30 and so the settlement once (quarter 0 to 1).

| key | name | variants | what |
| --- | --- | --- | --- |
| `d1:0F:09:B3` | `choose_player_type` | 1 | op 3B (Player Type?). Draw part: texts "Player Type?", "New Player", "Computer", slot 7 with two cells.... |
| `d1:0F:0A:B3` | `handle_players_screen` | 1 | op 3A. Argument 0 draws the Players screen: sets $60=$3A, stores the player record, menu bar, "It is now... |
| `ram:B5B3:-:27c2bc63` | `handle_players_screen` | 2 | variant of the row above: same address, 8 bytes, seen=static, image I0b69dd09 |
| `ram:E932:-:d37e13fc` | `choose_new_or_old_game` | 2 | Op 5B. Argument 0 draws "Start A..", "New Game", "Old Game" (slot 7, handler 5B). Cell 0 opens the mission... |
| `ram:E9D2:-:0e6d2825` | `load_mission_make_disk` | 3 | Op 5C. Argument 0 draws the mission list: "Missions..", reads track 0,5,10,..30 sector 0 of the archive... |
| `ram:EC06:-:5a08dad8` | `load_option_flags` | 1 | Copies mission header bits to zero page: $1A = $401B AND 1, $19 = $401B AND 2, $16 = $401B AND $10, $1D =... |
| `ram:EE06:-:b518d349` | `randomise_planet_data` | 2 | Run by the mission load only when bit 3 of $401A is set. For each planet block 9..1 (kind 0) and 14... |

Variables: `$0004` quarter_no (written only by op 60; 0 at the start of a
mission), player type `$F026` (0 empty, 1 player, 2 the same before the first
settlement, 3 computer; the computer test in `turn.md` is "type >= 3"),
option bytes `$16`, `$19`, `$1A`, `$1F`, `$401A`, `$401B`, permits `$920C-$920F`,
mission data `$4039` (mission_quarters), `$403A` (tech goal), `$403C`
(mission points goal), saved quarter `$4031`, record index cells `$05` (player),
`$0B`, `$0D`, `$07`, `$06`.

Screens: 5B Start, 5C missions, 3A Players, 3B Player Type?, 33 Goodies
(toggles), 6F Mission Goal (shown at the start); the boot code leads into 5B.

### 2.7 turn

What it does: ends a quarter. Only the Next Quarter cell of 3A (slot 8,
`$B672`) starts it. It calls the computer players (`5E n`, four times), op
30 (`end_quarter`, "Wait.."), which runs the settlement (op 60, the 14 steps of
section 4), the winner test (`$B74B`) and chooses the next screen (end of
mission with `61 02`, or `69 02` EOS News and back to `3A`). This subsystem
owns the sequence; the steps themselves are mostly `economy`, `scoring`,
`events`, `opponents` and `construction` code (see section 3 for the disputed
ones).

| key | name | variants | what |
| --- | --- | --- | --- |
| `d1:0F:08:B8` | `end_quarter` | 1 | op 30, section 4.1 |
| `d3:10:01:00` | `run_quarter_chain / settle_quarter` | 1 | op 60: the 14 steps of 4.3, `INC $0004` at $E12B |

Variables: `$0004` quarter_no, `$0012` winner bits (set by the winner test;
bit(p) of the winners), the settlement counters `$E05C`, `$E060`, `$E064`,
`$E068`, `$E06C` (per player: research tries, tries for modules 24-26,
scoring quotas, a permit-like flag for planets >= 4), `$E004` (kind-7
record offset of player p: 00 20 40 60), `gen_ptr` (news queue pointer; the
queue `$4050-$41FF` is cleared at each settlement), `$4039` mission_quarters.

Screens: 3A Players (slot 8 Next Quarter, `$B672`), then 61 Who Winning
(`61 02` at the end) or 69 EOS News (`69 02`) and back to 3A. The wait text
"Wait.." is op 30. The computer players show the Module Summary screen and
"is building his station.." messages while they act.

### 2.8 economy

What it does: money and the value of technology and modules. Bank (op 56,
`$DB6E`: Deposit, Withdrawal, Pay Loan, Make Loan, a keypad with the step 100
when the input is `$82` or `G`, else 1), the three trades between players
(6A module, 6B tech level, 6C cash, with 6E to choose the recipient), the
figures of the Charging screen (op 50) and the income summary with the **loan
limit** `max(500, profit / 5)` tenths. In the settlement: interest, drift of
technology values, charge ranking, use percentage, income, upkeep and price
changes (section 4). The names `turn.md` and `setup.md` give to the same
settlement routines differ (section 3).

| key | name | variants | what |
| --- | --- | --- | --- |
| `d1:0B:0C:74` | `compute_commerce_figures` | 1 | figures of the Charging screen (50) for module type $0B: modules in commerce, modules last quarter, % use,... |
| `d3:0F:01:8C` | `trade_module` | 1 | op 6A |
| `d3:0F:02:D3` | `trade_tech_level` | 1 | op 6B |
| `d3:0F:04:15` | `trade_cash` | 1 | op 6C |
| `d3:0F:05:5B` | `give_trade_to_player` | 1 | op 6E |
| `d3:10:01:33` | `apply_interest_reset_players / roll_player_accounts` | 1 | 4.3 step 1 |
| `d3:10:05:CE` | `drift_technology_values / grow_technologies` | 1 | 4.3 step 5 |
| `d3:10:07:94` | `compute_module_rating / compute_use_percent` | 1 | 4.3 step 7 |
| `d3:10:09:39` | `credit_module_income / pay_income` | 1 | 4.3 step 8 |
| `ram:D728:2:47612945` | `random_delta_sign_part` | 1 | middle of the op 55 routine $D6E5: zeroes calc_a+1..3, then op list on $D0BC / $F418; part of a random... |
| `ram:DB6E:2:4a2e2a35` | `handle_bank_screen` | 4 | op 56 handler (see 4.1-4.4) |
| `ram:DC5D:2:a93c764d` | `check_bank_amount` | 1 | EOS Bank: accepts the changed amount $D0DC only when it fits: Deposit <= cash, Withdrawal <= savings, Pay... |
| `ram:DCDD:2:2e17ffcd` | `apply_bank_transaction` | 1 | EOS Bank: applies $D0D8 to cash $F012 and savings $F01A or loans $F01E according to $DB6D: 0 Deposit... |
| `ram:DEF6:2:2e6bcd5c` | `compute_income_summary / sum_income_figures` | 1 | not in the group; called by the bank draw (4.5) |
| `ram:ED46:-:2d1c0a2b` | `pay_module_upkeep / pay_upkeep` | 7 | 4.3 step 12 (the listing misaligns at $ED42; the routine starts at $ED46 `LDX #$03`) |
| `ram:EDE7:-:03e13a5a` | `raise_module_prices / roll_module_price_changes` | 11 | 4.3 step 13 |

Variables: cash `$F012` (u32, low half `$F014`), savings `$F01A`, loans
`$F01E`, loan limit `$D0F4`, amount in the keypad `$D0D8` (candidate `$D0DC`),
bank mode `$DB6D` (0 Deposit .. 3 Make Loan), trade amount `$E020` and op
selector `$E004`, charges `$F1BC+4m` (now) and `$F20C+4m` (last quarter), use
percent `$F1CC+(m-9)`, module counts `$F028+2m` (owned), `$F106+2m` (in
research), `$F078+2m`/`$F12E+2m` (last quarter), module op cost `$F3E4`, price
`$F3DC`, record fields of the player record `+$16` (cash before the
settlement), `+$1A` savings, `+$1E` loan; the technology record `+$10`
value_now, `+$14` value_prev, `+$18` the factor f, `+$2D` sponsor, and
per player p the level letter `$F430+p` and number `$F434+p` (`services.md`
4.6). `turn.md` 4.3 steps 6, 7 and `activities.md` R10 call `+$38+p` the
"level number" (advertising changes it too); the two readings of `+$30..+$3B`
are not reconciled in these notes.

Screens: 56 EOS Bank, 6A/6B/6C trades, 6E Trade With.., 50 Charging (figures
from `compute_commerce_figures`; the handler is `activities`), 57 Income
Summary, 53 Tech Level, 51 Demand.

### 2.9 construction

What it does: stations and modules. Station slots (op 40: 32 slots per
player; first station free, later ones cost 250.0 and need a permit
`$920C[p]`), the 12x12 grid `$F2A0` (value `$64` empty, module index at the
anchor, `$6E` + anchor cell elsewhere in the 4x4 footprint) with the state byte
`$F330` (low nibble rotation, high nibble use state: 0 Research, 1 Commerce,
2 Inactive), module list (op 37, with the technology need), placing (op 41,
payment of the price or one "ready on shuttles" module), the use state (op 47
and the support check of Life, Galley/Gym, Power), delivery of cargo (op 49,
`$E290`), the class of a modular station (`classify_station`, recomputed at
each draw of 41), class choice (op 35), scrolling (op 6D) and the fuel rule
(op 42). In the settlement: station bonuses and the space-colony supply chain
(section 3 lists the disputed rows).

| key | name | variants | what |
| --- | --- | --- | --- |
| `d1:08:00:4A` | `show_support_balance` | 1 | op 44 handler: Living/Galley/Power lines with Have ($F284 $F288 $F28C) and Using ($F282 $F286 $F28A) and a... |
| `d1:08:01:11` | `support_covers_demand` | 1 | carry set when the supply word ($C2,X..) of a total is at least the demand word ($C0,X..) |
| `d1:08:02:0E` | `check_support_for_use_change` | 1 | activate/deactivate test of op 47: adds or removes the module life/galley-gym/power fields to the station... |
| `d1:08:03:DD` | `set_module_use_state` | 1 | applies a new use state (sel_cell, $DD0B) to the module at $D052: old state from $F330 high nibble... |
| `d1:08:05:B2` | `choose_module_use` | 1 | op 47 handler: "Use for:" Research / Commerce / Inactive (support modules: Support / Inactive, cell 1... |
| `d1:08:08:28` | `set_class_bit_if_enough` | 1 | A >= 7: $F46A \ |
| `d1:08:08:37` | `get_cell_connection_bits` | 1 | neighbour lookup of the grid: for row $8D col $8E returns carry set (and $90 anchor cell, $91 module, $92... |
| `d1:08:08:5B` | `find_module_at_cell` | 1 | tail of the routine entered at $D737 (key d1:08:08:37): C=1 when the grid cell (row $8D, column $8E) holds... |
| `d1:08:08:F1` | `offer_module_placement` | 1 | op 45 handler: shows the module picture, name, crew, Life/GGym/Pwr columns, "Buy" price and COH cash or... |
| `d1:08:09:36` | `fill_module_footprint` | 1 | writes A into the grid $F2A0 for every non-$1E tile of the 4x4 footprint (module_buf+48 tiles) of the... |
| `d1:08:09:9B` | `classify_station` | 1 | counts the modules of each type on the 12x12 grid into $D058+type, then sets bits of the station class... |
| `d1:08:0A:55` | `check_module_joins_station` | 1 | for the 2x2 core cell of the module being placed, tests each of 4 sides: the side bit of... |
| `d1:08:0C:38` | `place_module_on_grid` | 1 | op 41 handler: draws the 12x12 grid; selects a cell; with $20=1 (placing) checks inside grid ($6D=0),... |
| `d1:08:0C:74` | `station_grid_tail` | 1 | end of the screen 41 draw ($D338): loop over the 144 cells ends at $D374, then classify_station and the op... |
| `d1:08:0D:32` | `fill_default_station_name` | 1 | copies the 4 bytes at $D23E (pstr "New") into $F460 for an empty station slot |
| `d1:08:0E:00` | `choose_station_slot` | 1 | op 40 handler: lists the 32 station slots of the player ($D004[player] base 0/32/64/96); first station... |
| `d1:0F:0D:2C` | `list_available_modules` | 1 | op 37 handler: builds the module list at $B1C3 (64 entries, pages of 16) from module 0..38; a module with... |
| `d1:0F:0F:1A` | `count_completed_dry_docks` | 1 | saves the current station record, loops over the 32 station records of the player ($AE2C[player]..+31) and... |
| `d1:10:00:2F` | `append_class_choice` | 1 | stores A at $ADD4+X and increments X (adds one entry to the class choice list) |
| `d1:10:01:30` | `list_class_choices` | 1 | op 35 handler: builds the class list at $ADD4 from the station class $08 ($F46A): Free Form, Class 2, one... |
| `d3:12:03:4D` | `show_station_class_info` | 1 | op 42 handler: draws station name, class (icon $923E[F46A], name list1), start quarter, S Crew/M Crew,... |
| `ram:B22C:-:1ab130c9` | - | 1 | variant of the module list handler in another image |

Variables: grid `$F2A0`, state `$F330`, station header record `$F460` (kind 7,
20 bytes) and body `$F280` (kind 8, 320 bytes), class `$F46A`
(`$20 | mask`; 7 is Cargoliner), complete `$F46B`, quarter started `$F46C`,
location `$F46F`/`$F470`, fuel `$F28E`, cargo counters `$F290-$F293`, supply and
demand totals `$F280-$F28C`, module counts `$D058+type`, permits `$920C`,
`$921E` (Propulsion Units), `$AE2B` (completed Dry Docks), message code `$6D`
(reason) and `$6E` (verb), rotation `$0C`, module `$0B`, anchor `$80`.

Screens: 40 What Space Station?, 41 grid, 42 class info, 44 Life/Galley/Power
summary, 45 Place, 47 Use for, 48 "Did not place module..", 35 Select A New
Module/Class, 37 module list, 49 Deliver, 6D Station Up/Down/Left/Right, 31
Tools Menu (Stations).

### 2.10 activities

What it does: the player actions of Tools Menu that are neither stations
nor money: the Activities list (op 38: the 16 technologies, with the "demand
index" `value_now`), module charge (op 50, Chrg Up/Chrg Dn in steps of 1.0 or
0.1, floor 0), research goal (op 52: 1 Enhancements, 2 Breakthroughs), probes
(op 64: Launch Probe costs 40.0, record kind 2), shuttle missions (op 65, list;
op 66 Load Module; op 67 the schedule generator) and Advertise (op 68). Ops 54
(demand change) and 59 (sponsor flag) are helpers of these screens.
The delivery of scheduled modules in the settlement (kind-5 records) is a
hypothesis in `turn.md`; `setup.md` calls it `construction` (section 3).

| key | name | variants | what |
| --- | --- | --- | --- |
| `d1:0B:0B:2B` | `set_module_charge` | 1 | op 50 handler `$D42B` (bank 2): last-quarter figures, Chrg Up / Chrg Dn |
| `d1:0F:0C:F0` | `show_activities` | 1 | op 38 handler `$B3F0`: list of the 16 technologies, Tools Menu / Modules.. / Advertise.. |
| `d3:11:02:91` | `launch_probe` | 1 | op 64 handler `$E291` (arg 0 draw, 1 select, 2 store a probe) |
| `d3:11:04:C7` | `show_shuttle_missions` | 1 | op 65 handler `$E4C7`: schedule list, mission cargo bay |
| `d3:11:06:E4` | `load_shuttle_module` | 1 | op 66 handler `$E6E4`: module detail, Load Module, paging |
| `ram:B3F0:-:39b3bff2` | `show_activities` | 2 | the same handler in other images (draw path only; entry only) |
| `ram:D75B:2:69734468` | `load_module_use_counts` | 1 | copies the four u16 counters of module type $0B ($F106+2m, $F12E, $F156, $F17E: in research, in research... |
| `ram:D79A:2:a0a8f946` | `set_research_goal` | 3 | op 52 handler `$D79A` (bank 2) |
| `ram:DB52:2:098d51e0` | `select_activity_module` | 3 | clamps $0B to 9-27 (else 9), patches it into the load_record op ($DB6A) and the build_picture ops ($D494,... |

Variables: probe records (kind 2, `$5E00+4i`, marker `$64`, cost 400 tenths),
shuttle mission records (kind 5, 20 bytes, `$67EC+20(i+1)`, up to 128),
`$F45C+x` cargo owner, `$F450-$F452` (type, flight number, launch quarter),
`$F1AF+m` research goal of the player, `$F3E4`, `$F3E0`, the technology record
`+$38+p` (advertising effect, cap 200), `$1A` Ads toggle, `$D0D0`/`$D0D4`
(demand change), `$8C` sponsor flag.

Screens: 38 Activities, 50 Charging, 52 Research Goal, 54 Demand (helper),
51 Demand/Index, 64 Probes, 36 pick a world, 65 Shuttle Mission, 66 Load
Module, 68 Advertise, 31 Tools Menu (Commerce, Research, Probes, Shuttles).

### 2.11 events

What it does: the random things of a quarter. News queueing (ops 62 and 7A:
`queue_news` appends 7 bytes at `gen_ptr`), and the random draws of the
settlement that produce news: the technology factor change with four events a
quarter (op 55), module results (research rolls: Enhancements and
Breakthroughs) and the sponsor roll. Research rolls (`$EA84`) and the sponsor roll (`$EC95`) are disputed
between the notes (section 3: `turn.md` economy, `setup.md` events), so they
are not in the table. Random numbers come from the generator described in
`rng.md`; section 4.7 of `turn.md` lists the draws in order.

| key | name | variants | what |
| --- | --- | --- | --- |
| `ram:EF46:-:0dcc7c9a` | `queue_news` | 4 | ops 62/7A: 4.6 |

Variables: `gen_ptr`, the news queue `$4050-$41FF` (stops at `$40FB`),
news types (0 topic, 1 technology, 2 sponsor, 3/4 Mission points, 5 op cost
rise, 6 cost rise, 8 technology factor, 9 loan), kind-4 news records
(`$6600+16r`), `$6F` (a random number below 90, redrawn when r >= 89).

Screens: 69 EOS News (`draw_news_item`, `news_type_dispatch`), the topic
news after an even quarter.

The full rules (queue layout, every generator with its draws, the sentence
of each type and the screen) are in [`news.md`](news.md). The queue holds 61
items (`$4050-$41FA`), not "stops at `$40FB`" (`news.md` 2.1).

### 2.12 opponents

What it does: the computer players. Op 5E n (`$E5C4`) for each of the four
players with type >= 3: builds one station per quarter from a plan table
(`computer_station_plans`), switches modules between commerce and research
by a quarterly percentage table, sets charges and multiplies cash by 1.07.
Only one routine of the group is game logic; the other keys of its address are
the same code with operands patched by the code itself.

| key | name | variants | what |
| --- | --- | --- | --- |
| `d3:13:05:C4` | `play_computer_player` | 1 | op 5E n, section 4.2 |
| `ram:E5C4:-:1195c822` | `play_computer_player` | 5 | the same code with operands patched by the code itself ($E5DC, $E619, $E634, ...) |

Variables: the player record (+$26 type, +$16 cash, +9 station build step,
+$28 module counts), grid `$F2A0`, `module_count[m]`, `research_count[m]`,
`research_goal[m]`, `charge[m]`, the tables `computer_station_plans`
(two tables at d3 track `$13` sector 1, offsets `$58` and `$68` in `turn.md`
4.2), `computer_research_odds` (the same sector, offset `$78`).

Screens: none of its own; the Module Summary screen (`ram:E90E:-:6e340b9c`)
and the messages "is building his station.." and "is changing status on
modules.." are shown while a computer player acts (from 3A Next Quarter).

### 2.13 scoring

What it does: Mission points, technology points and the winner. The
settlement step that awards Mission points to stations and probes
(`award_mission_points`, 22-byte entries per location in the planet record,
claimed bits per owner), the winner test (`find_mission_winner`: a player
counts when tech points >= mission `+$3A` and Mission points >= mission
`+$3C`; the largest sum wins, a tie sets both bits) and Tech Points per
technology. `turn.md` also gives `scoring` to the Mission-point steps
(`d3:10:05:61`, `d3:10:04:65`) where `setup.md` says `turn`, and `setup.md`
gives `scoring` to the Technology-level step (`$EB64`) that `turn.md` calls
`economy`. These are in section 3, not in the table.

| key | name | variants | what |
| --- | --- | --- | --- |
| `d1:0F:08:4B` | `check_mission_goal / find_mission_winner` | 1 | B74B, 4.5 |

Variables: tech points u16 `$F022` (+34), Mission points u16 (+36), quotas
`$E064`/`$E068`, flag `$E06C`, planet record kind 0 at `$0400` (+`$CC` entries),
mission goals `$403A`, `$403C`, winner bits `$0012`, mission_quarters `$4039`.

Screens: 61 Who Winning (VICTORY! or No Winner, frames the players in
`$0012`), 3A (end test), 6F Mission Goal, 76 Stn Summary, 77 Mod Summary and 53
Tech Level (display only).

## 3. Where the notes disagree

`turn.md` (T11) and `setup.md` (T15) assign different names and `subsys` values to
the routines that op 60 runs, and where a `ram:` address has several keys the
two notes list the same keys with different values. The table lists every
key of such an address (35 keys in 11 address groups; the merge task T17
settles it); they are not in the tables of section 2. A few keys appear in
only one of the two notes (same address, another image); the cell of the other
note then shows the value of its other keys. Each row names both values.

| address group | keys | name and subsys in `turn.md` (T11) | name and subsys in `setup.md` (T15) |
| --- | --- | --- | --- |
| ram:E1B0:- | `d3:10:01:B0` | `count_station_bonuses` construction | `tally_station_flags` turn |
| ram:E234:- | `d3:10:02:34`, `ram:E234:-:251d21ce` | `find_station_of_class` construction | `find_station_record` turn |
| ram:E2E2:- | `d3:10:02:E2` | `supply_space_colony` construction | `assign_station_rows` turn |
| ram:E465:- | `d3:10:04:65` | `award_mission_points` scoring | `apply_site_effect` turn |
| ram:E561:- | `d3:10:05:61`, `ram:E561:-:e3b0c442`, `ram:E561:-:e585365f` | `score_stations_and_probes` scoring | `scan_sites_and_queue` turn |
| ram:E679:- | `d3:10:06:79` | `-` util | `copy_module_values_prev` turn |
| ram:E69F:- | `d3:10:06:9F`, `ram:E69F:-:e3b0c442` | `rank_charges` economy | `rank_players_by_module` turn |
| ram:EA84:- | `ram:EA84:-:2489cf22`, `ram:EA84:-:273b80ba`, `ram:EA84:-:bc8461bb`, `ram:EA84:-:c8ffdc7c`, `ram:EA84:-:cf856734`, `ram:EA84:-:e3b0c442`, `ram:EA84:-:fc7cfd61` | `roll_research` economy | `roll_module_results` events |
| ram:EB64:- | `ram:EB64:-:64601821`, `ram:EB64:-:ddb6b0ca`, `ram:EB64:-:e3b0c442` | `advance_technologies` economy | `update_tech_points` scoring |
| ram:EC95:- | `ram:EC95:-:698b1be4`, `ram:EC95:-:a4df7c2e`, `ram:EC95:-:e3b0c442`, `ram:EC95:-:f69a6cd0` | `assign_sponsors` economy | `roll_tech_event` events |
| ram:EE7A:- | `ram:EE7A:-:084452ab`, `ram:EE7A:-:236ad4ed`, `ram:EE7A:-:335d7e75`, `ram:EE7A:-:6a70f681`, `ram:EE7A:-:95868820`, `ram:EE7A:-:959e863a`, `ram:EE7A:-:cd9e1d21`, `ram:EE7A:-:e264758e`, `ram:EE7A:-:e3b0c442`, `ram:EE7A:-:f9c555c4` | `deliver_scheduled_modules` activities | `deliver_scheduled_modules` construction |

The two notes agree on the order of the 14 steps (section 4); they disagree
on what to call them. `turn.md` has the more detailed reading of the code
(each step with its constants), and `setup.md` R6 has the order and a shorter
description. The steps themselves do not depend on which name is used.

## 4. A quarter, step by step

Source: `turn.md` section 4 (HT3, HT4, HT7-HT13). Entry: Next Quarter in
screen 3A, slot 8, `$B672-$B6B2` in d1 track `$0F`.

1. **`5E 00` .. `5E 03`** (`play_computer_player`, `d3:13:05:C4`). For each
   computer player (type >= 3; others return at once): store records 1, 3, 6,
   7, 8; quarter 1 gives cash +50.0; build one station from the plan table
   ("is building his station.."), for each commerce/research cell draw
   rand(100) against `computer_research_odds[$0004]` and switch it ("is
   changing status on modules.."), set charges for modules 9-26 (charge =
   mean value x base charge x (100 + rand(10)) / 100000), set the research
   goal (1 if fewer than 5 in research, else 2), then cash = cash x 107 / 100.
2. **`30 00`** (`end_quarter`, `d1:0F:08:B8`). Prints "Wait..", stores the work
   records 1, 3, 6, 7, 8 and runs `60 00`, the settlement. After it: r =
   rand(32), if the new `$0004` is even: load kind-4 record r, k = rand(5);
   if the record's byte `+$0F` is 0 set it to 1 and queue news `62 00 r (10+k)`.
3. **`60 00`: the settlement** (`settle_quarter`, `d3:10:01:00`), fourteen
   steps in this order, each over all four players:
   1. **Accounts** (`roll_player_accounts`, `d3:10:01:33`): `last_quarter_cash`
      = cash; savings x 107/100; loans x 110/100; type 2 becomes 1; counters
      `$E05C`..`$E06C` = 0, `$920C` = 1; the news queue is cleared.
   2. **Station bonuses** (`d3:10:01:B0`, `$E1B0`; disputed, section 3): per station of class
      >= `$20`, bit 0 research tries, bit 1 scoring quotas, bit 2 +2 on every
      technology level number, bit 3 a permit, bit 4 tries for modules 24-26.
   3. **Space-colony supply** (`d3:10:02:E2`, `$E2E2`; disputed): Ore Mine 1 unit, Catcher,
      Mat Plant (up to 4), Fab Plant (up to 4); Space Colony completes at
      `+$0F` >= 40 and enough cargo; a Cargoliner next to a Fuel Depot gets
      fuel 20.
   4. **Mission points** (`d3:10:05:61` and `d3:10:04:65`, `$E561`/`$E465`; disputed):
      every station and every probe record that has arrived.
   5. **Technologies** (`d3:10:05:CE`, `$E5CE`; both notes: economy): `value_prev` = `value_now`, then 13 passes of
      `v = v x f / 10000 + 1`; if the high byte >= `$2B` then f -= 20; in the first
      four passes a random event draws a new f (op 55) and queues news.
   6. **Charge ranking** (`d3:10:06:9F`, `$E69F`; disputed): per commerce module the player with
      the lowest charge +2 on the level of the linked technologies, the highest
      -2; ties give nothing.
   7. **Use percent** (`d3:10:07:94`, `$E794`; both notes: economy): `use_percent[m]` from the player's
      level, the technology demand, the fair charge and the charge; clamp to
      0-250, stored +1.
   8. **Income** (`d3:10:09:39`, `$E939`; both notes: economy): demand from the technology values; use
      percentages are reduced by 1 until the total fits; per player
      cash += commerce count x min(use, 100) x charge / 100.
   9. **Research rolls** (`$EA84`, keys in section 3; disputed): per module in research: goal 1: 80 % one
      Enhancement else rolls at 10 % for a Breakthrough; goal 2: rolls at 20 %
      for a Breakthrough, else 10 % an Enhancement.
   10. **Technology levels** (`$EB64`, keys in section 3; disputed): points = 5 x Enhancements + 20 x
       Breakthroughs of the linked modules; letter/progress; Tech Points =
       sum of ((letter - 'A') x 100 + progress) x weight / 100; news `62 01`.
   11. **Sponsors** (`$EC95`, keys in section 3; disputed; only if `$0019 != 0`): per player a threshold S;
       a player at or above S becomes sponsor (`+$2D`), news `62 02`.
   12. **Upkeep** (`$ED46`; both notes: economy): cash -= module_count x op_cost for m = 39..0; op
       59 sponsors give research modules back last quarter's cost; **if cash
       < 0 then loan -= cash, news `62 09`, cash = 0.**
   13. **Price rises** (`$EDE7`; both notes: economy): for each module, 5 % chance op_cost x
       (12000+rand(1000))/10000 and 5 % chance cost x (11000+rand(1000))/10000;
       prices only rise.
   14. `$0004` += 1, then **deliveries** (`$EE7A`, keys in section 3; disputed: `turn.md` activities, `setup.md` construction): kind-5 records whose
       quarter equals the new `$0004` add to the module counts of the players
       named in the record (a hypothesis in `turn.md`); then up to 100 tries
       of rand(20) for a topic news.
4. **Winner test** (`find_mission_winner`, `d1:0F:08:4B`, `$B74B`): `$0012` = bits
   of the players with tech points >= `$403A` and Mission points >= `$403C`
   and the highest sum.
5. **End** ($B672 in `turn.md` 4.1): if `$0004 - 1` equals mission_quarters
   (`$4039`): `39 00`, `61 02` (Who Winning). Else if `$4039` != 0: `69 02`
   (EOS News), `3A 00`. Else (no quarter limit): `$0012` != 0 gives `61 02`;
   otherwise `69 02` and `3A 00`.

The step numbers above are those of `turn.md` 4.3 (it numbers the deliveries
as step 15 and `INC $0004` as step 14; the 14 calls of `setup.md` R6 group the
same code differently, so count by the names, not by the numbers).

Random draws (`turn.md` 4.7): the computer players draw rand(16) per new
station, rand(100) per commerce cell and rand(10) per module 9-26; op 60 draws in
steps 5, 9, 10, 11, 12, 13 and 14 (deliveries); op 30 draws rand(32) and rand(5).
Every op 62 call draws 1 to 4 more numbers.

## 5. For P8 and P9

### 5.1 Presentation entry points (P8.1)

Routines that draw a screen, by screen op (draw is argument 0 of the
handler unless noted). Keys are those of section 2 tables.

| screen | op | draw routine (key, name) | subsys |
| --- | --- | --- | --- |
| Start / New or Old Game | 5B | `ram:E932:-:d37e13fc` `choose_new_or_old_game` | setup |
| Mission list / make disk | 5C | `ram:E9D2:-:0e6d2825` `load_mission_make_disk` | setup |
| Players | 3A | `d1:0F:0A:B3` `handle_players_screen` | setup |
| Player Type? | 3B | `d1:0F:09:B3` `choose_player_type` | setup |
| What Space Station? | 40 | `d1:08:0E:00` `choose_station_slot` | construction |
| Station grid | 41 | `d1:08:0C:38` `place_module_on_grid` (cell picture `d1:08:0C:8C` `draw_module_cell`) | construction |
| Class info | 42 | `d3:12:03:4D` `show_station_class_info` | construction |
| Class / module choice | 35 | `d1:10:01:30` `list_class_choices` | construction |
| Module list | 37 | `d1:0F:0D:2C` `list_available_modules` | construction |
| Life/Galley/Power summary | 44 | `d1:08:00:4A` `show_support_balance` | construction |
| Place module | 45 | `d1:08:08:F1` `offer_module_placement` | construction |
| Use for | 47 | `d1:08:05:B2` `choose_module_use` | construction |
| Did not place.. | 48 | `d1:08:01:8A` (no name: op 48 handler) | ui |
| Activities | 38 | `d1:0F:0C:F0` `show_activities` | activities |
| Charging | 50 | `d1:0B:0B:2B` `set_module_charge` | activities |
| Research Goal | 52 | `ram:D79A:2:a0a8f946` `set_research_goal` | activities |
| Probes | 64 | `d3:11:02:91` `launch_probe` | activities |
| Shuttle Mission | 65 | `d3:11:04:C7` `show_shuttle_missions` | activities |
| Load Module | 66 | `d3:11:06:E4` `load_shuttle_module` | activities |
| World picker | 36 | `d1:0F:0F:E7` `draw_world_row` (a tail; the entry is the screen op) | ui |
| EOS Bank | 56 | `ram:DB6E:2:4a2e2a35` `handle_bank_screen` (panel `ram:DBB5:2:f66d0942` `draw_bank_balances`) | economy |
| Trade module / tech / cash | 6A, 6B, 6C | `d3:0F:01:8C` `trade_module`, `d3:0F:02:D3` `trade_tech_level`, `d3:0F:04:15` `trade_cash` | economy |
| Trade With.. | 6E | `d3:0F:05:5B` `give_trade_to_player` | economy |
| Income Summary | 57 | `ram:DDD9:2:b4eb4abb` (op 57) | ui |
| Tech Level | 53 | `ram:D967:2:23df8046` `draw_tech_level_screen` | ui |
| Demand, Index | 51 | `ram:D613:2:81b219a6` `draw_demand_screen` | ui |
| Who Winning | 61 | `ram:E725:-:f1bc61ad` (op 61; helpers `ram:E7DB:-:f722651c` `draw_tech_level_grid`, `ram:E867:-:c4a41344` `draw_player_scores`) | ui |
| EOS News | 69 | `d3:15:0A:9E` (op 69; item `d3:15:0B:26` `draw_news_item`) | ui |
| Module Summary | 77 | `ram:E90E:-:6e340b9c` | ui |
| Class pictures | 42 | `d3:1F:01:40` `class_picture_dispatch` | ui |
| View menu | 34 | `d1:10:02:7C` `draw_view_menu_item` | ui |
| Wait.. / next quarter | 30 | `d1:0F:08:B8` `end_quarter` | turn |

Helpers shared by many screens: "Adds / Uses" printer (`d1:08:06:5A`,
`d3:0F:02:83`, `d3:11:07:F1`: the same job in several images), module
picture builder (`d1:08:06:7E`), panel frame (`d1:08:03:5D`), picture
bit shuffles (`d1:10:09:34`, `d1:10:0A:50`, `d1:10:0A:69`, `d1:10:0A:E7`) and
the icon helpers `ram:D8C9:2:97200a13`, `ram:D8FE:2:7f3d8f38`. Screens 31, 33,
34, 39, 70-73, 76 and the screens of ops not read have no row: the notes do not
give a key for them (`screens.md` section 2 is the tree).

### 5.2 Rule routines (P9.1)

Each row: inputs (read) and outputs (written), as in the notes. Money is in
tenths. "Rule" points to the note section. These are the routines whose code
is a game rule; the draw code of the same screens is in 5.1.

| routine | rule | reads | writes |
| --- | --- | --- | --- |
| `d1:0F:08:B8` `end_quarter` | `turn.md` 4.1 | `$0004`, `$4039`, `$0012` | calls 5E, 60, winner test; chooses screen; news record flag |
| `d3:13:05:C4` `play_computer_player` | `turn.md` 4.2 | player type (+$26), cash, `$0004`, plan tables, `computer_research_odds`, grid | new station (grid, state, counts), cash x 1.07, charges `$F1BC+4m`, research goal, rand draws |
| `d3:10:01:00` `settle_quarter` | `turn.md` 4.3 | all four player records | `$0004` += 1 and everything below |
| `d3:10:01:33` `roll_player_accounts` | step 1 | cash, savings, loans | last_quarter_cash, savings x 1.07, loans x 1.10, counters, news queue |
| `d3:10:01:B0` | step 2 | station class `$F46A`, owner, planet | `$E05C/60/64/68/6C`, +2 on tech levels, `$920C` |
| `d3:10:02:E2` | step 3 | stations by planet, classes, counters `+$E` | `+$0E`, `+$0F`, `+$B`, `+$00` of the station body |
| `d3:10:05:61` | step 4 | stations, probe records | calls `d3:10:04:65` |
| `d3:10:04:65` | `turn.md` 4.4 | planet record entries, claimed bits, `$E064/68/6C`, station class and complete flag | Mission points (+36), claimed bits, quotas, news `62 03/04` |
| `d3:10:05:CE` | step 5 | technology `value_now`, factor f, `$921A`, `$6F` | `value_prev`, `value_now`, f, news `62 08` |
| `d3:10:06:9F` | step 6 | module_count, research_count, charge | level numbers `+$38+p`, `charge_prev` |
| `d3:10:07:94` | step 7 | levels, tech values, base charge, charge | `use_percent[m]` |
| `d3:10:09:39` | step 8 | `use_percent`, demand, counts, charge | `use_percent`, cash |
| `ram:EA84:-:2489cf22` | step 9 | research counts, goal, tries `$E05C/60` | Enhancements, Breakthroughs, `research_count_prev` |
| `ram:EB64:-:64601821` | step 10 | Enhancements, Breakthroughs, progress, letters, weights | letter, progress, tech points (+34), news `62 01` |
| `ram:EC95:-:698b1be4` | step 11 | letters, progress, `$0019` | sponsor `+$2D`, news `62 02` |
| `ram:ED46:-:4619582a` | step 12 | module_count, op_cost, sponsors, research_count_prev | cash, loan, `module_count_prev`, news `62 09` |
| `ram:EDE7:-:f63c8e4c` | step 13 | op_cost, cost, rand | last op_cost, op_cost, cost, news `62 05/06` |
| `ram:EE7A:-:335d7e75` | step 14/15 | kind-5 records, `$0004` | module counts of the named players (hypothesis), news `62 00` |
| `ram:EF46:-:0dcc7c9a` `queue_news` | `turn.md` 4.6 | `gen_ptr` | 7 bytes at `gen_ptr`, up to `$40FB`; draws 1-4 random numbers |
| `d1:0F:08:4B` `find_mission_winner` | `turn.md` 4.5 | tech points +34, Mission points +36, `$403A`, `$403C` | `$0012` |
| `d1:08:09:9B` `classify_station` | `services.md` 4.1 | grid `$F2A0`, state `$F330` | `$D058+type`, class `$F46A`, `$08`, `$921E` |
| `d1:08:0C:38` `place_module_on_grid` | `construction.md` R2 | grid, module record, cash `$F012`, ready count `$F0C8+2m` | grid, anchor, `$F330`, cash, message `$6D` |
| `d1:08:03:DD` `set_module_use_state` | R4 | `$F330` nibble, new state `$DD0B` | `$F330`, calls `d1:08:02:0E` |
| `d1:08:02:0E` `check_support_for_use_change` | R4 | module fields, supply/demand `$F282..`, `$D058/59` | totals `$F282..` (on success), `$F028+2m`, `$F106+2m`, crew `$F280`, code `$6D` |
| `d1:08:0E:00` `choose_station_slot` | R1 | cash, loans `$F01E`, permits `$920C`, slot records | name, `$920C`, `$F46C`, `$F46F`, `$F28E`, cash -250.0 |
| `d1:0F:0D:2C` `list_available_modules` | R3 | module tech letter/number, `$F430+p`, `$F434+p` | list `$B1C3` |
| `d1:0F:0F:1A` `count_completed_dry_docks` | R6 | the player's 32 station records | `$AE2B` |
| `d1:10:01:30` `list_class_choices` | R6 | `$08`, `$921E`, `$AE2B` | list `$ADD4`, class `$F46A` |
| `d1:0B:0C:74` `compute_commerce_figures` | `services.md` 4.2 | `$0B` (m), counters, charges, use percent, `$F3E4` | `$80-$8C`, `$D0C0-$D0CC` |
| `ram:DEF6:2:2e6bcd5c` `sum_income_figures` | `services.md` 4.3 | module counts, `$F3E4`, `$F016`, `$F01E` | `$D0E0-$D0FF`, loan limit `$D0F4`, `$D0F8` |
| `ram:DC5D:2:a93c764d` `check_bank_amount` | `finance.md` 4.3 | cash, savings, loans, `$D0F4`, `$D0DC` | `$D0D8` (accept) |
| `ram:DCDD:2:2e17ffcd` `apply_bank_transaction` | `finance.md` 4.4 | `$DB6D`, `$D0D8` | cash, savings or loans |
| `d3:0F:01:8C` `trade_module`, `d3:0F:02:D3` `trade_tech_level`, `d3:0F:04:15` `trade_cash` | `finance.md` 4.6-4.8 | offered amount, donor values | donor cash/count |
| `d3:0F:05:5B` `give_trade_to_player` | `finance.md` 4.9 | `$E004` (op), `$E020`, recipient | recipient `$F0C8+2m`, level or cash |
| `d1:0B:0B:2B` `set_module_charge` | `activities.md` R5 | charge `$F1BC+4m`, input code | charge (floor 0, no ceiling) |
| `ram:D79A:2:a0a8f946` `set_research_goal` | R12 | selected cell | `$F1AF+m` |
| `d3:11:02:91` `launch_probe` | R1-R3 | cash, probe records | cash -40.0, probe record (owner, ETA, world, body) |
| `d3:11:04:C7` `show_shuttle_missions` | R7 | player type `$F026`, kind-5 records | `$F026` = 2, calls op 67 three times |
| `d3:11:06:E4` `load_shuttle_module` | R8 | free slots, mass, cash, cost | cargo slots, owner byte, cash -cost, kind-5 record |
| `d3:11:08:95` `schedule_shuttle_missions` | R9 | quarter, random | kind-5 records |
| `ram:D728:2:47612945` `random_delta_sign_part` | `turn.md` 4.3 step 5 (op 55) | rand of `+$2E` of the technology record | the factor f (a hypothesis) |
| `ram:EC06:-:5a08dad8` `load_option_flags` | `setup.md` R4 | `$401B` | `$16`, `$19`, `$1A`, `$1F` |
| `ram:EE06:-:b518d349` `randomise_planet_data` | `setup.md` R1 | `$401A` bit 3 | planet data (Search Life only) |

Notes for P9:

* Op 11 kinds 7 and 8 (station header and body) are the other way round in
  `bytecode.md` section 6 (kind 7: index `$06`, 20 bytes to `$F460`; kind 8:
  index `$07`, 320 bytes to `$F280`). Follow R8 of `setup.md`.
* The `turn.md` settlement is the only place where `$0004` changes, and op 60
  runs only from op 30. A rule engine can therefore treat the quarter
  number as the output of the settlement.
* The routines in section 3 are the same code in both notes, with different
  names; use the step of section 4 rather than a name until T17 merges them.
* The delivery of module records (kind 5) at the end of the settlement is a
  `hypothesis` in `turn.md`; `construction.md` R7 delivery (op 49) is
  `inferred`.
* The bank does nothing per quarter (HF5); interest is in step 1 of the
  settlement only.
