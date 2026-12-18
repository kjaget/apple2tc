# EOS: routes to the screens never drawn (P8 T7)

Rows are in `scene-paths.tsv`. Every route below was run as in the standard
run (explore.py keys, explore probe + `analysis/screens.probe`, `rerun.py`);
root `eos_menu_6` count 12 is the Players screen (3A) of mission 06. Keys are
decimal: 13 Return, 87 W (next slot), 75 K, 77 M, 74 J, 73 I, 71 G.

## 1. Keys of op 08 (`$97C3`, resident, image `Icf9ed653`)

Table `$9766` (pairs, 12 bytes: `08 4A | 0B 49 | 15 4B | 0A 4D | 0D 47 | 20 57`)
gives six actions: J/I move `$6B`/`$6A` down, K/M up, Return/G select, **space
or W go to the next slot** (table `$9788`: 7 -> 8 -> 9 -> 10 -> 0). The top-bar
slots 0, 1, 2 (handlers 31, 33, 34) are reached by W from the last content slot
and then K (`$977D`: slot 0 -> 1 -> 2). Inferred from the code, observed in the
runs. After 3B (Player Type, Return) the game shows the Tools Menu (31) with
slot 8 active; `13.13` leaves 31 on screen.

## 2. Per target

* **33 Goodies** and **34 View**: slot handlers of the top bar (op 09 slot 1 and
  2 of op 39). Route `13.13.87.75.13` (33) and `13.13.87.75.75.13` (34): W goes
  from slot 8 to slot 0, K moves to slot 1 / 2, Return runs `BRK <op> 01 FF`.
  The last screen line is `S 01 00 33` and `S 02 00 34`. Observed. (Only `S`
  lines exist for them; the cell of the slot is the whole bar button.) Earlier
  exploration drew them only as handlers; they were not missing from the
  paths, just not on a 6-key path of J/I/K/M/Return.
* **61, 69, 70, 71, 72, 73, 76, 77** (the View items): op 34 at `$AD58` draws
  slot 7 (ten cells, 1x10) and `$AD93` returns. On selection (slot 7, cell n)
  the code at `$ADA2` patches the op byte of a `BRK` list from table `$AD96`
  (`6F 70 71 72 73 69 61 76 77 57`) and runs it with argument 0; cell 0 is 6F,
  1 is 70, 2 is 71, 3 is 72, 4 is 73, 5 is 69, 6 is 61, 7 is 76, 8 is 77, 9 is
  57. Inferred from the code, observed in the runs. Route: `13.13.87.75.75.13`
  (open View, now slot 7 is active at cell 0) then M n times, then Return.
  All eight draw (`D <op> 00`): 61 n=6, 69 n=5, 70 n=1, 71 n=2, 72 n=3, 73 n=4,
  76 n=7, 77 n=8. Observed. No common blocker: the View items were never drawn
  by exploration because the route needs W (slot change) then K K (slot 2) and
  a menu walk of 6 to 14 keys beyond the Tools Menu; there is no state to
  poke. For 70-73 the last screen line is the sub-screen that the op draws
  itself (70 -> `D 35 00`, 71 -> 36, 72 -> 37, 73 -> 38), so the criterion
  "last line `D <target> 00`" holds for the target line, not the final one.
  61 is also drawn at the end of the mission (`forces.tsv`, quarter counter);
  that poke is not needed.
* **68**: op 68 is run from the code of screen 38 (resident `$B3F0`, list at
  `$B507`, `BRK 68 00`). 38 sets slot 8 with 2 rows (Tools Menu, Activities..)
  and adds a third (`Advertise..`, list item `$4D`) when `$1A` is non-zero
  (Goodies toggle "Ads") and `$60` is not `$53`; `$B4B7` is patched 1 or 2 for
  this. A selection of slot 8 with a cell of 2 or more runs 68. Route:
  `13.13.77.13.87.77.13.87.77.77.13` (31 Commerce -> 37 -> W, M, Return slot 9
  Activities.. -> 51 + 38 -> W, M, M, Return). The run shows `D 68 00` with no
  poke: `$1A` is already non-zero at that state. Observed (code inferred).
* **49** (Deliver): `BRK 49 01 xx` is in the op 47 (Use for) selection code at
  `$DC76` (image `I588159a2`, bank 1, `$DC6F`: `$D050` copied to the byte at
  `$DC78`). It runs for slot 8 of op 47, the "Deliver" button, set at `$DC4F`
  only when `$D04E` (= `$D020[module]` at `$D61E`) is non-zero and the module's
  kind `$DA8A[module]` is 0 (op 47 `$DB68`). `$D020` is non-zero for modules
  `$2B`-`$35`: cargo modules of advanced stations; the code of op 49 itself is
  the high-RAM part of d3 track `$12` (image `Ic15f17bb`, `$E10F`, text in
  `construction.md` R7). No recording runs op 49 (a probe over the 7 mission
  recordings: no `O 49` line; op 47 is drawn 72 times). I found no short
  honest route (it needs an advanced station with a cargo module placed), so
  the row is a poke route: root `eos_menu_0` count 212 (the Return that draws
  op 47 for the module in a station cell), pokes in bank 1 of `$D000`:
  `DA8E=00` (kind of module 4 becomes 0), `D024=08`, `D04E=08`; keys `13` (op
  47), `87` (W, slot 8), `13` (Return). Result: `S 08 00 47; O 49 01 3F;
  D 3F 00; D 3F 00; D 48 00; D 41 00; D 45 00`: op 49 runs, then the "Did not
  deliver" message (48). **No `D 49 00` line is possible by this route**:
  the only list that holds op 49 passes argument 01, and `screens.probe` prints
  only argument 0. Observed for the run, `hypothesis` for the cause of the
  failure (module 4 is not a cargo module). A true route would place a cargo
  module (ids `$2B`-`$35`) in an advanced station first; not tried.

The op-49 probe (scratch, not in `analysis/`) is `screens.probe` with the
`sc_draw` condition on op `$49` and any argument:

```
counter x49
probe x49d(op = peek8(peek16($E0)), a1 = peek8(peek16($E0) + 1), a2 = peek8(peek16($E0) + 2),
           ok = peek8($9337) == $20 && peek8($9338) == $7A && peek8($9339) == $93
             && peek8($933A) == $98) {
  if (ok && op == $49) { inc x49  printf("O %02X %02X %02X \n", op, a1, a2) }
}
install x49d at $9337
```

State route of 49: `explore.py root OUT r --pkeys decoded/eos/eos_menu_0.pkeys
--count 212 --max-frames 40000 ...`, `statefile.py poke --bank 1 STATE OUT
DA8E=00 D024=08 D04E=08`, `explore.py keys K --polls P --path 13.87.13`
(P = polls of the root, 417615), `a2run --restore=OUT --key-file=K
--probe=...` with the three disks.

## 3. Open

* A natural route to 49 (cargo module in an advanced station) is not found.
* Whether the `D 49 00` form (first argument 0, branch `$E11C`) is ever run:
  no list in the images has it; hypothesis: unused or patched at run time.
