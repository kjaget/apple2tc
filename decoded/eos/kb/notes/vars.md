# EOS: variables from the explored actions (P7 T9)

Which bytes of the machine does a game action change, and what are they?
The answer comes from the state pairs of the explored sets (`x`, `xf`, `xs`):
each run presses one key at a state (`parent`) and gives a state (`node`), and
`tools/re/vardiff.py` counted, per byte, the runs where parent and node differ.

## 1. Method

1. A run is labelled `S:SLOT:CELL:OP`: the last op-08 selection of the run
   (OP is the screen the selection was made on). Runs with no selection are
   `key:K`. A label is a **game action** when OP is not 31, 33, 34 or 39
   (those only open another menu).
2. `x.labels.tsv`, `xf.labels.tsv`, `xs.labels.tsv` (P7 T7) list for each label
   the bytes that changed in at least 50 % of its runs and in less than 90 % of
   all runs. The tables below use the set with the most runs of the label
   (`x` first).
3. Bytes taken as **scratch** and left out of the tables: the zero page
   ($0000-$00FF, interpreter state), $0400-$0BFF (text page and work area),
   $0F00-$0FFF, $9600-$9A3F (the interpreter's own variables, changing with
   every op list) and $A120-$A12F; also the bytes that the no-selection labels
   `key:K` (100 runs or more) change. These change on every screen draw and say
   nothing about the game.
4. The rest was grouped into variables: adjacent bytes that move together
   (a record field, a string, a u32). For each group one state pair was read
   with `statefile.py diff --exclude` and `statefile.py peek` on parent and
   node, and the writers were looked up in `calls.tsv` (`w`/`rw` edges).
   A row went into `vars.tsv` as `observed` when the pair shows the meaning, as
   `hypothesis` when the pair shows a change but the meaning is a guess.
   Scratch directory: `$WORK/t9` (`pair.py`, `show.py`, `tab.py`; not kept).
5. State pairs are written `<set> run <run>: states/<parent>.a2st ->
   states/<node>.a2st`; the sets are in `/home/ubuntu/eos/p6-work/{x,xf,xs}`.

## 2. New variables (29 rows in `vars.tsv`)

| Rows | What | State pair |
| --- | --- | --- |
| `tech00_values` .. `tech15_values` ($6210+64n, 8 bytes) | technology value now and value of the quarter before: at Next Quarter (3A slot 8) value_prev takes the old value_now (16 of 16) and value_now takes a new one (ratio 0.70 to 1.56) | x run 173: 14 -> 112 |
| `module_table` ($5400, 2560) | the module records; the price fields move at Next Quarter ($589F, $5927, $5B63, $5BDF seen) | x run 173: 14 -> 112 |
| `player_name` $F000, `player_type` $F026, `player1_name` $7200, `player1_type` $7226 | 3B: cell 0 New Player gives "Player 1" and type 1, cell 1 Computer gives "Apple 1" and type 3 | x run 89: 16 -> 61; x run 397: 58 -> 270 |
| `fin_summary` (bank2 $D0F0, 16) | 2000, 500, 500, 2500 u32 set by New Player (hypothesis: the last is the sum of the first two) | x run 89: 16 -> 61 |
| `loan_amount` bank2 $D0D8, `loan_amount_copy` $D0DC, `loan_step` $DC4A, `loan_screen_count` $DC49 | EOS Bank loan screen 56: Up with Return adds 1 and sets the step to 1 (it starts at 100) | x run 1139: 771 -> 776; x run 1888: 774 -> 1318; x run 2126: 1316 -> 1491 |
| `module_buf` $F3C0 (64) | module record being shown on the module list 37 | x run 19528: 3616 -> 10037 |
| `station_name` $F460 (6, hypothesis) | string "E 100" after choosing a station on 40 (copy at $7C00 after 42) | x run 103: 66 -> 70; x run 229: 143 -> 147 |
| `news_text` $F500 (321) | text of the EOS News screen 69 | x run 698: 252 -> 460 |

