# EOS: station location, advanced classes and Cargoliners (P11 T22)

Status: P11 T22. Read from code in the overlay images; no emulator run. Rows are
`inferred` unless a snapshot byte or scene is cited (`observed`). Notation:
`$IMGDIR` is `/home/ubuntu/eos/p6-work/work` (the `.ram` images named in
`construction.md` section 1); `view.py` is `tools/re/view.py`; `dis` commands take
`--image $IMGDIR/<image> [--bank 1] --from A --to B`, `hex` commands take
`--image $IMGDIR/<image> [--region hi] --range A-B` (region `hi` counts from `$E000`,
`lc1` from `$D000`). Images: `I058d89f9` op 35, `I105bc615` op 40, `I0039ceb5` bank 1
ops 41/45/47, `I09e8d57b` op 42 and op `4A` (`$E62D`), `Ic15f17bb` op 49,
`I001654da` op 31, `Icf9ed653` op 36, `I1a93baf4` bank 1 op 43, `I00847f99` the quarter
routine, `I022a732b` computer building. Station record fields: `$F46A` class, `$F46B`
complete, `$F46C` start quarter, `$F46D` owner, `$F46E` quarters to arrival,
`$F46F` world (planet index, 2 = Earth), `$F470` body of that world (Earth: 0 Low Earth,
1 Lagrange 1, 2 Lagrange 2, 3 The Moon); fuel `$F28E`.

## 1. Summary

* **A new station is always created in Low Earth.** Op 40 (`$D2E0`) writes `$F46F` = 2 and
  never writes `$F470`; an empty slot reads all zero, so a new station is world 2, body 0.
  The only code that later changes `$F46F/$F470` is the class choice (op 35, table `$AE16`)
  and the flight/move op `4A` (`$E62D`), reached from the Tools-menu item "Planet" (op 43
  then the world picker, op 36). The computer builder also writes 2 (`$E6A0`).
* **Class choice (op 35).** Page 1 "Modular.." holds Free Form, Class 2, one entry per set
  class bit, Cargoliner; page 2 "Advanced.." holds the ten advanced classes. Which pages
  and entries exist depends on the current class and on whether cargo has been delivered
  (R2). Choosing an advanced class sets `$F46F` = 2 and `$F470` from `$AE16[item]`:
  Hospital, Dry Dock, Explorer Low Earth (0); Materials Plant, Fabrication Plant, Space
  Colony Lagrange 1; Catcher Lagrange 2; Settlement, Fuel Depot, Ore Mine The Moon.
* **The player changes an advanced station's place with "Planet"** (op 43) until the first
  module is delivered (R3); after that the class and the place are fixed.
* **Delivery goes to a station of the player at the same world and body** as the station
  holding the cargo (`$E1FB-$E209`); Low Earth is not special in the test, only that new
  modular stations start there and only a station in Low Earth may place modules.
  Cargoliners (class 7) are how cargo reaches the other places (R5).
* **Cargoliner.** Offered to a modular station when a non-Inactive Propulsion Unit is on
  the grid and the player owns a completed Dry Dock. A flight costs fuel from the departure
  place (`$E056[world]`, 2 from any non-zero body), takes `|orbit(dest) - orbit(origin)|`
  quarters (1 inside one world), and is counted down at each quarter; the cargo stays on the
  grid until the player delivers it. Refuel to 20 at each quarter while the Cargoliner's
  place is Low Earth or a completed own Fuel Depot's place (R8). No automatic change of
  class on arrival.

## 2. Answers

