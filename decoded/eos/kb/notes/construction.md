# EOS: construction routines read (P7 T12)

Status: P7 T12. Reader of the `construction` group (32 routine dossiers of
`$WORK/t10/construction.txt`, screen ops 35 37 40 41 42 44 45 47 48 49 6D). All
rows are `inferred` (read from code); no state replay or probe was run. Code
addresses are RAM addresses of the overlay named in the `evidence` of each row
(`view.py dis --image $IMGDIR/<image> [--bank 1] --from A --to B --symbols
$WORK/t10/syms/<image>.txt --ops $KB/ops.tsv`). `$IMGDIR/I0039ceb5` (bank 1) holds
ops 41/44/48 and the helpers, `I105bc615` op 40, `I00980901` op 45, `I032c64ee` op
47, `I09e8d57b` op 42, `I058d89f9` op 35, `Ic15f17bb` op 49, `Iec428127` op 6D.

## 1. Summary

* The station is a 12x12 grid `$F2A0` (cell value `$64` empty, module index at the
  anchor cell, `$6E`+anchor cell number at the other cells of the 4x4 footprint)
  with a per-cell state byte `$F330` (low nibble rotation, high nibble use state).
* A module is bought when it is **placed** (op 41, `$D4DF`): cash `$F012` minus the
  module price `$F3DC`, or one "ready on shuttles" module (`$F0C8+2m`) instead. Placing
  needs: inside the grid (message 0), all footprint cells empty (1), a matching side bit
  with a neighbour (2) unless the grid is empty, enough cash (12). The first module may
  go anywhere. Module record bytes `$2C-$2F` are the side (connection) bits of the four
  cells of the 2x2 core (mask `$D01A` = 1 2 4 8), not an unknown field.
* Use state (op 47): 0 Research (support: Support), 1 Commerce, 2 Inactive; a new module
  is Inactive. Leaving Inactive needs Command and Logistics placed and
  supply >= demand of Power, GGym and Life (messages 3, 6-8); going Inactive needs the
  supply to stay >= demand (9-11). Key G applies the change to every module of the type.
* The class of a modular station is recomputed at each draw of op 41 (`$D69B`):
  `$F46A = $20 | mask`; a bit is set when the count of non-Inactive modules of its
  group is >= 7 (TransBase: 3 x Shuttle Ports + Space Tugs >= 7).
* Advanced stations complete in op 49 `$E290`: cargo counters `$F290-$F293` against the
  module `cargo_needed`; Space Colony needs 100 cargo modules and 40 ore (HC27).
* A player has 32 station slots; the first station is free, later ones cost 250.0 and
  need a permit (`$920C`).

## 2. Routines