Checked and already known: `quarter_no` ($0004, +1 at Next Quarter, x run 173:
1 > 2), `cur_player_cash` ($F014: 2000 > 1600 when 64 Launch Probe is chosen,
x run 761: 501 -> 508), `gen_records` ($4050.. rewritten at Next Quarter),
`var_921C` and `var_D012`.

## 3. Table per screen action

Bytes outside the scratch of section 1, and the `vars.tsv` rows that contain
them (new and old). `5C` is the mission load. "Unnamed" lists the rest.

| label | set | runs | bytes (outside scratch) | named variables | unnamed |
|---|---|---|---|---|---|
| `S:07:00:35` | xs | 24 | 4: ADF4, AF98, AF9F, AFB6 | - | 4: ADF4, AF98, AF9F, AFB6 |
| `S:08:00:35` | xs | 12 | 6: bank1:D014, high:E0A0, high:E3C0, high:E3C7, high:E3CF, high:F46A | - | 6: bank1:D014, high:E0A0, high:E3C0, high:E3C7 +2 more |
| `S:08:08:35` | xs | 4 | 8: bank1:D014, high:E0A0, high:E3C0, high:E3C7, high:E3CF, high:E608 +2 more | - | 8: bank1:D014, high:E0A0, high:E3C0, high:E3C7 +4 more |
| `S:07:00:36` | x | 2 | 3: high:E3EA, 5E00, A78D | - | 3: high:E3EA, 5E00, A78D |
| `S:08:01:36` | x | 2 | 9: high:E3EA, high:E427-E428, 5E00-5E03, A78D, B059 | - | 9: high:E3EA, high:E427-E428, 5E00-5E03, A78D +1 more |
| `S:08:02:36` | x | 2 | 7: high:E3EA, high:E428, 5E00-5E01, 5E03, A78D, B059 | - | 7: high:E3EA, high:E428, 5E00-5E01, 5E03 +2 more |
| `S:09:00:36` | xf | 6 | 5: 9C7B, B099, B0B0, B11C, B13E | - | 5: 9C7B, B099, B0B0, B11C +1 more |
| `S:07:00:37` | xs | 72 | 4: B22A, B32E, B34B, B37A | - | 4: B22A, B32E, B34B, B37A |
| `S:08:00:37` | xs | 146 | 1: B3C3 | - | 1: B3C3 |
| `S:08:01:37` | xs | 26 | 38: bank2:D494, bank2:D812, bank2:DB6A, high:F3C0-F3CF, high:F3D2-F3D6, high:F3DE-F3DF +5 more | module_buf | 4: bank2:D494, bank2:D812, bank2:DB6A, B3C3 |
| `S:08:02:37` | xs | 4 | 34: bank2:D494, bank2:D812, bank2:DB6A, high:F3C2-F3C5, high:F3C7-F3C8, high:F3CA-F3CB +9 more | module_buf | 4: bank2:D494, bank2:D812, bank2:DB6A, B3C3 |
| `S:08:07:37` | xs | 6 | 23: bank1:D81D, bank1:D98A, high:F3C0, high:F3C3-F3CE, high:F3D2, high:F3DF +4 more | module_buf | 2: bank1:D81D, bank1:D98A |
| `S:08:09:37` | xs | 36 | 40: bank2:D494, bank2:D812, bank2:DB6A, high:F3C0-F3CC, high:F3CE-F3D6, high:F3DE-F3DF +5 more | module_buf | 4: bank2:D494, bank2:D812, bank2:DB6A, B3C3 |
| `S:09:00:37` | xs | 66 | 0 | - | - |
| `S:09:01:37` | xs | 52 | 11: bank2:D0D3, bank2:D0D7, bank2:D6E0, bank2:DA72, bank2:DAE3, bank2:DB11 +5 more | - | 11: bank2:D0D3, bank2:D0D7, bank2:D6E0, bank2:DA72 +7 more |
| `S:07:00:38` | xs | 12 | 1: bank2:D0D3 | - | 1: bank2:D0D3 |
| `S:07:01:38` | xs | 2 | 25: bank2:D0D3, bank2:D0D7, bank2:D62B, bank2:D6E0, bank2:DB11, high:F400-F408 +8 more | record_buf | 7: bank2:D0D3, bank2:D0D7, bank2:D62B, bank2:D6E0 +3 more |
| `S:08:00:38` | xs | 4 | 0 | - | - |
| `S:08:01:38` | xs | 2 | 1: B5AD | - | 1: B5AD |
| `S:07:00:3A` | x | 1178 | 0 | - | - |
| `S:07:01:3A` | x | 308 | 3: 9D18-9D19, B64C | - | 3: 9D18-9D19, B64C |
| `S:07:02:3A` | x | 180 | 2: 9D19, B64C | - | 2: 9D19, B64C |
| `S:07:03:3A` | x | 398 | 3: 9D18-9D19, B64C | - | 3: 9D18-9D19, B64C |
| `S:08:00:3A` | x | 1052 | 481: bank2:D012, bank2:D0BF, bank2:D6F3, bank2:DA6D, high:E004, high:E008 +59 more | gen_records, news_text, record_buf, record_buf16, tech00_values, tech01_values, tech02_values, tech03_values, tech04_values, tech05_values, tech06_values, tech07_values, tech08_values, tech09_values, tech10_values, tech11_values, tech12_values, tech13_values, tech14_values, tech15_values, var_921C | 31: bank2:D012, bank2:D0BF, bank2:D6F3, bank2:DA6D +18 more |
| `S:07:00:3B` | x | 1230 | 30: bank2:D0F2-D0F3, bank2:D0F6-D0F7, bank2:D0FA-D0FB, bank2:D0FE-D0FF, bank2:D494, bank2:D49E +12 more | bank_cash_copy, fin_summary, player_name, player_type | 12: bank2:D494, bank2:D49E, bank2:D812, bank2:DA6D +8 more |
| `S:07:01:3B` | x | 744 | 21: high:F000-F008, high:F026, 7200-7208, 7226, B6FE | player1_name, player1_type, player_name, player_type | 1: B6FE |
| `S:07:00:40` | x | 122 | 16: bank1:D246, bank1:D248, bank1:D267, bank1:D97D, high:F28E, high:F460-F465 +4 more | station_name | 10: bank1:D246, bank1:D248, bank1:D267, bank1:D97D +5 more |
| `S:0A:00:41` | xs | 278 | 0 | - | - |
| `S:0A:01:41` | xs | 86 | 0 | - | - |
| `S:0A:02:41` | xs | 20 | 0 | - | - |
| `S:0A:03:41` | xs | 2 | 0 | - | - |
| `S:0A:09:41` | xs | 2 | 0 | - | - |
| `S:0A:0A:41` | xs | 20 | 0 | - | - |
| `S:0A:0B:41` | xs | 82 | 0 | - | - |
| `S:0A:10:41` | xs | 88 | 0 | - | - |
| `S:0A:11:41` | xs | 22 | 0 | - | - |
| `S:0A:12:41` | xs | 2 | 0 | - | - |
| `S:0A:1A:41` | xs | 6 | 0 | - | - |
| `S:0A:1B:41` | xs | 34 | 0 | - | - |
| `S:0A:20:41` | xs | 18 | 0 | - | - |
| `S:0A:21:41` | xs | 2 | 0 | - | - |
| `S:0A:2B:41` | xs | 6 | 0 | - | - |
| `S:0A:30:41` | xs | 6 | 0 | - | - |
| `S:0A:40:41` | xs | 4 | 0 | - | - |
| `S:0A:50:41` | xs | 4 | 0 | - | - |
| `S:0A:60:41` | x | 2 | 0 | - | - |
| `S:0A:70:41` | xs | 4 | 0 | - | - |
| `S:0A:80:41` | xs | 4 | 0 | - | - |
| `S:0A:90:41` | xs | 4 | 0 | - | - |
| `S:0A:A0:41` | xs | 18 | 0 | - | - |
| `S:0A:A1:41` | xs | 4 | 0 | - | - |
| `S:0A:AB:41` | xs | 4 | 0 | - | - |
| `S:0A:B0:41` | xs | 82 | 0 | - | - |
| `S:0A:B1:41` | xs | 36 | 0 | - | - |
| `S:0A:B2:41` | xs | 6 | 0 | - | - |
| `S:0A:BA:41` | xs | 4 | 0 | - | - |
| `S:0A:BB:41` | xs | 24 | 0 | - | - |
| `S:07:00:42` | xs | 46 | 1: B5AD | - | 1: B5AD |
| `S:07:01:42` | xs | 18 | 0 | - | - |
| `S:07:00:44` | xs | 20 | 0 | - | - |
| `S:07:00:45` | xs | 158 | 1: B386 | - | 1: B386 |
| `S:07:01:45` | xs | 118 | 0 | - | - |
| `S:07:03:45` | x | 8 | 4: AB9A, ABA1, ABBB, ABFC | - | 4: AB9A, ABA1, ABBB, ABFC |
| `S:07:00:47` | x | 2 | 7: bank1:D052, bank1:DD0C-DD0D, bank1:DEAB, bank1:DED4, bank1:DEDC, bank1:DEE4 | - | 7: bank1:D052, bank1:DD0C-DD0D, bank1:DEAB, bank1:DED4 +2 more |
| `S:07:02:47` | xf | 4 | 6: bank1:D002, bank1:D052, bank1:D3F6, bank1:DD0B-DD0C, high:F46A | - | 6: bank1:D002, bank1:D052, bank1:D3F6, bank1:DD0B-DD0C +1 more |
| `S:07:00:48` | xf | 34 | 0 | - | - |
| `S:0A:00:50` | xs | 456 | 2: bank2:D5BC, high:F1E3 | player_buf | 1: bank2:D5BC |
| `S:0A:10:50` | xs | 194 | 3: bank2:D5B8, bank2:D5BC, high:F1E3 | player_buf | 2: bank2:D5B8, bank2:D5BC |
| `S:0A:00:52` | xs | 4 | 0 | - | - |
| `S:07:00:56` | xs | 54 | 4: bank2:D0DB, bank2:D0DF, bank2:DC49, bank2:DC4D | loan_amount, loan_amount_copy, loan_screen_count, loan_step | - |
| `S:07:10:56` | xs | 14 | 2: bank2:D0DF, bank2:DC4D | loan_amount_copy, loan_step | - |
| `S:07:20:56` | xs | 8 | 3: bank2:DD28, bank2:DD2E, bank2:DD37 | - | 3: bank2:DD28, bank2:DD2E, bank2:DD37 |
| `S:08:00:56` | xs | 112 | 3: bank2:D0DB, bank2:DB6D, bank2:DD81 | loan_amount | 2: bank2:DB6D, bank2:DD81 |
| `S:08:01:56` | xs | 18 | 3: bank2:D0DB, bank2:DB6D, bank2:DD81 | loan_amount | 2: bank2:DB6D, bank2:DD81 |
| `S:08:02:56` | xs | 4 | 3: bank2:D0DB, bank2:DB6D, bank2:DD81 | loan_amount | 2: bank2:DB6D, bank2:DD81 |
| `S:08:03:56` | xs | 6 | 1: bank2:D0DB | loan_amount | - |
| `S:08:04:56` | xs | 48 | 3: bank2:D494, bank2:D812, bank2:DB6A | - | 3: bank2:D494, bank2:D812, bank2:DB6A |
| `S:0A:00:57` | xs | 8 | 0 | - | - |
| `S:07:00:5B` | x | 158 | 2: high:E020, high:EC7A | - | 2: high:E020, high:EC7A |
| `S:07:01:5B` | x | 114 | 1: high:E020 | - | 1: high:E020 |
| `S:07:00:5C` | x | 20 | mission load: 15690 bytes, $4000-$8FFF and $E400-$F53F | module_table, tech00-15_values, player buffers (all rewritten) | see text |
| `S:07:01:5C` | x | 10 | mission load: 15687 bytes, $4000-$8FFF and $E400-$F53F | module_table, tech00-15_values, player buffers (all rewritten) | see text |
| `S:07:02:5C` | x | 2 | mission load: 15683 bytes, $4000-$8FFF and $E400-$F53F | module_table, tech00-15_values, player buffers (all rewritten) | see text |
| `S:07:03:5C` | x | 2 | mission load: 15676 bytes, $4000-$8FFF and $E400-$F53F | module_table, tech00-15_values, player buffers (all rewritten) | see text |
| `S:07:05:5C` | x | 2 | mission load: 15690 bytes, $4000-$8FFF and $E400-$F53F | module_table, tech00-15_values, player buffers (all rewritten) | see text |
| `S:07:06:5C` | x | 6 | mission load: 15822 bytes, $4000-$8FFF and $E400-$F53F | module_table, tech00-15_values, player buffers (all rewritten) | see text |
| `S:07:00:61` | xf | 26 | 2: A7C7, B5D1 | - | 2: A7C7, B5D1 |
| `S:07:00:64` | x | 16 | 9: high:F014-F015, 9C7B, B058, B082, B099, B0B0 +2 more | cur_player_cash | 7: 9C7B, B058, B082, B099 +3 more |
| `S:07:02:64` | x | 4 | 1: high:E3EA | - | 1: high:E3EA |
| `S:07:03:64` | x | 8 | 0 | - | - |
| `S:0A:00:65` | xs | 22 | 28: high:E712, high:E76C, high:E7E1, high:E814, high:F3C1-F3C9, high:F3CB +7 more | module_buf | 4: high:E712, high:E76C, high:E7E1, high:E814 |
| `S:07:00:66` | xs | 50 | 4: high:E7E1, high:F015, 6805, 680D | cur_player_cash | 3: high:E7E1, 6805, 680D |
| `S:07:01:66` | xs | 2 | 0 | - | - |
| `S:07:03:66` | xs | 26 | 0 | - | - |
| `S:07:04:66` | xs | 36 | 0 | - | - |
| `S:0A:00:69` | x | 256 | 339: high:E002, high:E004, high:E008, high:E00C, high:E00E, high:E010 +4 more | news_text | 19: high:E002, high:E004, high:E008, high:E00C +5 more |
| `S:0A:10:69` | x | 48 | 523: high:E002, high:E004, high:E006, high:E008, high:E00A, high:E00C +13 more | news_text | 206: high:E002, high:E004, high:E006, high:E008 +11 more |
| `S:07:00:6A` | xs | 22 | 0 | - | - |
| `S:07:00:6B` | xs | 12 | 0 | - | - |
| `S:07:10:6B` | xs | 4 | 0 | - | - |
| `S:08:00:6B` | xs | 4 | 35: high:E59F, high:F001-F004, high:F006-F008, high:F014-F015, high:F021, high:F026 +20 more | cur_player_cash, player1_cash, player_buf, player_name, player_type | 14: high:E59F, 7221, 722D, 7231 +8 more |
| `S:08:01:6B` | xs | 4 | 0 | - | - |
| `S:07:00:6C` | xs | 34 | 3: high:E023, high:E027, high:E4F4 | - | 3: high:E023, high:E027, high:E4F4 |
| `S:07:10:6C` | xs | 18 | 3: high:E027, high:E4F0, high:E4F4 | - | 3: high:E027, high:E4F0, high:E4F4 |
| `S:08:00:6C` | xs | 22 | 35: high:E59F, high:F001-F004, high:F006-F008, high:F014-F015, high:F021, high:F026 +20 more | cur_player_cash, player1_cash, player_buf, player_name, player_type | 14: high:E59F, 7221, 722D, 7231 +8 more |
| `S:08:01:6C` | xs | 16 | 0 | - | - |
| `S:07:00:6E` | xs | 60 | 13: high:F001-F004, high:F006-F008, high:F014-F015, high:F021, high:F026, 9D18-9D19 | cur_player_cash, player_buf, player_name, player_type | 2: 9D18-9D19 |
| `S:07:01:6E` | xs | 12 | 16: high:E5C0, high:F001-F004, high:F006-F008, high:F014-F015, high:F021, high:F026 +2 more | cur_player_cash, player_buf, player_name, player_type | 5: high:E5C0, 9D18-9D19, 9E0A-9E0B |
| `S:07:02:6E` | xs | 14 | 15: high:E5C0, high:F001-F004, high:F006-F008, high:F014-F015, high:F021, high:F026 +2 more | cur_player_cash, player_buf, player_name, player_type | 4: high:E5C0, 9D18-9D19, 9E0B |
| `S:07:03:6E` | xs | 34 | 16: high:E5C0, high:F001-F004, high:F006-F008, high:F014-F015, high:F021, high:F026 +2 more | cur_player_cash, player_buf, player_name, player_type | 5: high:E5C0, 9D18-9D19, 9E0A-9E0B |
| `S:0A:00:6F` | xs | 6 | 0 | - | - |