| id | question | answer | confidence | evidence |
| --- | --- | --- | --- | --- |
| S1 | What does op 40 `$D29C-$D2E5` write to `$F46F`, `$F470`? Any other path that opens a station elsewhere? | Writes `$F46F` = 2 at `$D2E0` (and `$F46D` = player, `$F46C` = quarter, name, `$F28E` = 20, `$920C[player]` -1); it never writes `$F470`, `$F46A`, `$F46B` or `$F46E`, which come from the empty record (all zero), so a new station is class 0, world 2, body 0 (Low Earth). A byte scan of all 37,729 `.ram` images for stores to `$F46F`/`$F470` finds only op 35 (`$B002`, `$B007`), op 40 (`$D2E0`), op `4A` (`$E662`, `$E667`) and the computer builder (`$E6A0`, `$F46F` = 2 only). No path creates a station anywhere but Low Earth; a station can be moved afterwards (S2, S7). Afterwards op 40 opens 41 + 45 (module 9 selected, rotation 0) if `$F46A` != 7, `$F46F` = 2, `$F470` = 0 and `$F46B` = 0, else 41 + 42 (`$D2FB-$D329`). | observed | `view.py dis --image $IMGDIR/I105bc615 --bank 1 --from D29C --to D2E5`; `view.py dis --image $IMGDIR/I105bc615 --bank 1 --from D2FB --to D329`; `view.py hex --image $IMGDIR/I00040196 --range 7C00-7C13` (empty slot, all zero); `view.py hex --image $IMGDIR/I001b7764 --range 7C00-7C13` (new record: class 0, `$7C0C` = 1, `$7C0F` = 2, `$7C10` = 0); `view.py dis --image $IMGDIR/I022a732b --from E699 --to E6A0` |
| S2 | Op 35: items of both pages, conditions, class codes through `$9220`, what `$AFFF` writes, `$AE16` values. | See R2 and the item table in section 3. `$AFFF-$B007`: with item X (the index of the chosen entry, not the class code), `$F46A` = `$9220[X]`; if the class is < `$20` and not 7 then `$F470` = `$AE16[X]` and `$F46F` = 2; classes >= `$20` and 7 leave the place alone; then op 41 and the screen in `$60` (42) run. `$AE16` is the same in all 37,721 images that hold the handler (items 0-9: 0; `$0A` 3; `$0B` 2; `$0C` 1; `$0D` 1; `$0E` 1; `$0F` 0; `$13` 3; `$14` 3). The Cargoliner needs `$921E` (non-Inactive Propulsion Units, set by the grid draw `$D71C-$D724`) and `$AE2B` (completed Dry Docks of the player, `$B01A`) both non-zero. Class codes: items 0-7 = 00 20 21 22 24 28 30 07; items 8-`$0F` = 08-0F; items `$13`, `$14` = 13, 14; items `$10-$12` (20 40 80) are never listed. | inferred | `view.py dis --image $IMGDIR/I058d89f9 --from AE30 --to B017`; `view.py hex --image $IMGDIR/I058d89f9 --range AE06-AE2D`; `view.py hex --image $IMGDIR/I058d89f9 --range 9220-9234`; `view.py dis --image $IMGDIR/I0039ceb5 --bank 1 --from D69B --to D736`; `view.py dis --image $IMGDIR/I058d89f9 --from B01A --to B056` |
| S3 | Does an advanced station get a destination chosen by the player? Which `$60`? Where do settlement classes go? | Yes, through the Tools-menu item "Planet" (list 0 item `$3C`, op 43): op 43 copies `$F46F/$F470` into `$09/$0A`, sets `$60` = `$43` and opens op 36 (world picker). In op 36 slot 9 steps the world, slot 7 picks body 0, slot 8 cell c picks body c+1; with `$60` = `$43` the selection runs op `4A` with the quarters as argument, then op 31. "Planet" is offered for an advanced station (class 8-`$1F`, not 7) that is incomplete and has delivered nothing (`$F290-$F293` all 0), at any place; with Place Mod added when the station is in Low Earth. For a Cargoliner or a complete Explorer it is offered when `$F46E` = 0. Settlement, Fuel Depot and Ore Mine start on The Moon (world 2, body 3); other advanced classes start in Earth orbit (S2). Op 4A sets `$F46F/$F470` only (no fuel, no `$F46E`) for these classes. | inferred | `view.py dis --image $IMGDIR/I001654da --from AAAF --to ABBD`; `view.py hex --image $IMGDIR/I001654da --range ABCF-ABFB`; `view.py dis --image $IMGDIR/I001654da --from ABFF --to AC48`; `view.py dis --image $IMGDIR/I1a93baf4 --bank 1 --from DF35 --to DF49`; `view.py dis --image $IMGDIR/Icf9ed653 --from B14E --to B1B4`; `view.py dis --image $IMGDIR/I09e8d57b --from E62D --to E68C` |
| S4 | When is a class change refused? | Nothing is refused with a message; the choice is not offered, and op 42 hides the New Class button once cargo is delivered (S10). (a) Advanced class (8-`$1F`, not 7) with any cargo delivered (`$F290-$F293` sum > 0, true for every complete station): the list has only the station's own class, so it cannot change (`$AF04-$AF12`). (b) Advanced class with nothing delivered: page 1 = Free Form, page 2 = all ten advanced classes (Jupiter Explorer removed unless `$AE2B` != 0, `$AF22-$AF2C`); the choice also resets the place from `$AE16`. (c) Free Form: page 1 = Free Form, page 2 = the advanced classes (as b). (d) Modular class (>= `$20`): Class 2, one entry per set bit, Cargoliner if allowed; no advanced page; a modular choice other than Cargoliner is overwritten by the class recompute at the next op 41 draw (`$D6CA`), unless the grid is empty. (e) Cargoliner (7): Class 2 if `$F46E` = 0, Cargoliner if allowed; in flight only the Cargoliner entry. | inferred | `view.py dis --image $IMGDIR/I058d89f9 --from AE41 --to AF34`; `view.py dis --image $IMGDIR/I058d89f9 --from AF41 --to AFE0`; `view.py dis --image $IMGDIR/I001654da --from AB2C --to AB88`; `view.py dis --image $IMGDIR/I0039ceb5 --bank 1 --from D69B --to D736` |
| S5 | Delivery target and place (R7, HC28): location test `$E1FB-$E209`. Is Low Earth special? | Op 49 with a cell (`49 01 cell`, from op 47 "Deliver", key G = all of the type): `$E068/$E06A` = `$F46F/$F470` of the station holding the cargo (`$E18F-$E198`); the loop over the 32 stations of the player (from `$E050[player]`) accepts a station whose class matches the module (`$E020[module]`: 27 Hospital 08, 28 Dry Dock 09, 29-32 `$14`, 33-37 0B-0F; `$14` accepts class `$14`, `$13` for modules 29-31, `$0A` for 29-30), `$F46B` = 0 and `$F46F/$F470` equal to `$E068/$E06A` (`$E1FB-$E209`); a station whose counter is full (`$E290` carry clear) passes the cargo to the next match; nothing delivered gives message 5; the module cells are then erased (`$E244-$E28D`). Low Earth is not special in the test; it is special because only a modular station in Low Earth gets Place Mod (S3 menu A=8) and because new stations and advanced stations default there. Direct form `49 00 00` (from op 45 at an advanced station, `$D014` = 1): buys the module for the station you are in, no place test; op 45 shows "Bad Cargo for <class>" when `$D020[module]` != `$F46A`. | inferred | `view.py dis --image $IMGDIR/Ic15f17bb --from E10F --to E34C`; `view.py hex --image $IMGDIR/Ic15f17bb --region hi --range 020-053`; `view.py hex --image $IMGDIR/I0039ceb5 --region lc1 --range 020-047`; `view.py dis --image $IMGDIR/I0039ceb5 --bank 1 --from D5D7 --to D633` |
| S6 | Cargoliner offer condition and what choosing it writes (HC20). | Offered by op 35 to a station of class >= `$20` or 7 when `$921E` != 0 (at least one non-Inactive Propulsion Unit on the grid at the last op 41 draw) and `$AE2B` != 0 (the player owns a completed Dry Dock in any place). No docking-port test exists. Choosing writes `$F46A` = 7 and nothing else (no place, fuel or `$F46E` change; the grid and cargo stay); the class is then skipped by the class recompute (`$D6C6`). | inferred | `view.py dis --image $IMGDIR/I058d89f9 --from AEED --to AF01`; `view.py dis --image $IMGDIR/I058d89f9 --from AFE8 --to B00A`; `view.py dis --image $IMGDIR/I0039ceb5 --bank 1 --from D6BE --to D6CC` |
| S7 | Cargoliner flight: item or op, destination, fuel cost, gravity well, `$E62D`, flight time, `$F46E`. | Start: Tools-menu "Planet" (op 43), only when `$F46A` = 7 and `$F46E` = 0 (S3). Destination: world picker op 36 (`$60` = `$43`): any of the 9 worlds (slot 9 steps), body 0 (slot 7) or a body of that world (slot 8). Op `4A` (`$E62D`, argument = quarters `$B059`): for class 7 cost `$E054` = `$E056[$F46F]` (by world 0-8: 5 10 10 5 15 15 10 10 5) or 2 when `$F470` != 0, both from the departure place; if `$F28E` - cost < 0, or the ROM-id check `$E6B8` fails, it shows "Trapped in / Gravity Well" with three tones and changes nothing; else `$F28E` -= cost, `$F46F/$F470` = destination (`$09/$0A`), `$F46E` = quarters. Quarters: `$B059` = |orbit(dest world) - orbit(origin world)| from byte `$13` of the world records (Mercury 0, Venus 2, Earth 5, Mars 9, Jupiter 11, Saturn 13, Uranus 15, Neptune 17, Pluto 21); 0 becomes 1 when the bodies differ, stays 0 for the same body (the fuel is still paid). A complete Jupiter Explorer uses the same op without fuel: `$F46E` = quarters, halved (rounded down) unless it is 1. | inferred | `view.py dis --image $IMGDIR/I09e8d57b --from E62D --to E6B7`; `view.py hex --image $IMGDIR/I09e8d57b --region hi --range 056-05E`; `view.py dis --image $IMGDIR/Icf9ed653 --from B063 --to B1B3`; `records.py show --at d2:00:02:00 --kb $KB --stride 256 --count 18 d1=$E/d1_boot.dsk d2=$E/d2_archive.dsk d3=$E/d3_mission.dsk` (byte `$13` of the even records; `$E` = `EOS_DISK_DIR`) |
| S8 | Arrival and return (HC33-HC35): quarter code, cargo, Class 2 at Earth? | Quarter step 3 (`$E3D8-$E3EF`): for every station of class 1-`$1F` of the player with `$F46E` != 0 and (class AND 7) = 7 (Cargoliner and Jupiter Explorer) `$F46E` is decremented by 1; at 0 it has arrived. Nothing else happens at arrival: the cargo modules stay on the grid and are delivered by the player (S5); the class stays 7. While `$F46E` != 0 the Tools menu offers only "Class" (no Planet), op 35 offers only the Cargoliner entry, and grid cells cannot be selected (`$D737` returns carry clear), so nothing can be changed or delivered. Becoming modular again is the player's choice, New Class then Class 2, available when `$F46E` = 0 at any place (not only Earth); Place Mod and Life/Pwr then need Low Earth. | inferred | `view.py dis --image $IMGDIR/I00847f99 --from E3BF --to E44A`; `view.py dis --image $IMGDIR/I058d89f9 --from AEA3 --to AEED`; `view.py dis --image $IMGDIR/I001654da --from AB43 --to AB55`; `view.py dis --image $IMGDIR/I0039ceb5 --bank 1 --from D737 --to D75B` |
| S9 | Refuelling (HC31, HC32; turn step 3). | New station `$F28E` = 20 (`$D2E3`). At each quarter (step 3, `$E3F2-$E40D`) for a Cargoliner: `$E28C` stores the record and then `$E290-$E2E1` sets `$F28E` = 20 when the player owns a completed Fuel Depot (class `$13`, `$F46B` != 0) whose `$F46F/$F470` equal the Cargoliner's; then `$F28E` = 20 when its `$F46F/$F470` = 2/0 (Low Earth). The test is on the place fields, which hold the destination as soon as a flight starts, so a Cargoliner heading for Earth or for a depot is refuelled at the next quarter, before it arrives. No refuel for other classes. | inferred | `view.py dis --image $IMGDIR/I00847f99 --from E3F2 --to E40D`; `view.py dis --image $IMGDIR/I00847f99 --from E28C --to E2E1`; `view.py dis --image $IMGDIR/I105bc615 --bank 1 --from D2E3 --to D2E5` |
| S10 | What op 42 shows for each class (progress line fields). | After the header (name, class icon, size line, start quarter, crew lines, place or arrival lines `$E3FD-$E43B`), by class (`$E43F-$E5AC`): class 0 and class >= `$20`: no progress line; class 7: fuel line (`$F28E`, list 2 item `$0C`, `$E07C` = 20, item `$16`; cost `$E054`, item `$17`) or "Trapped in / Gravity Well" (items `$18`, `$19`) when `$F28E` - cost < 0 or the id check fails; advanced and complete: item `$15`, then Ore Mine item `$14` + ore `$F28F` (item `$12`), Catcher/Materials/Fabrication item `$13` + `$F28F` (item `$12`); advanced and incomplete: Ore Mine, Fuel Depot, Settlement fall through in that order and show MDrvr `$F293` / 16 (item `$11`), Mine `$F292` / 8 (`$10`), Power `$F291` / 8 (`$0F`), Life `$F290` / 4 (`$0E`) (Ore Mine 4 lines, Fuel Depot 3, Settlement 2); every other advanced class shows `$F290` / `$E09A[class]` (Hospital 12, Dry Dock 20, Catcher 8, Materials Plant 32, Fabrication Plant 40, Space Colony 100, Explorer 15) with item `$0D` (Cargo); Space Colony adds `$F28F` / 40 (item `$12`). Last, the buttons (`$E5AD-$E5FD`): "Tools Menu" always; "New Class" only when the cargo total `$F290-$F293` is 0 (cell 0 + `$E616` runs op 35 or op 31), so a station with delivered cargo cannot open the class list from op 42. | inferred | `view.py dis --image $IMGDIR/I09e8d57b --from E43F --to E5FD`; `view.py dis --image $IMGDIR/I09e8d57b --from E617 --to E62C`; `view.py hex --image $IMGDIR/I09e8d57b --region hi --range 070-0AF`; `view.py hex --image $IMGDIR/I09e8d57b --region hi --range 056-05E` |