| key | name | subsys | confidence | what |
| --- | --- | --- | --- | --- |
| `d1:10:01:30` (`$AE30`) | list_class_choices | construction | inferred | op 35 handler: builds the class list at $ADD4 from the station class $08 ($F46A): Free Form, Class 2, one entry per set class bit, Cargoliner when $921E (Propulsion Units placed) and $AE2B (completed Dry Docks) are non-zero; selection stores $9220[item] into $F46A, sets $F470/$F46F for advanced classes and opens 41 (and 42) |
| `d1:08:0E:00` (`$D100/b1`) | choose_station_slot | construction | inferred | op 40 handler: lists the 32 station slots of the player ($D004[player] base 0/32/64/96); first station free, later ones cost a 250.0 licence (cash $F012, loan $F01E.., permit count $920C); selecting an empty slot names it "E <player><nn>", decrements $920C, sets start quarter $F46C, location $F46F=2, fuel $F28E=20 then opens 41+45 or 41+42 |
| `d1:08:02:0E` (`$DD0E/b1`) | check_support_for_use_change | construction | inferred | activate/deactivate test of op 47: adds or removes the module life/galley-gym/power fields to the station totals $F282.. and fails with message code $6D (6-8 activate, 9-11 deactivate, 3 no Command or Logistics) when supply < demand; keeps crew $F280 and per-type counts $F028/$F106 |
| `d1:0F:0D:2C` (`$B22C`) | list_available_modules | construction | inferred | op 37 handler: builds the module list at $B1C3 (64 entries, pages of 16) from module 0..38; a module with a technology need is listed only if the player technology level (record kind 3, $F430+player letter, $F434+player number) is at least the module tech_letter/tech_number; from op 50/52 screens the list starts at module 9; cell select loads module into $0B and opens 45 |
| `d1:08:08:37` (`$D737/b1`) | get_cell_connection_bits | construction | inferred | neighbour lookup of the grid: for row $8D col $8E returns carry set (and $90 anchor cell, $91 module, $92 rotation, $93 state, $94 connection bits from module_buf+44+index) when the cell is inside the 12x12 grid and holds a module; carry clear when out of range, empty ($64) or $F46E (arrival quarters) non-zero |
| `d1:08:0A:55` (`$D555/b1`) | check_module_joins_station | construction | inferred | for the 2x2 core cell of the module being placed, tests each of 4 sides: the side bit of module_buf+44+cell (mask $D01A) against the neighbour cell connection bit on the opposite side (D737); sets $82 = 1 when one pair matches |
| `d1:08:09:36` (`$D636/b1`) | fill_module_footprint | construction | inferred | writes A into the grid $F2A0 for every non-$1E tile of the 4x4 footprint (module_buf+48 tiles) of the module at anchor cell $80 with rotation $0C (4 rotation formulas) |
| `d3:12:03:4D` (`$E34D`) | show_station_class_info | construction | inferred | op 42 handler: draws station name, class (icon $923E[F46A], name list1), start quarter, S Crew/M Crew, location, and the progress line of the class (Settlement Life/Power/Mine/MDrvr counts $F290-F293 against $E076.., ore $F28F, cargo against $E09A[class], fuel $F28E against $E056[location]); New Class opens 35, Tools Menu 31 |
| `d1:08:0C:38` (`$D338/b1`) | place_module_on_grid | construction | inferred | op 41 handler: draws the 12x12 grid; selects a cell; with $20=1 (placing) checks inside grid ($6D=0), cells free ($6D=1), connection ($6D=2, none needed for an empty grid), cash >= module cost ($6D=12) then fills the footprint, writes anchor cell and rotation, deducts cash $F012 (or one ready module $F0C8+2m) and opens 47; without $20 selects an existing module for 47; recomputes the class (D69B) |
| `d1:08:01:8A` (`$DE8A/b1`) | - | ui | inferred | op 48 handler: "Did not <place/deliver/activate/deactivate>.." plus 3 reason lines from the code $6D (table $DE5A), or "To buy, you need <price> COH <cash>" when $6D >= 12; Ok.. returns to 41+45 |
| `d1:0F:0F:1A` (`$B01A`) | count_completed_dry_docks | construction | inferred | saves the current station record, loops over the 32 station records of the player ($AE2C[player]..+31) and counts those with class 9 (Dry Dock) and $F46B (complete) non-zero into $AE2B; reloads the saved record |
| `d1:08:03:DD` (`$DCDD/b1`) | set_module_use_state | construction | inferred | applies a new use state (sel_cell, $DD0B) to the module at $D052: old state from $F330 high nibble ($DD0C), calls DD0E (support check), then writes the new state into the high nibble of $F330; carry set on success |
| `d1:08:05:B2` (`$DAB2/b1`) | choose_module_use | construction | inferred | op 47 handler: "Use for:" Research / Commerce / Inactive (support modules: Support / Inactive, cell 1 mapped to state 2), Deliver for cargo modules; key G applies the choice to every module of the same type; sel_slot 8 opens 49 (Deliver); success returns to 41 or 45 |
| `d1:08:06:5A` (`$D95A/b1`) | - | ui | inferred | prints "Adds " or "Uses " and the absolute value of $D97D (signed module column) |
| `d1:08:00:4A` (`$DF4A/b1`) | show_support_balance | construction | inferred | op 44 handler: Living/Galley/Power lines with Have ($F284 $F288 $F28C) and Using ($F282 $F286 $F28A) and a Place Mod button (opens 45) |
| `d3:12:06:C4` (`$E6C4`) | - | util | inferred | swaps 13 bytes between $F0..$FC and a table at $E6EE (the stub run by $E6B8) |
| `d1:08:08:F1` (`$D7F1/b1`) | offer_module_placement | construction | inferred | op 45 handler: shows the module picture, name, crew, Life/GGym/Pwr columns, "Buy" price and COH cash or the ready-on-shuttles count ($F0C8+2m), "Bad Cargo for <class>" when a cargo module does not match the station class ($D020[module]); cells Place... (-> 41 placing) / Rotate It ($0C+1 mod 4) / New Module (37) / Tools Menu (31) |
| `ram:D95A:1:5fbc79f9` (`$D95A/b1`) | - | ui | inferred | variant of the Adds/Uses printer (same code in another image) |
| `ram:B22C:-:1ab130c9` (`$B22C`) | - | construction | inferred | variant of the module list handler in another image |
| `d1:08:01:11` (`$DE11/b1`) | support_covers_demand | construction | inferred | carry set when the supply word ($C2,X..) of a total is at least the demand word ($C0,X..) |
| `d1:08:06:7E` (`$D97E/b1`) | - | ui | inferred | builds and draws the module picture (ops 20, 21) for module $0B rotation $0C |
| `d1:08:0D:32` (`$D232/b1`) | fill_default_station_name | construction | inferred | copies the 4 bytes at $D23E (pstr "New") into $F460 for an empty station slot |
| `d3:12:06:B8` (`$E6B8`) | - | util | inferred | runs the stub at $F0: reads ROM byte $FBB3 into Y (machine id) with the language card state saved and restored ($C011 bit 7 tells which bank); callers compare Y with $9219 |
| `d1:08:0C:2D` (`$D32D/b1`) | - | util | inferred | busy-wait delay (nested loop $A0 x 256) |
| `ram:D95A:1:eb1f9a39` (`$D95A/b1`) | - | ui | inferred | variant of the Adds/Uses printer (same code in another image) |
| `ram:D95A:1:e231dfb4` (`$D95A/b1`) | - | ui | inferred | variant of the Adds/Uses printer (same code in another image) |
| `d1:10:00:2F` (`$AF2F`) | append_class_choice | construction | inferred | stores A at $ADD4+X and increments X (adds one entry to the class choice list) |
| `d1:08:03:5D` (`$DC5D/b1`) | - | ui | inferred | draws the frame and fill of the Use-for panel (ops 03, 01) |
| `d3:12:06:01` (`$E601`) | - | ui | inferred | text_sys: prints "/Orbiting:"-style location text (print_record_str of the location record, then the moon string)  |
| `ram:E601:-:f66d0942` (`$E601`) | - | ui | inferred | variant of text_sys (location text) in another image |
| `ram:00F0:-:6e340b9c` (`$00F0`) | - | util | inferred | zero-page copy of the stub swapped in by $E6B8 (bank switch plus ROM id read) |
| `ram:D95A:1:e3b0c442` (`$D95A/b1`) | - | ui | hypothesis | static row: same entry address as the Adds/Uses printer in other images |