## 4. Bytes that change in more than 90 % of runs (scratch)

Computed from `x.tsv`, `xf.tsv` and `xs.tsv` (changed / runs above 0.9); none
was added to an exclude file.

* `x` (24,929 runs): none; the largest is $0002 (cursor y) with 86 %.
* `xf` (10,010 runs): $0002, $99C1, $99C4, $9A1B, $9A1E (5 bytes).
* `xs` (14,997 runs): none.

## 5. Candidates left unnamed, and why

* **Mission load (op 5C)**: 15,258 bytes change only in 5C labels
  ($4000-$8FFF, $E400-$F53F): the mission record replacing the game state. They
  are data of the mission (planets, modules, technologies, players) and not
  variables; `module_table` and the 16 `techNN_values` rows cover part of it.
* **Op-list operands in code** ($A4xx-$B7xx, $9C7B): single bytes that change by
  one or a few units when a screen is left (A7C7 50>51 and B5D1 08>09 on 61,
  inside the op lists of `print_quarter` and `screen_3A`; B058..B13E on 64 and
  36; B22A..B37A on 37). An op store patches them; what the number is was not
  decided from a pair.
* **$D000-bank bytes**: bank1 $DA5B-$DA67 (45 Place), $D052 and $DD0C (47),
  $D246/$D248/$D267/$D97D (40), $D98B (45), $D04A; bank2 $D0D3/$D0D7/$D6E0 (38,
  37), $D494/$D812/$DB6A (09>0B on 37), $D012/$D0BC-$D0BF/$D6F3
  at Next Quarter, bank2 (`var_D012` covers $D012 only by its text and is not counted).
  Each changes in few runs of one label, so the value alone does not give a
  meaning.
