# EOS: setup and storage routines (P7 T15)

Status: P7 T15. Each claim is marked **observed** (a run, probe or state diff shows
it), **inferred** (read from code or data) or **hypothesis**. Scratch:
`/home/ubuntu/eos/p7-work/t15` (`gen.py` builds the routine rows; the `.add.tsv`
files are merged later). A listing is `view.py dis --image $IMGDIR/<image> --from A
--to B --symbols $WORK/t10/syms/<image>.txt --ops $KB/ops.tsv`; the images and
ranges of every routine are in the `evidence` column of `subsys.add.tsv`.

## 1. Summary

* The 86 routines of the `setup` (73) and `storage` (13) groups are only 40
  different pieces of code (27 addresses of setup, 13 of storage): most `ram:` keys of one address are the same routine
  in images where the code patches its own op lists (`STX $EA8C` style operands such
  as `11 06 03`), so the hash differs and the code does not. A row below marks
  such keys "variant of the row above". 21 rows are `seen=static` and are hypotheses.
* Op **5B** (`$E932`) is the start menu, op **5C** (`$E9D2`, part `$14`) the mission
  list. **Choosing a mission is also making the mission disk**: the code reads the
  record of the mission from the archive disk (track `5c`, 60 sectors to `$4000`, 2 sectors
  to `$E400`), prepares the state, asks for a disk (`5A 02`), shows the goal (`6F`) and writes
  the state, part `$14` and the 16 blocks to the mounted disk. Old Game reads
  the state back (track 0, 70 sectors) and the quarter number from `$4031`.
* Op **3A** is the Players screen and the Next Quarter dispatcher, op **3B** the
  Player Type? screen. A player slot of type 0 opens 3B; types 1 and 3 are never reopened.
* Op **60** (`$E100`) is not a screen: it is **the quarter chain**, 14 calls and `INC quarter_no` (interest on two
  balances, station tallies, technology values, module ratings and income, random module
  results, tech points, upkeep, price changes, `INC quarter_no`, scheduled deliveries). It
  is run by op 30 (Next Quarter, `60 00` at `$B7D0`) at every Next Quarter, and once at the start of a mission (quarter 0 to 1,
  through the op-05 list `30 00 / 6F 02 / 3A 00` that ends the make routine).
* Storage: the 13 `storage` routines are the boot-time nibble reader of d1 T02 (`$BC10-$BF1F`)
  and the ops 0E, 0F, 27, 3E, 3F; `notes/storage.md` covers the ops. New here: the
  mapping of op 11 kinds 7 and 8 (rule R8) and the save routine's exact writes.
* Manual: HS1-HS7 confirmed from code, HS8 and HS9 open (`manual.add.tsv`).

## 2. Routines

Key, name, subsys, confidence, what. `confidence` is that of the name and the role; the
`subsys` confidence is in `subsys.add.tsv`.