## 3. Rules

Item numbers of op 35 (list 1 text, `$9220` class code, `$AE16` place byte): page 1 (`ADD4`):
0 Free Form (00, 0), 1 Class 2 (20), 2 Sci Lab (21), 3 Com Base (22), 4 Life Sci (24),
5 TransBase (28), 6 ConstBase (30), 7 Cargoliner (07). Page 2 (`ADE4`, in this order):
8 Sp Hsptal (08, 0), 9 Dry Dock (09, 0), `$0A` Settlmnt (0A, 3), `$13` Fuel Depot (13, 3),
`$14` Ore Mine (14, 3), `$0B` Catcher (0B, 2), `$0C` Mat Plant (0C, 1), `$0D` Fab Plant
(0D, 1), `$0E` Sp Colony (0E, 1), `$0F` Explorer (0F, 0). Place bytes: 0 Low Earth,
1 Lagrange 1, 2 Lagrange 2, 3 The Moon (world records of `d2` at `+$36+10(body+1)`; the
module texts say Catcher at Lagrange 2, Materials Plant, Fabrication Plant and Space
Colony at Lagrange 1).

Tools-menu station rows (op 31 slot 9, `$AB2C-$AB88`; first cell = Class, op 42): A
= Class only; B = Class + Planet (op 43); C = Class + Place Mod (op 45) + Life/Pwr (op 44);
D = Class + Place Mod + Planet; E = Class + Place Mod. Class 0 or >= `$20`: C when the
place is Low Earth (`$F46F` = 2 and `$F470` = 0), else A. Class 7, or `$0F` complete:
B when `$F46E` = 0, else A. Other classes 1-`$1F`: A when complete; incomplete in Low
Earth: D when nothing is delivered (`$F290-$F293` sum 0), else E; incomplete elsewhere:
B when nothing is delivered, else A.