* **$E000 area**: the words $E002-$E010 (changes on 69 and Next Quarter), $E020
  (00>03 on 5B), $EC7A (08>09 on 5B), $E3EA (36, 64), $EBAA-$EC08, $EE82-$EE89,
  $F28E, $F46A-$F46F, $F318-$F327: not named, seen in one or two state pairs.
* **$F500-$F644 and $F280-$F3BF at Next Quarter**: part is `news_text`; the
  rest was not read.
* **Screen buffers and stack**: $0700-$0757 and $0400-$0BFF change on every
  draw and are not variables of the game.

## 6. Count

Candidate bytes: bytes in a `labels.tsv` row of a game-action label, in the
three sets together (each in less than 90 % of all runs): **21,298**, of which
16,707 are changed by an op-5C label (15,258 only by 5C).

| | bytes |
| --- | --- |
| candidates | 21,298 |
| inside a `vars.tsv` row before this task | 955 |
| inside a `vars.tsv` row now | 3,650 |
| left | 17,648 |

Without the mission load (5C): 6,040 candidates, 243 inside a row before, 629
now, 5,411 left. A row counts a $D000-$DFFF byte only when its meaning names the
bank (`bank1` or `bank2`).

`vars.tsv` rows: 52 before (32 inferred, 19 observed, 1 hypothesis), 81 now (32 inferred, 44 observed, 5 hypothesis).
