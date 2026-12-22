# EOS: activities routines read (P7 T13)

Status: P7 T13. Reader of the `activities` group (commerce and charging,
research, probes, shuttles, the Activities list). Source: the 15 routine
dossiers of `$WORK/t10/activities.txt`, listed with `view.py dis --image <image>
[--bank 2] --from <ram> --to <end> --symbols <syms> --ops ops.tsv`. Image names
are those of `routines.tsv` (`I...`). "inferred" below means read from code; the
only observed rows say so.

Reading hints (apply to every listing): the zero-page bytes `$80-$8C` are called
`tv_tune_state` in `vars.tsv`, but these handlers use them as local variables
(the television-question loop is not running). `X`/`Y` of `BRK` lists are
patched operands: a store such as `STX $E30C` writes the argument byte of a later
op in the same routine (the op list is data inside the routine).

## 1. Summary

* The group holds the handlers of screen ops 38 (Activities list), 50 (module
  charge), 52 (research goal), 64 (probes), 65 (shuttle missions), 66 (Load
  Module), plus three small helpers (icon row, Research Goal marks, the "Adds /
  Uses" text). Several keys are the same routine seen in other images (`ram:B3F0`
  and `ram:D79A` variants, two cut-off `D8C9`/`D8FE` slices).
* Money is in **tenths of a credit** in u32 big-endian (`F012-F015` is the
  current player's cash; `F014` is its low half). The calculator ops 28-2F work
  on `$F4-$F7`.
* **Probes (op 64)** keep a list of 4-byte records (kind 2, `$5E00+4i`). Launch
  Probe costs **40.0** (400 tenths; observed `F014` 2000 -> 1600), needs a free
  record and cash >= 40.0, then opens the world menu (op 36) which stores
  the destination and the ETA.
* **Shuttles (ops 65, 66, 67)** keep up to 128 mission records (kind 5, 20 bytes,
  `$67EC+20(i+1)`). The first time op 65 runs for a player it fills the schedule
  with op 67; op 66 loads one module into a mission's cargo slots and pays its cost.
* **Commerce charging (op 50)** shows seven last-quarter figures per module type and
  changes the charge for next quarter in steps of 1.0 or 0.1; no ceiling, floor 0.
* **Research (op 52)** shows the per-module-type research counts and sets the goal
  (1 Enhncmnts, 2 Breakthrus) in the player record.
* **Activities (op 38)** lists the 16 technology records; "demand index" is the
  technology record's `value_now` (`+$10`), which is **200.0** at the start in all 16
  records.
* **Advertising (op 68, outside the file, read for HA7-HA10)** changes one byte per
  player in the technology record at `+$38` (disk 50, cap 200); the price table is
  100..700 tenths for strengths 1..7.

## 2. Routines

| key | name | subsys | confidence | what |
| --- | --- | --- | --- | --- |
| `d3:11:02:91` | `launch_probe` | activities | observed | op 64 handler `$E291` (arg 0 draw, 1 select, 2 store a probe) |
| `d3:11:04:C7` | `show_shuttle_missions` | activities | inferred | op 65 handler `$E4C7`: schedule list, mission cargo bay; first look of the quarter runs op 67 (R7, observed) |
| `d3:11:06:E4` | `load_shuttle_module` | activities | inferred | op 66 handler `$E6E4`: module detail, Load Module, paging |
| `d3:11:07:F1` | - | ui | inferred | prints `Adds `/`Uses ` and the absolute value of the byte at `$E814` |
| `d1:0B:0B:2B` | `set_module_charge` | activities | inferred | op 50 handler `$D42B` (bank 2): last-quarter figures, Chrg Up / Chrg Dn |
| `d1:0F:0C:F0` | `show_activities` | activities | inferred | op 38 handler `$B3F0`: list of the 16 technologies, Tools Menu / Modules.. / Advertise.. |
| `ram:B3F0:-:39b3bff2`, `ram:B3F0:-:4f8ec9a3` | `show_activities` | activities | inferred | the same handler in other images (draw path only; entry only) |
| `ram:D79A:2:a0a8f946` | `set_research_goal` | activities | inferred | op 52 handler `$D79A` (bank 2) |
| `ram:D79A:2:9fdd77ed`, `ram:D79A:2:4e868125` | `set_research_goal` | activities | inferred | static variants of the same handler (panel draw only) |
| `ram:D8C9:2:97200a13` | - | ui | inferred | `$D8C9`: draws A icons of kind X in rows (x from `$65` step `$11`, wrap at `$BA` to next row, y from `$20` step `$12`) |
| `ram:D8FE:2:7f3d8f38` | - | ui | inferred | `$D8FE`: draws the Research Goal radio marks (`$7E` unselected, `$7F` selected at `$D005` / `$D009`) |
| `ram:D8C9:2:4affebff`, `ram:D8FE:2:63f1ea5e` | - | ui | hypothesis | the first 7 / 2 bytes of the two helpers only |

Outside the file, read in full because the screens depend on them:

| key | name | confidence | what |
| --- | --- | --- | --- |
| `d3:11:08:95` | `schedule_shuttle_missions` | inferred | op 67 `$E895` (activities logic): see rule R9 |
| `ram:D75B:2:*` (`$D75B`) | - | inferred | loads the per-module research tables of the player into `$80-$87` and computes `$88` = research count x `F3E4` |
| `ram:DA2D:2:*` (`$DA2D`) | - | inferred | op 59: `$8C` = 1 when the sponsor of a technology is the current player and the technology lists module `$0B` |
| `ram:D672:2:*` (`$D672`) | - | inferred | op 54: demand change and class (rule R6) |
| `$EA27` (`d3:11:0E:..`, image `I8fde9f5b`) | - | inferred | op 68, Advertise (rule R10); no routine key was looked up |

## 3. Variables

New rows are in `$WORK/t13/vars.add.tsv` (39 rows). The important ones:

| address | name | what |
| --- | --- | --- |
| `$05` | `player_index` | current player (kind-6 index) |
| `$0B` / `$0D` / `$0E` / `$0F` | `module_index` / `activity_index` / `probe_index` / `mission_index` | kind-1 / kind-3 / kind-2 / kind-5 record indices |
| `$09`, `$0A` | `world_index`, `body_index` | the choice of the world menu (op 36) |
| `$16`, `$19`, `$1A`, `$1F` | `flag_shuttles`, `flag_sponsors`, `flag_ads`, `flag_sound` | Goodies toggles; nonzero = on (Goodies prints " Off", the opposite) |
| `$60` | `cur_screen_op` | the screen op last drawn |
| `F47C` (4) | `probe_record` | owner, quarters to arrival, world, body |
| `F450` (20) | `shuttle_mission` | shuttle type, flight no., launch quarter, 8 cargo slots, owner |
| `F44E`, `F44F` | `shuttle_slots`, `shuttle_flight_counter` | bytes `+$0E`, `+$0F` of the kind-4 record |
| `F03A`, `F08A`, `F118`, `F140`, `F168`, `F190` (40 each) | player tables | modules by type now / last quarter; in research now / last quarter; enhancements; breakthroughs |
| `F1B8` (20), `F1CC` (20) | `research_goal`, `use_percent_last_qtr` | per commerce module type (m = 9-28) |
| `F1E0` (80), `F230` (80) | `charge_now`, `charge_last` | u32 tenths per module type |
| `F42D`, `F430`, `F438`, `F43C` | technology record fields | sponsor, level letters, ad level per player, covered module types |
| bank 2 `D0C0..D0CC`, `D0D0`, `D0D4` | scratch | commerce figures (R4), demand change (R6) |

Player record layout, from the loops of ops 50 and 52 (each table is indexed by
the module number m = 9..28 of the commerce modules, so a table of 20 entries
starts at its offset + the width x 9): `+$28+2m` modules owned now, `+$78+2m` at the
last quarter, `+$106+2m` in research now, `+$12E+2m` in research last quarter,
`+$156+2m` enhancements, `+$17E+2m` breakthroughs, `+$1AF+m` research goal,
`+$1BC+4m` charge now, `+$1C3+m` use percentage last quarter, `+$20C+4m` charge
last quarter. The fields at `+$118` (m = 9, `+$106+18`), `+$140`, `+$168`, `+$190`
close up against the 20 flags at `+$1B8`, the use bytes at `+$1CC` and the charges
at `+$1E0`/`+$230` of `structs.tsv` (which names only the flags and the charges).

## 4. Rules

Each rule is the code's order of steps. No `H` id is closed by a state replay;
the values come from listings.

**R1. Probes list (op 64 arg 0, `$E291`).** Sets `$60 = $64`; draws the frame,
the headings (Probe, Dir, Planet, Orbit, ETA) and column bars. It scans kind-2
records from index 0 up to 255 for the first with byte 0 = `$64` (free): that
index goes to `$80` (the "next free" record), `$8A = 1` if all 256 are used. The
page start `$82 = ($80 AND $F0)` shows 16 rows. A row is: `# n` (n = index + 1);
the owner (byte 0 + 1, column "Dir"); the world name by op 24 with bytes 2, 3
(world record `$4000+512(world+1)`, name at `+$36+10(body+1)`); then byte 1 as
`n Q` (quarters to arrival) if nonzero or `Orb` (in orbit) if zero. The loop stops
at the first record whose byte 0 is `$64`. HA19.

**R2. Launch Probe cost and menu (op 64 arg 0).** If no record is free
(`$8A != 0`) only the list and "List Forward / List Backward / Tools Menu" show.
Otherwise the text "To launch a probe, you need 40.0 COH" is drawn and
`calc_a = cash(F012, 4 bytes) - 400`; the item "Launch Probe" is added (menu
grid 4 rows instead of 3, `$88 = 0`) only if `calc_a >= 0`. Constants: record
list type 2, marker `$64`, cost `$190` (400 tenths). HA19.

**R3. Probe selection (op 64 arg 1) and store (arg 2).** `A = sel_cell + $88`: 0
= Launch Probe: cash(F012) -= 400 and store; `$09 = 2`, `$0A = 0`; menu bar 0;
text "Probe is launched.  Select World to Explore.."; op 36 draws the world menu.
1 / 2 = page start `$82` +/- `$10` and redraw; anything else runs op 31 (Tools
Menu). Arg 2 (called by op 36 when `$60 = $64` after the player picks a world, at
`$B19D`): `$0E = $80`; byte 0 = `$05` (owner), bytes 1-3 already set by op 36
(`$F47D` ETA, `$F47E` world `$09`, `$F47F` body `$0A`); `12 02` stores the record;
then the list is drawn again from the following page. The ETA of op 36 is the
difference of the orbit numbers (`+$13`) of the target and of its home world (table
`$B05A`), or 1 when that difference is 0 for another body (`I45621164 B160-B17A`).
HA19, HA23 (partly).

**R4. Commerce figures (op 50, `$D377` and the list at `$D48B`).** For module type
m (`$0B`): `$8C = use% last quarter = P[$1C3+m]`; `$80 = owned now - in research
now`; `$82 = owned last quarter - in research last quarter` (both with the tables
of section 3); `$84 = charge now = P[$1BC+4m]`; `$88 = charge last quarter =
P[$20C+4m]`. Then `D0C0 = $82 x $88` ("Expect"), `D0C4 = D0C0 x $8C / 100`
("Receive"), `D0C8 = $82 x F3E4` ("Total Op", `F3E4`, module record `+$24`, the last
quarter's operating cost), `D0CC = D0C4 - D0C8` (profit; `D0C8 - D0C4` with the text "Loss" when
negative). Drawn: use % ("% Use L Qtr"), modules in commerce, `F3E0` cost to
operate, Charging `$84`, Charged `$88`, then Expect, Receive, Total Op, Profit,
and a bar of height `(160 - use%) / 2`. HA5. The four figures are `observed` for
module 27 (`analysis/bank_capture.py`, case `last-module`).

**R5. Charge change (op 50, arg != 0, `$D593`).** Cell 0 (Chrg Up) patches the op
at `$D5B8` to 28 (add), cell 1 (Chrg Dn) to 29 (subtract); the constant is 10 (1.0)
if `input_code` is `$82` or `$47` ("G"), else 1 (0.1). `calc_a = $84 +/- const`;
a negative result becomes 0. No upper limit. The new value goes to `$84` and,
after the list, to `P[$1BC+4m]` (`D5E5-D5FD`). The code does not read the demand
index or other players. HA2, HA4.

**R6. Demand index (op 54 `$D672`, screens 38/51).** `D0D0 = value_now - value_prev`
(technology record `F410`, `F414`); `D0D4 = value_now / 10`. Text item "Up" or,
when `D0D0` is negative, "Down" (then `D0D0` is made positive); the colour from the
table `$9204-$9207` is chosen when `D0D4 - D0D0` is negative (a change over 10%).
Op 51 prints `F410` ("Demand", one decimal) and `D0D0`. HA1 (200.0 at the start on
disk), HA6 (partly).

**R7. Shuttle schedule (op 65 arg 0, `$E4C7`).** observed for the creation rule
(`schedule_capture.py`, `port/checks/vectors/shuttle-schedule.tsv`): `player_type`
(`$F026`) < 2: set it to 2 and run op 67 three times with arguments
`(q+1, (q>>2)+3)` (6 if `q = 1`), `(q+2, (q>>2)+1)`, `(q+3, (q>>3)+1)`
(`q = quarter_no`, `$04`). `player_type` >= 2 skips all three: a second look of the
same player in a quarter changes nothing (case `q1-again`, 2 -> 2), another human
player's first look adds its own flights (case `q1-second`, 1 -> 2). Op 60 sets 2
back to 1 at the quarter end (`$E169-$E174`). Op 65 writes the type only in the
work buffer `$F000`; the record at `$7200+$280p` still has the old byte when op 65
goes on. The record gets the 2 when the player is left (observed: case `q1-second`,
`$7226` = 2 at point `before`), so coming back in the same quarter makes no flights.
A new game has no flight before the first look (the 128 records are free;
case `q1`). The Shuttles item of the Tools Menu (op 31) is there only when `$16`
(the Shuttles rule) is nonzero (observed: screenshots of roots `m00`, `$16 = 0`, and
`m02`, `$16 = $10`), so with the rule off no player reaches op 65.

**The number of flights and the random stream depend on who opens the Shuttles
screen and when, so a comparison of two games with the same seed is valid only if
the same players open the tab at the same points of the same quarters.**

Then the screen (static): headings Shuttle Mission, Launch, Own, Ton; rows from the
kind-5 record index `$80`, 10 rows per page (List Forward/Backward step 8, `AND
$7F`). A row: shuttle type name (`F440`, kind-4 record `$F450`) + flight no.
(`F451`), launch quarter (`F452`, op 25), owner (`F45C + $16`: 0-3 EOS, 4 EOS, 5
NASA, 6 ESA, 7 DoD, 8 Sat), free tons `$88` = number of cargo slots equal to `$64`.
The mission panel shows the same, then the 8 cargo slots (loop to the type's slot
count `F44E`): `<$28` = module name if the owner is the current player else
"Filled"; `$28-$2C` = text 31-35 (Filled, Expedition, Space Lab, Classified,
Commercial); others "Available" (counts `$84`, first free in `$86`). HA25.

**R8. Load Module (op 66).** The detail panel of module `$0B`: picture, Adds/Uses
Life, GGym, Pwr (`E7F1`), "Uses n Tons" (mass `+$16`), the price (`+$1C..`, one
decimal) and the player's cash. The item Load Module appears only if
`$84` (free cargo slots counted by op 65) `>= mass` (`module_buf+22`) and
`calc_a = cash - cost >= 0` (cost = `module_buf +$1C`, 4 bytes at `F3DC`).
Choosing it: for `mass` slots from `$86` the byte `$28` is stored; the first
slot gets the module number `$0B` and the owner byte `F45C+X` = `$05`;
`12 05` stores the record; **cash -= cost**; the mission panel is redrawn.
Items 1, 2 page the mission list (`$80` +/- 8), 3 = op 37 (New Module list),
other = op 31. HA24 (cost at load time), HA25.

**R9. Schedule generator (op 67, `$E895`, arguments `a`, `b`).** `a` is the launch
quarter of the new flights, `b` how many. observed (`shuttle-schedule.tsv`, 10
cases) unless marked static. `view.py dis --image I321771a4 --from E895 --to EA25`.

1. Nothing is purged. From record 0, the used records with launch quarter <= `a`
   are counted (`$E8BD-$E8E0`); their number is the insertion index. So new flights
   go behind the flights of the same quarter. Then the used records from there to
   127 are counted (`$E8E5-$E8FB`); free = 128 minus both. No free record: return.
2. The records behind the insertion index are moved to the end of the table
   (`$E90A-$E931`), and back behind the new ones at the end (`$E9E2-$EA21`).
3. `b` is cut to the free count (`$E933-$E93B`; case `table-full`: 5 free, q=5, the
   first pass gets 4, the second 1, the third nothing).
4. For each new record the type is drawn first: `random(32)`, `random(24)` in
   quarter 1, again while the type's counter byte (kind-4 record `+$0F`, `F44F`) is
   0. In quarter 1 the sixth record of a pass (only the first pass has six) is type
   24 (SD/HLV A) without a draw; if its counter were 0, types are drawn as usual
   (static). With no type in the range that has a counter the loop does not end
   (static).
5. Flight number = the counter, which then rises by 1 and becomes 0 at `$FB`: the
   type gets no more flights (case `counter-wrap`: 250, then 0).
6. In quarter 1 no further draw: owner 4, cargo slots 0-3 `$64` (free). Later
   `random(100)`; 20 or more: the same. Below 20: owner = `random(4) + 5` (5-8) and
   slots 0-3 = owner + `$24` (`$29-$2C`, filled by an outside user). Only four
   slots are written (`$E9B9-$E9BF`); no type has more than 4 (slot counts 2 and
   4, `$6600`).
7. The record is built in the buffer `$F450` and so keeps the buffer's other bytes
   (`+$03`, slots 4-7, the owners of slots 1-3): those of the record loaded or moved
   last, here `$64` and 0. static: after a move behind a flight with a player's
   module in slot 1-3, the new flights get that owner byte on a free slot. The
   screen shows the slot as Available, so the port does not copy these bytes.

The port is `game/activities/ShuttleSchedule.cpp` (command `OpenShuttles`); where no
type has a counter it stops adding flights instead of looping. HA25 (flight
numbering).

**R10. Advertise (op 68, outside the file).** 7 kinds (Pamphlet .. Orbital) at
prices 100, 200, ..., 700 tenths (table `$E010`, bank-less high RAM); strength is
`n = cell + 1`. If `cash - price < 0` the text "Did not" + "Advertise.." (list 2 item `$41`, list 0 item `$4D`) shows;
else cash is stored, a tone sounds three times, and in the technology record `$0D`
the byte `+$38+$05` rises by `n` (cap `$C8`) and each other player's byte falls by
`n` (floor 0 by wrap check `>= $C9`). The record is stored (`12 03`). Offered only
when `$1A` is nonzero (Ads toggle) and `$60 != $53` (op 38 `$B49B`). HA7-HA10.

**R11. Activities list (op 38, `$B3F0`).** Arg 0 draws the 16 technology names
(loop X = 0..15, kind-3 record) with op 54; slot 7 has 16 cells; the name colour
is `$9204 + ($44 - letter)` of the player (`F430+$05`). Arg 2 shows the selection.
Selection: slot 7 = technology cell -> `$0D = cell`, run the op in `$60` (51 or
53); slot 8 cell 0 = Tools Menu (op 31); cell 1 = op `$60 - 1` (50 from 51, 52
from 53, "Modules.."); cell 2 = op 68 (Advertise..).

**R12. Research (op 52, `$D79A`).** Arg 0 draws the module's name, picture,
`$80` modules in research, `F3E0` cost to operate, `$82` last quarter (count),
and either `F3E4` cost to operate per module + `$88` Total Op or, when `$8C != 0`,
"No costs / Sponsored!" (`$8C` from op 59); Enhncmnts `$84` and Breakthrus `$86`
with icon rows (cap 29 per row set: `$1D`; kind `$21` breakthrough icons first,
then `$20`). Arg != 0: `P[$1AF+$0B] = sel_cell + 1` (1 Enhncmnts, 2 Breakthrus);
the marks are redrawn. HA11, HA12 (the toggle only).

**R13. Sponsor flag (op 59).** `$8C = 0`; if `$0B` is in 9..27, for each of the 16
technology records, if the sponsor byte `+$2D` equals `$05` and one of the four
ids `+$3C..+$3F` equals `$0B` then `$8C = 1` and `$D75B` runs again. HA18 (part).

## 5. Differences from the manual

| # | What | Disk coordinate | Disk value | Manual value | Manual page | See it again | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | Ad strength limit | op 68, `$EAED` / `$EB05` | the buying player's byte is capped at `$C8` (200) per technology and starts at 50; the others floor at 0; no 50 limit per purchase | an ad cannot move a player's use by more than 50% | PDF p.5 | `view.py dis --image I8fde9f5b --from EA27 --to EB45 --symbols syms/I3799688e.txt` | code-read; only a difference if the byte is the use percentage (open) |
| 2 | Probe limit | op 64 `$E300-$E31C` | no Com Base or probe count test: only a free record among 256 and cash >= 40.0 | a Com Base handles 7 probes | PDF p.13 | `view.py dis --image I45621164 --from E291 --to E4C6` | code-read (the limit may be applied elsewhere) |

## 6. Open

* Which op prints the "Up"/"Down" text and which sets the colour for each of the 16
  names on op 38 (op 54 only chooses the item and the colour; the print is not in
  the 15 routines). HA6 stays open.
* Whether the technology `+$38` byte is the player's "percentage use" of the
  activity (it starts at 50 and caps at 200). HA7-HA9.
* The percentage use computation, price effects and competitor effects, the
  research results (enhancements, breakthroughs, sponsor 50% rule) all run at
  quarter end and are not in these routines. HA2-HA4, HA12-HA18, HA22, HA26.
* `player_type` (`$F026`) 2 marks a human player who has had this quarter's first
  look at the Shuttles screen (R7, observed); 1 = not yet, 3 = computer.
* The probe record byte 0 is shown as "Dir"; read here as the owner (director)
  index since op 64 stores `$05` there (hypothesis on the heading).
* `HA21`, `HA20`, `HA23`, `HA24`, `HA27`: no test of Com Base, Jupiter, fuel or the
  Shuttles flag `$16` was found in ops 64-66.
* R9 items 4 (type 24 with counter 0, no eligible type) and 7 (stale bytes) are read
  from the code only.
* Routine rows for ops 53 (research activities), 68 and 36 (outside the file) were
  not named; op 68 was read only for the rules above.