**R1 New station place (command `NewStation`, settles S1).** Creating a station in op 40
sets owner = player, name "E <player><nn>", start quarter = quarter, `$F46F` = 2,
`$F470` = 0, class 0, `$F46B` = 0, `$F46E` = 0, fuel 20, `$920C[player]` -1. The place is
always Low Earth; there is no choice of place at creation. Refusals of the original are
as in `construction.md` R1 ("Pay loan and have 250$ for new station" when cash minus 250.0
is negative or a loan byte is set; "You need more TransBases for new stations" when
`$920C[player]` = 0), shown as text in the slot list and the New card is not selectable.
After creation the port opens the grid with Place Mod (module 9 selected) as the original
does when `$F46A` != 7 and the station is incomplete in Low Earth.

**R2 Choose class (command `ChooseClass`, S2, S4, S6).** Entries offered, by current class
`c` (`$08` = `$F46A`): `c` = 0: page 1 Free Form; page 2 the ten advanced classes, Jupiter
Explorer only if the player has a completed Dry Dock (`$AE2B`). `c` in 8-`$1F` (not 7):
nothing delivered (`$F290-$F293` sum 0): as `c` = 0; otherwise only `c` itself. `c` = 7:
Class 2 when `$F46E` = 0; Cargoliner when allowed (below). `c` >= `$20`: Class 2, one entry
per set class bit, Cargoliner when allowed. Cargoliner allowed: Propulsion Unit count
`$921E` != 0 and `$AE2B` != 0. Effects: `$F46A` = class code; for a class below `$20` that is
not 7 (Free Form and the advanced classes) `$F46F` = 2 and `$F470` = `$AE16[item]`
(table above); then the grid is redrawn (class recompute, R9) and the class info shows.
Refusals: none; an unavailable choice is simply not listed (no message), and op 42 shows
New Class only while the cargo total is 0 (S10). Choosing the
current class changes nothing. In the original the modular choices are overwritten by the
recompute. The port offers no modular class: it recomputes Class 2 and the bit classes at
once (see C6 in `construction.md`), and only the Cargoliner is a choice there. Its New Station
command also takes a class, 0 (Free Form) or an advanced one, with any place that exists, which is
the same as New Station, New Class and Planet in the original.