| key | name | subsys | confidence | what |
| --- | --- | --- | --- | --- |
| `d1:0F:0A:B3` | handle_players_screen | setup | observed | op 3A. Argument 0 draws the Players screen: sets $60=$3A, stores the player record, menu bar, "It is now <quarter>", the four player names (op 11 kind 6, op 18) and slot 8 Next Quarter. Otherwise slot 7 (a player cell: load the re |
| `ram:B5B3:-:27c2bc63` | handle_players_screen | setup | hypothesis | variant of the row above: same address, 8 bytes, seen=static, image I0b69dd09 |
| `ram:B5B3:-:edaca8b3` | handle_players_screen | setup | hypothesis | variant of the row above: same address, 7 bytes, seen=static, image I65654609 |
| `d1:0F:09:B3` | choose_player_type | setup | observed | op 3B (Player Type?). Draw part: texts "Player Type?", "New Player", "Computer", slot 7 with two cells. Select part at $B701: cell 0 sets player type $F026 = 1 and the name "Player <n>" (n = $05 + 1), any other cell sets type 3 an |
| `d1:0F:08:4B` | check_mission_goal | scoring | inferred | Called by the Next Quarter code of op 3A before the end test. For each player 3..0: loads the record; skips the player when the u16 at +34 ($F022) is below the u16 at $403A, or the u16 at +36 ($F024) is below the u16 at $403C; els |
| `d3:10:01:00` | run_quarter_chain | turn | inferred | Handler of op 60. JSRs in this order: E133, E1B0, E2E2, E561, E5CE, E69F, E794, E939, EA84, EB64, then (only if $19 is nonzero) EC95, then ED46, EDE7, INC quarter_no ($04), EE7A; returns LDY #2. Run by op 30 (Next Quarter) after o |
| `d3:10:01:33` | apply_interest_reset_players | economy | inferred | For each player 3..0: copies the u32 at +18 ($F012) to +22 ($F016); multiplies the u32 at +26 ($F01A) by 107/100 and the u32 at +30 ($F01E) by 110/100; a type of 2 becomes 1; clears +34 ($F022) and the per-player tallies $E05C-$E0 |
| `d3:10:01:B0` | tally_station_flags | turn | inferred | For each station record 127..0 (op 11 kind 7): if the type byte $F46A is $20 or more, with owner $F46D = X: bit0 adds 1 to $E05C+X; bit1 adds 3 to $E064+X and 7 to $E068+X (and sets $E06C+X = 1 when $F46F >= 4); bit2 raises record |
| `d3:10:02:34` | find_station_record | turn | inferred | Search helper of E2E2: clears $E002 to $FF, then reads station records (op 11 kind 7) from a start index kept in $E004+$05 until one has type $F46A = $E03A, $F46F = $E036 and $F46B = $E038 and the table entry $E010+(index AND $1F) |
| `ram:E234:-:251d21ce` | find_station_record | turn | inferred | variant of the row above: same address, 33 bytes, seen=obs, image I00a6f8d4 |
| `d3:10:02:E2` | assign_station_rows | turn | hypothesis | For each player 3..0: fills the 32 byte table $E010 with unit counts distributed over station records in three passes (types $14, $0B, $0C, in groups of up to 4), via E234; then for the 32 station records of the player (index from |
| `d3:10:04:65` | apply_site_effect | turn | hypothesis | Helper of E561: loads planet block (kind 0, index $E090+1), reads bytes through a pointer from the table $E070 (by $E092) at an offset from $E08C (by $E094), tests a mask against $E09C (by $E096), and when the checks pass changes  |
| `d3:10:05:61` | scan_sites_and_queue | turn | hypothesis | For each station record 127..0 with a name ($F460 not 0): sets $E096 = owner ($F46D), $E090 = $F46F, $E092 = $F470 and calls E465 for $E094 = 3,2,1. Then walks the 4 byte records of kind 2 ($F47C: $64 ends an entry, byte 1 is a de |
| `ram:E561:-:e585365f` | scan_sites_and_queue | turn | hypothesis | variant of the row above: same address, 6 bytes, seen=obs, image I0b11fdf4 |
| `ram:E561:-:e3b0c442` | scan_sites_and_queue | turn | hypothesis | variant of the row above: same address, 0 bytes, seen=static, image I001654da |
| `d3:10:05:CE` | drift_technology_values | economy | inferred | For each of the 16 technology records (kind 3): copies the u32 at +16 to +20; then 13 times for each: u32 at +16 = u32 at +16 * u32 at +24 / 10000 + 1, and when byte +18 >= $2B the u32 at +24 drops by 20; after the 13 passes, rand |
| `d3:10:06:79` | copy_module_values_prev | turn | inferred | Helper: X = 4*$0B; copies the 4 bytes player_buf+444+X ($F1BC..) to +524+X ($F20C..) and to $80-$83 |
| `d3:10:06:9F` | rank_players_by_module | turn | hypothesis | static; Loop over modules $09-$1B (patched kind 1 index) and players 3..0: where the u16 at player_buf+40+2m differs from player_buf+262+2m, finds the player with the highest ($8C) and the lowest ($8D) module value u32 ($F1BC+4m) (a tie w |
| `ram:E69F:-:e3b0c442` | rank_players_by_module | turn | hypothesis | variant of the row above: same address, 0 bytes, seen=static, image I001654da |
| `d3:10:07:94` | compute_module_rating | economy | hypothesis | Loop over modules $09-$1B and players 3..0: sums over the technologies that list the module a weighted level (tables $E040-$E054, ops 2A, 2B, 2D), scales it by 1050/100 and bounds it to $FA; stores the result +1 in player_buf+451+ |
| `ram:E932:-:d37e13fc` | choose_new_or_old_game | setup | observed | Op 5B. Argument 0 draws "Start A..", "New Game", "Old Game" (slot 7, handler 5B). Cell 0 opens the mission list (5C 00). Another cell (Old Game) sets $0B,$0D,$05,$06,$07 to $FF, asks for the mission disk (5A 02), reads track $14 s |
| `ram:E932:-:95d2b26a` | choose_new_or_old_game | setup | hypothesis | variant of the row above: same address, 16 bytes, seen=static, image I0997f315 |
| `d3:10:09:39` | credit_module_income | economy | hypothesis | Loop over modules $09-$1B: averages technology values (u32 at +16 and +28 of the technologies listing the module, ops 2B by 20, 2A by 220); for each player 3..0 lowers the rating player_buf+451+m by 1 (stops at 0), caps it at $64  |
| `ram:E9D2:-:0e6d2825` | load_mission_make_disk | setup | observed | Op 5C. Argument 0 draws the mission list: "Missions..", reads track 0,5,10,..30 sector 0 of the archive disk into $F500 and prints each name (news_text) in a slot 7 list, "Make M-Disk" as slot 8. Selection: slot 7 cell c reads the |
| `ram:E9D2:-:a1118b8a` | load_mission_make_disk | setup | hypothesis | variant of the row above: same address, 137 bytes, seen=static, image I0997f315 |
| `ram:E9D2:-:01030a17` | load_mission_make_disk | setup | hypothesis | variant of the row above: same address, 8 bytes, seen=static, image I1d543b95 |
| `ram:EA84:-:2489cf22` | roll_module_results | events | hypothesis | Loop over modules $09-$1B (stored in $82) and players 3..0: clears the counters player_buf+342+2m and +382+2m, copies player_buf+262+2m to +302+2m; for each unit counted rolls op 2F (100) against 80, 20 or 10 and adds 1 to +342+2m |
| `ram:EA84:-:273b80ba` | roll_module_results | events | hypothesis | variant of the row above: same address, 156 bytes, seen=obs, image I001df570 |
| `ram:EA84:-:bc8461bb` | roll_module_results | events | hypothesis | variant of the row above: same address, 121 bytes, seen=obs, image I0144a082 |
| `ram:EA84:-:fc7cfd61` | roll_module_results | events | hypothesis | variant of the row above: same address, 104 bytes, seen=obs, image I05e7c7cf |
| `ram:EA84:-:c8ffdc7c` | roll_module_results | events | hypothesis | variant of the row above: same address, 76 bytes, seen=obs, image I053068b0 |
| `ram:EA84:-:cf856734` | roll_module_results | events | hypothesis | variant of the row above: same address, 55 bytes, seen=obs, image I008092b6 |
| `ram:EA84:-:e3b0c442` | roll_module_results | events | hypothesis | variant of the row above: same address, 0 bytes, seen=static, image I001654da |
| `ram:EB64:-:64601821` | update_tech_points | scoring | hypothesis | For each player 3..0 and technology 15..0 (kind 3): from the counters player_buf+342+2m and +382+2m of the modules listed in the ids (bytes +60..+63) builds a sum (x5 and x20), adds it to the level bytes +48+X and +52+X of the tec |
| `ram:EB64:-:ddb6b0ca` | update_tech_points | scoring | hypothesis | variant of the row above: same address, 79 bytes, seen=obs, image I001df570 |
| `ram:EB64:-:e3b0c442` | update_tech_points | scoring | hypothesis | variant of the row above: same address, 0 bytes, seen=static, image I001654da |
| `ram:EC06:-:5a08dad8` | load_option_flags | setup | inferred | Copies mission header bits to zero page: $1A = $401B AND 1, $19 = $401B AND 2, $16 = $401B AND $10, $1D = $401A AND 2, $1F = 1. EC27 does the reverse for the save |
| `ram:EC95:-:698b1be4` | roll_tech_event | events | hypothesis | Run only when $19 is nonzero. For each player 3..0: picks a random technology (op 2F 16), computes ((letter-$41)*100 + number) into $E0B0 and, when it passes the test of ECEF, stores an event with op 62 and the record |
| `ram:EC95:-:f69a6cd0` | roll_tech_event | events | hypothesis | variant of the row above: same address, 42 bytes, seen=obs, image I001654da |
| `ram:EC95:-:a4df7c2e` | roll_tech_event | events | hypothesis | variant of the row above: same address, 29 bytes, seen=static, image I00385bcc |
| `ram:EC95:-:e3b0c442` | roll_tech_event | events | hypothesis | variant of the row above: same address, 0 bytes, seen=static, image I003888ee |
| `ram:ECEF:-:e3b0c442` | check_disk_id | storage | hypothesis | static; static; In image I30e3681a (E9D2 overlay, part $14) tests $F540-$F543 (news_text+64..67) for "EOS" and the letter $EC3A+index (N, *, M, 7), then stores the index at $37+drive and returns Z. The static row at this address has an empty body |
| `ram:ED46:-:4619582a` | pay_module_upkeep | economy | inferred | For each player 3..0 and module type 39..0: loads the module record (kind 1) and subtracts count * op_cost (u32 at module_buf+32 = $F3E0) from the cash u32 at +18 ($F012), count = u16 at player_buf+40+2m; then (op 59) the sum $88  |
| `ram:ED46:-:8941b916` | pay_module_upkeep | economy | inferred | variant of the row above: same address, 54 bytes, seen=obs, image I003f4fd6 |
| `ram:ED46:-:aadd665c` | pay_module_upkeep | economy | hypothesis | variant of the row above: same address, 53 bytes, seen=static, image I03cf6888 |
| `ram:ED46:-:a2d800ff` | pay_module_upkeep | economy | inferred | variant of the row above: same address, 27 bytes, seen=obs, image I001654da |
| `ram:ED46:-:d3db7644` | pay_module_upkeep | economy | inferred | variant of the row above: same address, 22 bytes, seen=obs, image If2133659 |
| `ram:ED46:-:2d1c0a2b` | pay_module_upkeep | economy | inferred | variant of the row above: same address, 17 bytes, seen=obs, image I0661da50 |
| `ram:ED46:-:e3b0c442` | pay_module_upkeep | economy | hypothesis | variant of the row above: same address, 0 bytes, seen=static, image I003888ee |
| `ram:EDE7:-:f63c8e4c` | roll_module_price_changes | economy | inferred | For each module record 39..0 (kind 1): copies op_cost (module_buf+32) to op_cost_copy (+36); with 5 in 100 chance multiplies op_cost by (12000 + random 1000)/10000 and logs an event (op 62); with 5 in 100 chance multiplies the cos |
| `ram:EDE7:-:03e13a5a` | roll_module_price_changes | economy | inferred | variant of the row above: same address, 46 bytes, seen=obs, image I0a22f92f |
| `ram:EDE7:-:ae2ac169` | roll_module_price_changes | economy | inferred | variant of the row above: same address, 37 bytes, seen=obs, image I6c3305d4 |
| `ram:EDE7:-:ce67db21` | roll_module_price_changes | economy | hypothesis | variant of the row above: same address, 37 bytes, seen=static, image I06ff42a0 |
| `ram:EDE7:-:e5aaf45c` | roll_module_price_changes | economy | hypothesis | variant of the row above: same address, 37 bytes, seen=static, image I1807a993 |
| `ram:EDE7:-:078b83a6` | roll_module_price_changes | economy | inferred | variant of the row above: same address, 36 bytes, seen=obs, image I099806d0 |
| `ram:EDE7:-:907e5c4e` | roll_module_price_changes | economy | hypothesis | variant of the row above: same address, 34 bytes, seen=static, image Iaac7e227 |
| `ram:EDE7:-:c6b7b032` | roll_module_price_changes | economy | hypothesis | variant of the row above: same address, 27 bytes, seen=static, image I03cf6888 |
| `ram:EDE7:-:7b3bd82c` | roll_module_price_changes | economy | hypothesis | variant of the row above: same address, 24 bytes, seen=static, image I097a4ad9 |
| `ram:EDE7:-:dfa96c47` | roll_module_price_changes | economy | inferred | variant of the row above: same address, 8 bytes, seen=obs, image I006f846f |
| `ram:EDE7:-:e3b0c442` | roll_module_price_changes | economy | hypothesis | variant of the row above: same address, 0 bytes, seen=static, image I001654da |
| `ram:EE06:-:b518d349` | randomise_planet_data | setup | observed | Run by the mission load only when bit 3 of $401A is set ($EADB-$EAE2). Re-rolls type and points of the planet records' location entries whose type is $0F-$2C: the new type is in the same group of ten and the points are points/10 * (draw+1). Full rule: mission-points.md section 6 |
| `ram:EE06:-:34386ea9` | randomise_planet_data | setup | observed | variant of the row above: same address and code, 155 bytes, seen=obs, image I0b784e8d. The listings of I0b784e8d and I2a3cfbf8 differ only in two self-modified operand bytes, $EE0E (the planet record index) and $EE5F (the bound of the draw) |
| `ram:EE7A:-:335d7e75` | deliver_scheduled_modules | construction | hypothesis | For each player 3..0 clears the 80 bytes player_buf+200..+279; for each shuttle record (kind 5) whose quarter byte $F452 equals quarter_no, adds 1 to player_buf+200+2*module for each of the 8 entries whose owner byte ($F45C+x) is  |
| `ram:EE7A:-:084452ab` | deliver_scheduled_modules | construction | hypothesis | variant of the row above: same address, 65 bytes, seen=obs, image I0605929d |
| `ram:EE7A:-:f9c555c4` | deliver_scheduled_modules | construction | hypothesis | variant of the row above: same address, 62 bytes, seen=obs, image I3a851bcc |
| `ram:EE7A:-:e264758e` | deliver_scheduled_modules | construction | hypothesis | variant of the row above: same address, 58 bytes, seen=obs, image I09a56a2b |
| `ram:EE7A:-:6a70f681` | deliver_scheduled_modules | construction | hypothesis | variant of the row above: same address, 57 bytes, seen=obs, image I1f9ea48e |
| `ram:EE7A:-:95868820` | deliver_scheduled_modules | construction | hypothesis | variant of the row above: same address, 37 bytes, seen=obs, image I003f4fd6 |
| `ram:EE7A:-:236ad4ed` | deliver_scheduled_modules | construction | hypothesis | variant of the row above: same address, 20 bytes, seen=obs, image I1a545e53 |
| `ram:EE7A:-:959e863a` | deliver_scheduled_modules | construction | hypothesis | variant of the row above: same address, 17 bytes, seen=obs, image I344e53fd |
| `ram:EE7A:-:cd9e1d21` | deliver_scheduled_modules | construction | hypothesis | variant of the row above: same address, 6 bytes, seen=obs, image I04415ea5 |
| `ram:EE7A:-:e3b0c442` | deliver_scheduled_modules | construction | hypothesis | variant of the row above: same address, 0 bytes, seen=static, image I001654da |
| `ram:EFEB:-:b11a899c` | test_calc_a_zero | util | inferred | Returns Z set when calc_a ($F4-$F7) is 0 and Z clear otherwise |
| `d1:07:04:B3` | op_0E_disk_position | storage | hypothesis | Op 0E (a b): sets $3E, motor on ($C0E9), JSR $BC03 until Z, motor off ($C0E8); positioning in the early start-up |
| `d1:07:04:CA` | op_0F_sector_io | storage | observed | Op 0F (track sector cmd n page): copies 4 bytes to $0B00-$0B03, n to $9BC9, page to $51 and $50 = 0; n times JSR $0B04 (repeats on carry), page+1, sector+1 (track+1 at sector 16) |
| `d1:07:03:03` | op_3F_load_row | storage | observed | Op 3F n: row n>>3 is the block; if it differs from $3C runs 27 $3C 02 then 27 block 01; then op 11 kinds 7 and 8 with the row numbers |
| `d1:07:03:31` | op_27_block_io | storage | observed | Op 27 (block cmd): block number to $3C, builds sector number 70 + 10*block (track from $9C5E, sector from $9C5F) and runs the list 0F track sector cmd 10 page $86 ($8600-$8FFF) |
| `d1:07:02:52` | op_3E_xor_page | storage | observed | Op 3E: EOR $BA00,Y into $EF00,Y for 256 bytes (the arguments are ignored) |
| `d1:02:03:03` | early_entry_table | storage | inferred | Jump table at the head of the early RWTS: JMP $BF00 (track read with seek), JMP $BD21 (address field), JMP $BD14 (delay); $BC0C holds the current half-track number, $BC0D an error flag |
| `d1:02:03:10` | read_data_field_early | storage | inferred | Boot-time RWTS: finds the data field header (D5 AA AD) in the slot 6 drive and decodes 342 nibbles through the tables at $BD00/$BE00, verifies the checksum and DE trailer; stores the result at ($44),Y |
| `d1:02:03:D4` | seek_track_early | storage | inferred | Boot-time RWTS: steps the head with the phase table at $C080+offset (BD04/BD11 delays) from the track in $BC0C to the target |
| `d1:02:02:04` | step_head_phase | storage | inferred | Early RWTS: Y = ($BC0C AND 3)*2 OR $60, reads $C081,Y (switches on a stepper phase for the current half-track) |
| `d1:02:02:11` | wait_head_delay | storage | inferred | Early RWTS delay loop (LDA #$28 then nested SBC loops, 14 bytes), run between head steps |
| `d1:02:02:21` | read_address_field_early | storage | inferred | Boot-time RWTS: finds the address field (D5 AA 96), decodes the 4 bytes volume/track/sector/checksum into $38-$3B; carry clear on success |
| `d1:02:00:1C` | seek_then_read_track | storage | inferred | 3 bytes: JSR $BCD4 (seek to the track in A), then runs into the read-track routine at $BF1F; entered from $BF07 of the entry at $BF00 |
| `d1:02:00:1F` | read_track_early | storage | inferred | Boot-time RWTS: reads the 16 sectors of the current track (loops BD21/BC10 until the table at $BF74 is empty, at most $60 tries) |

## 3. Variables

New rows for `vars.add.tsv` (the full meaning and the evidence are in that file).

| addr | width | name | meaning (start) | confidence |
| --- | --- | --- | --- | --- |
| `0005` | 1 | cur_player | index 0-3 of the player record op 11/12 kind 6 loads and stores ($9D05 STA $05) | inferred |
| `0006` | 1 | cur_station_rec | index 0-127 of the station record (20 bytes at $7C00+20n, work copy $F460) last loaded by op 11 kind 7 ($9D3F STA $06) | inferred |
| `0007` | 1 | cur_station_row | index 0-7 of the 320 byte row last loaded by op 11 kind 8 ($9D22 STA $07, work copy $F280) | inferred |
| `000B` | 1 | cur_module_index | index of the module record last loaded by op 11 kind 1 | inferred |
| `0012` | 1 | goal_winner_mask | result of B74B: 0 when no player has met the mission goal, else two bits per player ($B747+n = 03 0C 30 C0) | inferred |
| `0016` | 1 | flag_shuttles | Goodies toggle Shuttles: $10 when on | inferred |
| `0019` | 1 | flag_sponsors | Goodies toggle Sponsors: $02 when on | inferred |
| `001A` | 1 | flag_ads | Goodies toggle Ads: $01 when on | inferred |
| `001D` | 1 | option_1d | bit 1 of the header byte $401A copied by EC06 and saved by EC27 | hypothesis |
| `001F` | 1 | flag_sound | Goodies toggle Sound: set to 1 by EC06 at every load, flipped by cell 7 ($AD28), not saved by EC27 | inferred |
| `401A` | 2 | mission_flags | header word (big-endian, structs.tsv mission flags_1a): $401B bit 0 Ads, bit 1 Sponsors, bit 4 Shuttles | inferred |
| `4031` | 1 | saved_quarter | quarter_no copy in the state header: written by the save ($EBA6) and restored by Old Game ($E996) | inferred |
| `4032` | 4 | saved_920c | copy of $920C-$920F (save writes it, Old Game restores it) | inferred |
| `403A` | 2 | mission_goal_a | mission header u16 (offset $3A, big-endian): B74B skips a player whose u16 at +34 ($F022) is below it | inferred |
| `403C` | 2 | mission_goal_b | mission header u16 (offset $3C, big-endian): B74B skips a player whose u16 at +36 ($F024) is below it | inferred |
| `920C` | 4 | player_counter_920c | per-player byte: set to 1 by E133 at each quarter, +1 for each station record with bit 3 of $F46A set (E1B0 $E221) | hypothesis |
| `F016` | 4 | cur_player_cash_prev | u32 copy of the cash u32 at $F012 made by E133 at the start of each quarter chain | inferred |
| `F01A` | 4 | cur_player_deposit | u32 multiplied by 107/100 at each quarter chain (E133) | hypothesis |
| `F01E` | 4 | cur_player_loan | u32 multiplied by 110/100 at each quarter chain (E133) | hypothesis |
| `F022` | 2 | player_tech_points | u16 at +34 of the player record: cleared by E133, rebuilt by EB64 | hypothesis |
| `F024` | 2 | player_score_b | u16 at +36 of the player record: increased by E465 (a value from the site table) | hypothesis |
| `F028` | 80 | player_module_count | 40 u16 counts, one per module type: ED46 multiplies each by the module op_cost and subtracts from cash | inferred |
| `F078` | 80 | player_module_count_prev | copy of player_module_count made by ED46 at each quarter chain | inferred |
| `F46A` | 1 | station_rec_flags | byte +10 of the 20 byte station record: E1B0 skips records below $20 and tests bits 0-4 | hypothesis |
| `F46D` | 1 | station_rec_owner | byte +13 of the station record: used as player index X for the tallies of E1B0 and by E561 as $E096 | hypothesis |
| `F47C` | 4 | event_queue_rec | kind 2 record ($5E00+4i): byte 0 $64 = empty, byte 1 delay counted down by E561, bytes 2-3 become the arguments of E465 when it reaches 0 | hypothesis |
| `E05C` | 20 | quarter_tallies | five 4 byte per-player tables of the quarter chain overlay: $E05C count (E1B0 bit 0), $E060 (bit 4), $E064 (bit 1, +3), $E068 (bit 1, +7), $E06C (flag | hypothesis |

## 4. Rules

Each rule states what the code does.

**R1. New game (op 5B, 5C).** Settles HS1. Op 5B draws Start A.. / New Game / Old Game
(slot 7); cell 0 opens 5C 00. Op 5C 00 reads sector 0 of the archive tracks 0, 5, 10, 15, 20,
25, 30 (`0F t 00 01 01 F5`, one sector to `$F500`, up to track `$22`), tests for the
signature "EOS" + letter at `$F540-$F543` (`ECEF`), and prints the name of each mission
found (seven in d2). Selection of slot 7 cell c: (1) prints "Loading <name>" from `$F500`;
(2) `$04 = 0`, `$0B,$0D,$05,$07,$06 = $FF`; (3) reads track `5c` sector 0 (60 sectors to
`$4000`) and track `5c+3` sector 12 (2 sectors to `$E400`); (4) EC06 loads the toggles;
(5) EE06 only when bit 3 of `$401A` is set (only Search Life, flags `0BEF`); (6) `$6F` = random
below 90; op 55 for 15..0 (its rand bound is the spread of the record loaded before: `turn.md` 4.3 step 5); clears `$7C00-$8FFF`; (7) fills `$F2A0-$F32F` with `$64` and stores 8
rows with op 12 kind 8; (8) `$4043 = $4D`, asks for a disk (`5A 02`), shows the goal (`6F 00`),
`$4031 = 1`, writes 70 sectors from `$4000` at track 0 sector 0 (first one by the RWTS,
`$0B03 = 2`), part `$14` (16 sectors from `$E000`), clears `$4031`, compares `$920B`
with `$32` (else `DEC $921A`), writes the 16 blocks (`27 b 02`); (9) `JMP ($900A)` =
op 05, which runs `30 00`, `6F 02`, `3A 00`. A write error (carry from `$0B04`) shows the
texts of list 6 items `$0D/$0F` and halts (`JMP $EE03`). Slot 8 (Make M-Disk) runs op 63
then redraws; op 63 was not read. The 7 d2 records are at tracks 0,5,..,30 (data.md 1).

**R2. Players (op 3A, 3B).** Settles HS2, HS3. There are 4 player records, all loops run
3..0. Slot 7 of 3A: loads the record of the cell ($05 = cell); type `$F026` = 0 opens 3B; type 1 or 2
runs `39 00`, `57 02`, `31 00` (income summary, Tools); type 3 or more redraws 3A. 3B cell 0
sets type 1 and the name `Player n`, any other cell sets type 3 and `Apple n` (n = `$05`+1; the
name is a pstr of length 8). E169 turns a type 2 into 1 each quarter. There is no quarter
test, so a slot of type 0 can be filled in any quarter; a filled slot is not offered again.
Nothing in the quarter chain skips a player of type 0.

**R3. Save and Old Game (op 5D routine `$EBA6`, op 5B).** Settles HS4, HS5. Save: `$4031 =
quarter_no`, `$4032-$4035 = $920C-$920F`, EC27 packs `$1A,$19,$16` into `$401B`
(bits 0, 1, 4) and `$1D` into `$401A` (bit 1); `12 01, 12 03, 12 06, 12 07, 12 08`; writes 70 sectors
`$4000` from track 0 sector 0, then block `$3C` (`27 $3C 02`); beeps. Fixed addresses, no
slot choice: one saved game per disk. Old Game: reads track `$14` sectors 4-5 to `$E400`,
70 sectors to `$4000`, block 0, restores `quarter_no`, EC06, loads records kind 1/3/6 (9, 0, 0),
op 3F 0, then `6F 02`, `3A 00`. No recording runs op 5D (storage.md 7); this is read from code.

**R4. Goodies toggles (op 33).** Settles HS6, HS7. Cells 4-7 of slot 7 flip `$16 ^= $10`
(Shuttles), `$19 ^= 2` (Sponsors), `$1A ^= 1` (Ads), `$1F ^= 1` (Sound). No quarter or mission
test. Start values: EC06 sets `$1F = 1` and takes the rest from `$401B`; Shuttles is on at the
start only in Shuttle! (`00DF`), Sponsors and Ads are on in the six other missions
(`01EF`, `0BEF`, `00DF`), off in Research (`00CC`). The text is list-0 item `$1C` (" Off") when the flag is nonzero,
`$1D` (" On") otherwise.

**R5. Mission end test (B74B and the Next Quarter code).** Settles no H id. Op 3A slot 8: `5E n` for
n = 0..3, `30 00`, B74B, then `X = quarter_no - 1`: if X equals `$4039` (mission quarters) the
mission ends through `61 02`; if `$4039` is 0 it ends only when `$12 != 0`; otherwise `69 02`
(news) and `3A 00`. B74B: a player counts when u16 `player+34 >= $403A` and u16 `player+36 >=
$403C`; of the counting players the one with the largest sum wins, a tie sets both bits.
`$403A` is 0 in all 8 records; `$403C` is 200 (Dry Dock), 300 (Mars Rescue), 250 (Lunar
Base), 800 (Space Colony), 0 in the other three (from d2 sector 0 of each record, offset 3C).

**R6. The quarter chain (op 60 at `$E100`).** The order of E100: E133, E1B0, E2E2, E561,
E5CE, E69F, E794, E939, EA84, EB64, EC95 (only if `$19` is nonzero), ED46, EDE7,
`INC quarter_no`, EE7A. E133: cash copied to +22; u32 +26 x 107/100; u32 +30 x
110/100 (consistent with HF1 and HF2: the reader of the finance group should settle them,
no screen was compared); counters cleared. E5CE: technology value
= value * drift / 10000 + 1, 13 passes, drift lowered by 20 above `$2B00` (this is the
technology value change seen in notes/vars.md at Next Quarter). ED46: cash -= module
count x op_cost for 40 module types; negative cash goes into the u32 at +30 (loan) and cash becomes 0.
EDE7: per module, 5 in 100 chance each that op_cost x (12000 + random 1000)/10000 and
that cost x (11000 + random 1000)/10000 (ops 2F, 2A, 2B on `$F3DC`, `$F3E0`); matches the
"operating cost raised" and "price increase" news texts (strings.tsv d3 15 01 2F). EE7A (a hypothesis for the role):
shuttle records (kind 5) whose quarter byte equals the new quarter_no add 1 to
player_buf+200+2*module for each module entry. All chain steps loop over players 3..0 and call op 11/12
to load and store records.

**R7. Rating rule of E69F (rubber band).** For modules $09-$1B whose count changed, the
player with the lowest module value gets +2 (to `$C7`) and the highest -2 (to 2) on the
technology level byte (+56+player) of each technology listing the module. No H id; this is
a hypothesis for a catch-up rule of the technology levels (the roles of +40 and +262
arrays were not decided).

**R8. Correction of `bytecode.md` section 6 (op 11 kinds 7 and 8).** `$9CD4` dispatches
kind 6 to `$9D05` (index `$05`), kind 7 to `$9D3F` (index `$06`, 20 bytes, copy to `$F460`)
and kind 8 to `$9D22` (index `$07`, `$140` bytes to `$F280`). `bytecode.md` section 6 has
kinds 7 and 8 and their index cells the other way round (kind 7 `$140` bytes, `$07`; kind 8
20 bytes, `$06`); `storage.md` section 2 and the chain code agree with the dispatch.
Evidence: `view.py dis --image Icf9ed653 --from 9CD4 --to 9D5F --ops ops.tsv`.

## 5. Differences from the manual

No row established. Candidates that are not measured: the mission is chosen and the disk is
written in one step (the manual describes creating the disk before choosing: code order
read from `$E9D2-$EBA3`, but the manual text was not compared); the toggles show the
opposite state, as the manual says (HS7 confirmed).

## 6. Open

* Static rows and names. The 21 `seen=static` routine rows have `hypothesis` confidence in
  `subsys.add.tsv` and no `labels.add.tsv` row (their bodies never ran in those images). 25 label
  rows (9 names: assign_station_rows, apply_site_effect, scan_sites_and_queue,
  compute_module_rating, credit_module_income, roll_module_results, update_tech_points,
  roll_tech_event, deliver_scheduled_modules) have confidence `hypothesis`: they name a role
  the code suggests but a run or a `vardiff.py` pair at Next Quarter did not confirm.
* Op 63 (Make M-Disk, slot 8 of 5C) and op 6F, 5A, 57, 61, 69, 30 were not read here; op 30's
  list (`$B7B8`) is where op 60 is called, with the 5E records before.
* `$401A` bit 1 (`$1D`), the meaning of `$920C-$920F`, `player+34` (tech points?) and
  `player+36`, the flag bits of the station record `$F46A`, and the role of the `+262`
  and `+444` player arrays are not decided.
* HS8 (four windows) and HS9 (ten menus; no Planets entry in 31) are open (`manual.add.tsv`).
* The first static row of each address lists only the bytes the dossier knows; variants differ
  by patched list operands, not by code.
* `bytecode.md` section 6 needs the correction of R8 (not edited here).
* The ops 0E, 3E and the boot reader `$BC10-$BF1F` are covered in `notes/storage.md`; `$BF00`
  is the entry (`A` = track, error flag `$BC0D`), `$BF1C` seeks then reads.