Key forms: `d1:`/`d3:` keys are disk coordinates of the routine in `routines.tsv`; `ram:` keys
are variants. `ram:B22C:-:1ab130c9` (variant of op 37) has no `labels.add.tsv` row: it is
the same code as `d1:0F:0D:2C` in another image, so it takes the same name when merged
(section 6).

## 3. Variables

Rows are in `$WORK/t12/vars.add.tsv` (32 rows). Main ones (all `inferred`):

| addr | name | meaning |
| --- | --- | --- |
| `$F2A0` (144) | `station_grid` | 12x12 grid, row*12+col; `$64` empty |
| `$F330` (144) | `station_grid_state` | low nibble rotation, high nibble use state |
| `$F280` / `$F282` (12) | `crew_total`, `support_totals` | Life, GGym, Power as [demand u16][supply u16] |
| `$F28E`, `$F28F`, `$F290-$F293` | fuel, ore, cargo counters | delivery and Space Colony |
| `$F46A-$F470` | station record fields | class, complete, start quarter, owner, arrival, location, moon |
| `$F028`, `$F0C8`, `$F106` (80 each) | module counts | active, ready on shuttles, in Research |
| `$920C` (4) | `new_station_permits` | per player |
| bank 1 `$D058` (40) | `grid_module_counts` | non-Inactive modules per type |
| `$DA8A` (40) | `module_use_kind` | 0 none, 1 support (2-6, 38), 2 commerce/research (9-26) |