**R3 Advanced station destination (command `ChooseClass` follow-up / new command `Move`
if the port keeps it; S3).** Item "Planet" opens the world picker; the pick sets `$F46F`
= world, `$F470` = body (0 = the world itself, c+1 for body cell c). Offered only per the row
table: incomplete advanced station with nothing delivered, at any place. After the first
delivery (and when complete) the item is gone and the class list shows only the current
class (R2): destination and class are fixed (settles HC29). No fuel or travel time for
advanced stations: the place changes at once.

**R4 Settlement and other class places (HC30).** The class table `$AE16` gives the first
place (R2). Settlement, Fuel Depot and Ore Mine start on The Moon; Catcher at Lagrange 2;
Materials Plant, Fabrication Plant, Space Colony at Lagrange 1; Hospital, Dry Dock,
Explorer in Low Earth. R3 moves them before delivery.

**R5 Deliver (command `Deliver`, S5; also `construction.md` R7).** Two forms of op 49.
(a) From a grid cell (`49 01 cell`, from op 47 "Deliver"; key G delivers every cell of the
type, count `$E070`): nothing is paid (the module was bought when it was placed). Search the
player's 32 stations in slot order for: a class that accepts the module (`$E020[module]`
through `$E1CA-$E1F4`), `$F46B` = 0, and the same world and body (`$F46F/$F470`) as the
station holding the cargo. Each delivery increments that station's counter (`$E290`, cap =
module `cargo_needed`) and completes it as in `construction.md` R7; a full counter passes
the cargo to the next match. Refusal when nothing was delivered: message 5 "station not
found in orbit" (`$E23F`). On success the delivered cells are erased from the grid. In
flight (`$F46E` != 0) no cell can be selected, so this form is not available.
(b) Direct form (`49 00 00`, from op 45 at an advanced station, `$D014` = 1): the module is
bought for the station you are in (cash or ready stock as `construction.md` R2; message 12
"To buy, you need <price> COH <cash>" when short) and counted by `$E290` for that station;
message 4 "stations all built in this orbit" when that station is complete or its counter is
full. Op 45 shows "Bad Cargo for <class>" and offers no buy when `$D020[module]` != `$F46A`.
Neither form tests Low Earth, only equality of place (settles HC28).