`var_D012` (existing row, "class state") is the flag of op 45/41: 1 when the module comes
from the ready-on-shuttles stock (no cash needed), 0 when it must be bought (`$D88F`,
`$D8C9`; read at `$D4DF`).
Fields of the module record read by the code: `module_buf+18` crew, `+19..+21` Life, GGym,
Power (signed), `+23` cargo_needed, `+24..+26` tech index, letter, number, `+28..+31`
cost (u32), `+44..+47` connection bits of the four 2x2 core cells (structs `bits_2c`,
`bits_2d`, `byte_2e`, `byte_2f`), `+48..+63` tiles of the 4x4 footprint (`$1E` = no cell).

## 4. Rules

Message codes: `$6D` is the reason, `$6E` the verb (0 place, 1 deliver, 2 activate,
3 deactivate); op 48 prints "Did not <verb>.." and the three lines of table `$DE5A`
(list 2 items 70-94): 0 inside grid, 1 open place, 2 connect to the modules, 3 need
Command and Logistic Mods, 4 stations all built in this orbit, 5 station not found in
orbit, 6-8 need more Life/GGym/Pwr modules to activate, 9-11 need Life/GGym/Pwr
modules in the station, `>= 12`: "To buy, you need <price> COH <cash>".

**R1 Station slots (settles HC3).** Op 40 shows the slots of the player: the first record
index is `$D004[player]` = 0, 32, 64, 96; the record loops use `AND #$1F`. Listing stops
at the first empty slot, which is shown as selectable "New" only while `$80` is non-zero.
If slot 0 of the player is occupied: cash `$F012` minus 2500 (250.0) must be >= 0, the
four loan bytes `$F01E-$F021` must be 0, and `$920C[player]` must be non-zero; failing
the first two gives "Pay loan and have 250$ for new station", failing the permit gives
"You need more TransBases for new stations". If slot 0 is empty none of this is tested
and no licence is paid (`$88` stays 1, `$D2EA`). Selecting an empty slot: `$920C[player]`
-1, name "E <player><nn>" (nn = BCD of the slot), `$F46C` = quarter_no, `$F46F` = 2,
`$F28E` = 20 (`$D29C-$D2E5`), pay 250.0 only if `$88` = 0 (`$D2ED-$D2F6`).

**R2 Placing a module (HC4, HC5, HC6).** Op 45 offers Place.../Rotate It/New Module/Tools
Menu; Rotate It does `$0C` = (`$0C`+1) AND 3. Op 41 with `$20` = 1: `$82` = 1 if all 144
cells are `$64`, else 0. For each of the 16 tiles of `module_buf+48` that is not `$1E`
(`$D42D-$D4D3`), the cell for rotation `$0C` (four formulas at `$D43E-$D487`) must be
inside 0-11 x 0-11 (else `$6D` = 0) and hold `$64` (else 1); for tiles in the 2x2 core
(row, col < 2) `$D555` tests the four sides: own side bit (`module_buf+44+2r+c`, mask
`$D01A[(4-rot+side) AND 3]`) AND the neighbour bit on the opposite side from `$D737`
(neighbour must exist, `$F46E` = 0); a match sets `$82` = 1. `$82` = 0 gives `$6D` = 2.
Then payment (`$D4DF`): if `var_D012` = 0, cash `$F012` minus `module_buf+28` (u32); a
negative result gives `$6D` = 12 and nothing changes; else store the result. If `var_D012`
= 1, the ready count `$F0C8+2m` is decremented. Then op 46 redraws, the footprint is
filled with anchor+`$6E` (`$D636`), the anchor holds the module index and `$F330` holds
`$0C` and state (2 for kind 1/2 modules, 0 otherwise) and op 47 opens. Cash is only
changed here and in op 49 (R7); op 45 and 37 only show the price.

**R3 Module list (HC7).** Op 37 lists module 0..38 (from 9 on charging/research screens
`$60` AND `$F8` = `$50`; screen `$72` lists all). A module with tech index 255 is always
listed; else the technology record kind 3 of the player must satisfy
`$F430+player >= module tech_letter` and, if equal, `$F434+player >= tech_number`.
(`structs.tsv` places the per-player letters at `$30` and numbers at `$38`; the code reads
`$34`.)

**R4 Use states (HC1, HC9).** `$DA8A[module]`: 0 no state, 1 support (cells Support,
Inactive; cell 1 is mapped to state 2 at `$DC8D`), 2 Research/Commerce/Inactive. State
byte in `$F330` high nibble. `$DD0E` (new state `$DD0B`, old `$DD0C`): new = 2 and old = 2:
nothing; old != 2 and new = 2 (deactivate): remove the supply (positive fields) and
re-credit the demand, for power then GGym then Life; if supply < demand afterwards,
`$6D` = 9 + field (11 Power, 10 GGym, 9 Life), `$6E` = 3; on success active count
`$F028+2m` -1, `$F280` crew -= crew. Old = 2 and new != 2 (activate): first both
`$D058` (Command) and `$D059` (Logistics) must be non-zero (else `$6D` = 3), then add the
module fields (negative = demand) in order Power, GGym, Life, and require
supply >= demand per total (`$DE11`); failure `$6D` = 6 + field; on success `$F028+2m` +1,
crew added. Totals are copied back to `$F282` only on success. For kind 2: `$F106+2m` counts
modules in state 0 (Research). Key G (`$47`) repeats this for every cell holding the
module type until one fails.

**R5 Class of a modular station (HC12-HC18).** On each draw of op 41 (stations whose
`$F46A` is below 8 or at least `$20`), if a module exists: `$D69B` counts the modules
placed per type that are **not** Inactive (`$F330` nibble != 2) into `$D058+type`, then
`$F46A` = `$20` OR bits, a bit set when a sum is >= 7: bit 0 `$21` types 10-14 (Energy
Platform, Chemical Lab, Space Telescope, Weather Center, Computer Lab); bit 1 `$22`
types 15-16 (Communications, Deep Space Relay); bit 2 `$24` types 17-21 (Resource
Platform, Forestry Lab, Agriculture Lab, Biology Lab, Pharmaceutical Lab); bit 3 `$28`
3 x ShuttlePort(22) + SpaceTug(23); bit 4 `$30` types 24-26 (Space Alloys Lab,
Fabrication Lab, Building Platform). Display item: table `$923E`: `$20` Class 2, one bit
the class, two or more bits Class 1. A Cargoliner (7) is not recomputed; an empty grid
keeps 0 (Free Form). `$921E` = count of type 38 (Propulsion Unit).

**R6 Class choice (op 35, HC20).** Item to class code through `$9220` (00 20 21 22 24 28
30 07, then 8-15). List: Free Form for `$08` = 0; Class 2 and one entry per set bit for
`$08` >= `$20`; Cargoliner (item 7) when `$921E` and `$AE2B` (completed Dry Docks of the
player, `$B01A`) are non-zero.

**R7 Delivery (op 49, HC21-HC27).** Pay as in R2 (ready stock or cash `$F012` minus price;
message 12 when short). `$E290`: if `$F46B` (complete) is set, fail. Counter `$F290+k`
(k = 0 generic; module 29 Settlement Life 0, 30 Power 1, 31 Mine/Ore 2, 32 Mass Driver 3)
must be < `module_buf+23` (cargo_needed), then +1. Total `T` = sum of the four counters.
Complete (`$F46B` = 1) when: class 14 (Space Colony): `T >= 100` and `$F28F >= 40`; class
8 (Space Hospital): `T >= 12` (also adds 2 x 12 to `$F028+2m` and 12 to `$F106+2m`);
settlement chain: class 10 `T = 12`, class 19 (Fuel Depot) `T = 20`, class 20 (Ore Mine)
`T = 36`; all others (Dry Dock 20, Catcher 8, Mat Plant 32, Fab Plant 40, Explorer 15)
`T >= cargo_needed`. The target station is searched among the player's 32 slots: class
must fit the module (`$E020[module]`; for settlement modules classes 10/19/20 with module
index limits), `$F46B` = 0, same location `$F46F/$F470`; errors 4 (none left) and 5
(none found).

**R8 Fuel (HC31, partial).** New station `$F28E` = 20. Op 42 shows "Of <$F28E> Fuel" and
the cost `$E054` = `$E056[$F46F]` (5 10 10 5 15 15 10 10 5), or 2 when `$F470` != 0; if
`$F28E` minus the cost is negative, or the ROM id check `$E6B8` (Y against `$9219`)
fails, "Trapped in Gravity Well" is shown. Op `$E62D` subtracts the cost from `$F28E` for
a Cargoliner moving off.