**R6 Cargoliner choice (command `ChooseClass`, item 7; HC20, S6).** See R2: `$921E` != 0 and
a completed Dry Dock owned by the player. Writes class 7 only. Not offered to an advanced
station or to Free Form. The manual's "open docking ports" has no counterpart in code.

**R7 Launch Cargoliner (command `LaunchCargoliner`, S7).** Allowed only for class 7 with
`$F46E` = 0 (the original hides "Planet" otherwise). Choose world and body as R3. Fuel cost
`c` = `$E056[$F46F]` (Mercury 5, Venus 10, Earth 10, Mars 5, Jupiter 15, Saturn 15,
Uranus 10, Neptune 10, Pluto 5) read at the departure place, or 2 if `$F470` != 0. Refusal:
`$F28E` < `c`: "Trapped in" / "Gravity Well", state unchanged. Otherwise `$F28E` -= `c`,
`$F46F/$F470` = destination, `$F46E` = |orbit(dest world) - orbit(origin world)|, replaced
by 1 if that is 0 and the body differs (0 if the same place; the fuel is still paid). The
ROM-id check `$E6B8` against `$9219` is not a game rule and is not ported (it always
passes). Complete Jupiter Explorer: same op without fuel, `$F46E` halved (rounded down)
unless 1; no refusal.