**R9 Scroll (HC10).** Op 6D `n`: 0 up, 1 down, 2 left, 3 right (by the table at
`$E631`/`$E63D`/`$E625`): copy all cells (pointers `$65+` adjusted by +-12 or +-1), only if the
edge row or column that is vacated holds no module.

## 5. Differences from the manual

Rows in the form of `notes/manual-differences.md` section 1 (disk coordinate = RAM
address in the named image; "code" = read, not run).

| # | What | Disk coordinate | Disk value | Manual value | Manual page | See it again | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| C1 | Trans Base class threshold | `$D701-$D70C` in `I0039ceb5` bank 1 | 3 x Shuttle Ports + Space Tugs >= 7 (2 ports + 1 tug qualify) | 3 Shuttle Ports or 7 Space Tugs | PDF p.12 | `view.py dis --image $IMGDIR/I0039ceb5 --bank 1 --from D69B --to D736 --symbols $WORK/t10/syms/I0039ceb5.txt --ops $KB/ops.tsv` | code (T12) |
| C2 | Space Colony requirement | `$E2FF-$E309` in `Ic15f17bb`; table `$E09A`+14 and `$E07E` in `I09e8d57b` | 100 cargo modules and 40 ore | Appendix B: 100 modules, 40 tons; chapter 2: 100 ore, 40 modules | PDF p.9, 12 | `view.py dis --image $IMGDIR/Ic15f17bb --from E290 --to E33F --ops $KB/ops.tsv` | code (T12): chapter 2 is wrong |
| C3 | What counts toward a class | `$D6A7-$D6BB` | only modules not Inactive | modules (no state mentioned) | PDF p.12 | same command, `--from D69B` | code (T12) |
| C4 | Class 2 | `$D6C1-$D6CC` | any non-Cargoliner station with at least one module | Command plus Logistics | PDF p.12 | same | code (T12); other code that sets `$F46A` was not read |
| C5 | Six-module station excess power | module table values in `d3` (power Station Power +35, Life A -5, Galley & Gym -10) | 20 | 15 | PDF p.4 | `records.py show --at d3:01:04:00 --stride 64 --count 9 --struct module` | computed from the table; the manual's six modules may differ |
| C6 | Class change: Class 1 | `$923E` table | `$F46A` is recomputed from the modules at each draw of op 41, so a class chosen in op 35 can be replaced by the computed one | choice by the player | PDF p.12 | hypothesis only, see section 6 | open |

## 6. Open

* `ram:B22C:-:1ab130c9` has no labels row (variant of `d1:0F:0D:2C`, same code in image
  `I15c160cf`); merge it with the same name.
* Ops `6D` (`$E6C1`) and `49` (`$E10F`) have no key in `routines.tsv` (they sit in code
  that the table folds into other routines); they are read above (R7, R9) but have no
  `subsys.add.tsv` row. Op `4C` (`$D358`) draws the
  picture of a station of class 8-`$1F` (stations-advanced.md section 6).
* C6: after a class choice in op 35 the grid draw recomputes `$F46A` (`$D6CA-$D72F`);
  whether the choice survives was not run. The quarter routine at `$E1B0` (setup group)
  reads the bits of `$F46A` one by one, so a Class 1 station probably gets all its classes.
* HC28-HC36: location rules, class change after delivery, refuelling, the Cargoliner
  flight (op `$E62D`) and per-quarter ore are not settled. `$AE16[class]` and `$D020`/`$E020`
  (module to class table, its entries differ between images) need a run.
* HC2, HC38, HC39: arithmetic of the module table only; the "support set" of the manual is
  not defined in code.
* `$F28E` fuel check: the call of `$E6B8` compares the ROM id byte (`$FBB3`) with `$9219`.
  A mismatch is treated as "Trapped in Gravity Well" (op 42) or sets `$9208` = `$15`
  (op 42, `$E388-$E392`); this looks like a machine-identity check; its meaning is a
  hypothesis.
* `$D020` (module to class) holds `$0A` for modules 29-32 in the op 45 image and `$14` in the
  op 49 image (`$E020`); the "Bad Cargo for" test of op 45 uses the first.
* Keys of this group that are only UI (`ui`, `util`) carry no name by design.