**R8 Quarter: arrival and refuel (quarter step 3, S8, S9).** For each station of class
1-`$1F` of each player: if `$F46E` != 0 and (class AND 7) = 7 then `$F46E` -= 1. For a
Cargoliner (7): fuel `$F28E` = 20 if the player owns a completed Fuel Depot with the same
`$F46F/$F470`; fuel = 20 if `$F46F/$F470` = 2/0. Arrival changes nothing else. These tests
use the place fields, which hold the destination during a flight (so refuelling can happen
before arrival).

**R9 Class recompute (cross-reference).** Op 41 draw of a non-advanced station recomputes
`$F46A` as in `construction.md` R5 except for class 7 and an empty grid; it also sets
`$921E` = count of non-Inactive Propulsion Units.

**R10 Tools menu availability (S3, S4).** The row table above is the original's list of
station items. The port derives "Planet" (R3, R7) and Place Mod/Life-Pwr from it.

## 4. Manual rows

Copy into `manual-rules.md` (`status`, evidence in the form of its evidence column):

* HC20 | confirmed (Propulsion Unit and completed Dry Dock; no docking-port test exists) | `view.py dis --image $IMGDIR/I058d89f9 --from AEED --to AEF9`, `--from B01A --to B056`
* HC26 | confirmed for the Dry Dock (Explorer entry needs `$AE2B` != 0); the Earth-orbit requirement is only the default place (`$AE16[0F]` = 0), Planet can move it before delivery | `view.py dis --image $IMGDIR/I058d89f9 --from AF22 --to AF2C`
* HC28 | confirmed (delivery needs the same world and body; Low Earth is not tested in the code) | `view.py dis --image $IMGDIR/Ic15f17bb --from E18F --to E209`
* HC29 | confirmed (class list and Planet item vanish once `$F290-$F293` sum > 0) | `view.py dis --image $IMGDIR/I058d89f9 --from AF04 --to AF12`, `view.py dis --image $IMGDIR/I001654da --from AB57 --to AB88`
* HC30 | confirmed (place by class from `$AE16`: Settlement, Fuel Depot, Ore Mine on The Moon; others in orbit) | `view.py hex --image $IMGDIR/I058d89f9 --range AE16-AE2D`
* HC31 | confirmed with other numbers (20 at creation and at each quarter in Low Earth or at an own Fuel Depot; cost 5/10/10/5/15/15/10/10/5 by departure world, 2 from any body but 0) | `view.py dis --image $IMGDIR/I09e8d57b --from E62D --to E65D`, `view.py hex --image $IMGDIR/I09e8d57b --region hi --range 056-05E`
* HC32 | confirmed (a completed own Fuel Depot at the Cargoliner's place refuels it at the quarter) | `view.py dis --image $IMGDIR/I00847f99 --from E28C --to E2E1`
* HC33 | confirmed (Planet item and Class 2 are not offered while `$F46E` != 0) | `view.py dis --image $IMGDIR/I001654da --from AB50 --to AB55`
* HC34 | confirmed in effect (cargo goes to a matching own station at the same place when the player delivers; nothing happens at arrival; G = all of the type) | `view.py dis --image $IMGDIR/Ic15f17bb --from E1A3 --to E22C`
* HC35 | confirmed as a player choice (New Class, Class 2 when `$F46E` = 0, at any place; no automatic change) | `view.py dis --image $IMGDIR/I058d89f9 --from AEA3 --to AEBC`
* HA23 | confirmed for speed (quarters halved), no fuel and the Dry Dock; the Com Base part was not read | `view.py dis --image $IMGDIR/I09e8d57b --from E671 --to E687`

## 5. Open

* Op 4C (`$D358`, picture of an advanced station, `d3` track `$1F` `$E140`) is read (section 6).
  `$08` (the copy of `$F46A` that op 35 reads) is refreshed at `$D71C` by the modular grid
  draw; op 4C reads `$F46A` and does not write `$08`, so what refreshes it for advanced
  stations is not known; the note takes `$08` = `$F46A`.
* Texts of list 2 for the op 42 lines (`$0C`-`$19`) are matched to `strings.tsv` rows
  (`d1:0A:0D:46`, `d1:0A:0F:86`) only by order and the two rows do not agree on item
  numbers (the second is `refuted`); the observed scenes show no Cargoliner or advanced
  station. A run that opens op 42 on each class gives the texts and positions.
* Orbit numbers (`+$13` of the world records) were read from the `d2` mission file
  record 0; other mission files may carry other values.
* Whether a freshly created slot is always zero (the snapshot `I00040196` shows zeros;
  `d3` track 4 sectors 0-5 are zero on disk) was read, not checked after loading a
  mission with stations.
* HC19 (TransBase per quarter), HC22-HC25 and HC36 are not touched here.

## 6. The pictures (op 4C)

Op 41 (`$D349-$D35A`, image `I0039ceb5` bank 1) draws no construction grid for a class 8-`$1F`:
it sets `$D014` = 1 and runs op 4C. That op (`$E100-$E1DB`, image `I0a3158e5`) branches on
`$F46A` - 8 to one op list per class. Each list reads a bitmap with op 0F (track, sector, 1,
count, page `$E4`) and copies it to the hi-res screen with op 26 (x byte, y, w bytes, h rows).
All on `d3`, values in hex:

| class | track, sector | x byte, y | w bytes, h |
|---|---|---|---|
| 08 Hospital | 20, 00 | 02, 2F | 18, 69 |
| 09 Dry Dock | 20, 0A | 03, 34 | 16, 61 |
| 0A Settlement | 1F, 04 | 03, 1F | 16, 8B |
| 0B Catcher | 21, 03 | 04, 2C | 14, 71 |
| 0C Materials Plant | 21, 0C | 03, 20 | 17, 85 |
| 0D Fabrication Plant | 0E, 07 | 04, 28 | 14, 6E |
| 0E Space Colony | 22, 08 | 05, 29 | 11, 77 |
| 0F Jupiter Explorer | 1E, 06 | 03, 5A | 16, 16 |
| 13 Fuel Depot | the Settlement, then 1E, 08 | 0F, 79 | 0A, 2C |
| 14 Ore Mine | the Fuel Depot, then 1E, 0A | 03, 52 | 16, 17 |

`port/art/stations/extract_original.py` draws all ten from the disk
(`port/art/stations/original-stations.png`); each comes out whole, which confirms the table.
