# EOS: screens, slots and keys (P4 T6)

Facts come from `analysis/interp-read.probe` (the `S` select lines of the
seven recordings), a T6 probe that logs every `xx 00` screen draw, every op 09
slot setting and every op 08/0C/0D (scratch: `$WORK/t6/screens.probe`, outputs
`sc-<recording>.txt`), and a reading of the 6502 code in images `Icf9ed653`
(resident code, overlays), `I008c9dc7` (high RAM: probes, shuttles),
`I280055d8` (high RAM: trading), `I02ce945b` (high RAM: start menu, missions),
`I058d89f9` (high RAM: station class, op 42) and `I17ea75be` (the television
question). `keys.tsv` has one row per slot with the evidence.

## 1. How a screen is built

* A screen op `xx` is a 2-byte op. `xx 00` draws the screen and sets its slots
  with op 09 (`09 s x y w h dx dy grid handler`, bytecode.md 4). `xx 01` (run
  by op 08 as `BRK <handler> 01 FF` on Return/G) acts on slot `$66` and cell
  `$67`. The cell number is `column << 4 | row`.
* Several screens share a handler: the slot's handler byte names the op, so
  the same screen op can own slots of another screen (the top bar slots 0-2
  have handlers 31, 33, 34 and stay on while any screen is shown).
* The select code usually **patches an op byte** of a following `BRK` list
  from a table indexed by the cell (31 slot 8 uses `$ABCF`, 33 adds `$69`, 34
  uses `$AD96`, 37 patches `$60`); that is how a cell chooses a screen.
* `$60` is the "current screen" op. Screens 37 (module list) and 45 return to
  `$60`.
* Op 39 `n` draws the top bar (`39 01` bar and slots 0-2, `39 00` clears it).
* The overlay table of overlay `$0C` (ops 40-48) is at `$D080` of the first
  4 KB of an image's `.lc` file; overlay `$0D` (ops 50-5F) is the bank that is
  mapped at `$D000` in the `.ram` file. (The bytecode.md numbering of the
  banks is the other way round.) Op 42 has table entry 0 in every image: its
  code is in a high-RAM part (`I058d89f9` around `$E358-$E626`).

## 2. The screen tree

```
boot: television question (C/B, 6502 key read at $462A) 
  5B  Start A.. : New Game / Old Game
        New Game -> 5C missions: Research, Dry Dock, Shuttle!, Mars Rescue,
                    Lunar Base, Space Colony, Search Life (+ Make M-Disk)
                    -> loads the mission -> 39 (top bar) -> 3A  Players
  top bar (39): slot 0 Tools -> 31, slot 1 Goodies -> 33, slot 2 View -> 34
  3A  Players (4 players, "It is now <quarter>")
        player cell -> 3B  Player Type? (New Player / Computer) -> 3A
        Next Quarter -> quarter end (5E x4, 30, 61/69 02) -> 3A
  31  Tools Menu: Players, Stations, Commerce, Research, Probes, (Shuttles)
        Players   -> 3A
        Stations  -> 40  What Space Station? (cell = station; empty slot buys a license)
                       -> 41 station grid (12x12) + 42 or 45
        Commerce  -> 37 pick a module -> 50  Charging (Chrg Up / Chrg Dn)
        Research  -> 37 pick a module -> 52  Research Goal (Enhncmnts / Breakthrus)
        Probes    -> 64  Probes (launch, list forward/backward) -> 36 pick a world
        Shuttles  -> 65  Shuttle Mission -> 66  Load Module
        slot 9 (station detail): Class -> 41+42, Place Mod -> 41+45, Life/Pwr -> 41+44
  33  Goodies: EOS Bank 56, Trade Mods 6A, Trade Tech 6B, Trade Cash 6C,
        toggles Shuttles / Sponsors / Ads / Sound, Save Game 5D, Station Up/Down/Left/Right 6D
        56  EOS Bank: Deposit, Withdrawal, Pay Loan, Make Loan (Up/Dn/Ok..), Leave Bank -> 31
        6B  Trade Tech: Up/Down, Trade Now -> 6E Trade With.. ; Leave Trading -> 37/50
  34  View: Mission Goal 6F, Class Lib 70, Orbit Lib 71, Module Lib 72,
        Activity Lib 73, EOS News 69, Who Winning 61, Stn Summary 76,
        Mod Summary 77, Inc Summary 57   (never selected in the recordings)
  35  Select A New Module / Class (Modular.. / Advanced.. pages; class list) -> 41 + 42
  37  module list (More.. / Tools Menu 31 / Activities..) -> op $60
  41  station grid cell -> 47 module "Use for" or 48 "Did not place module"
  42  class info: New Class -> 35 ; Tools Menu -> 31
  44  Life / Galley summary: Ok.. -> 45
  45  Place: Place... / Rotate It / New Module (37) / Tools Menu (31)
  47  Use for: Research / Commerce / Inactive / Support, Deliver -> 41+45 or 48
  48  message (Did not place module...): Ok.. -> 41 + 45
```

## 3. Not understood or not read

* Which grid square of 41 gives 47 and which 48 (the selection of the cells
  of 41, code `$D4xx-$D5xx`, was only skimmed).
* The `xx 01` code of 47 cells 1 and 2, 52, 61, 36, 38, 6A, 6C, 6D and the
  View ops (69, 6F-73, 76, 77, 57): their slots and text were read, the select
  code was not, or the screens were not selected in any recording.
* Op 42's `xx 01` (read from the probe only), 56 slot 8 cells 0-2, 5C slot 8.
* Op 34's draw was never seen; its row is from code only.
* `G` as an alternate select key does something different from Return in ops
  47 (`$DCA4`, loops over `$F2A0`) and in a part of the high-RAM code
  (`$E1A3`, image `I058d89f9`); the recordings never press `G`, so the
  meaning (apply to every module of the kind) is a hypothesis.

## 4. 6502 tests of `$03`

(Every `LDA $03` in the images, found by scanning bytes; each site read.)

| Address | Image | What |
| --- | --- | --- |
| `$97C3`, `$98C5` | resident | op 08: `$03` against the key table / `$80` (no key) |
| `$D5A4` | overlay `$0D`, op 50 | `$82` or `G`: step 10, else 1 |
| `$DC35` | overlay `$0D`, op 56 | `$82` or `G`: step 100, else 1 |
| `$E4DC` | `I280055d8`, trade cash | `$82` or `G`: step 100, else 1 |
| `$DCA4` | overlay `$0C`, op 47 | `G`: loop over `$F2A0` |
| `$E1A3` | `I058d89f9` | `G`: count modules of kind `$0B` |
| `$462A` (via `LDA $C000` at `$4677`) | `I17ea75be` | the television question: not `$03`, the key is in A |
| `$47C3`, `$48C5`, `$85A4`, `$8C35`, `$5CA4` | boot/staging copies | the same code before it is moved |
| `$AC3F` | `I0bd3b087` (boot, frame 225) | `$03 - $04 < $22`: not read |

The television question is **not** in `$4200-$43FF`: the list that draws it
is at `$4230-$4258`, then `JMP $4652` (a wait loop that reads `$C000`;
`BMI $462A`). `$462A`: `BIT $C010`; `$C3`/`$E3` (C, c) go to `$464B`; `$C2`/`$E2`
(B, b) first copy 9 bytes `$9210`-`$9218` to `$9200`-`$9208`; any other key
goes back to `$4677`. Probe `tv.probe` on `eos` and `eos_menu_2` (key `C`):
`$464B` reached, `$4640` never. The B path is read from the code only.

## 5. Screen ops for `ops.tsv` (T8)

`class` is `menu` for the interactive screens, `draw` otherwise.

| Op | Name | Class | Confidence | Evidence |
| --- | --- | --- | --- | --- |
| 31 | screen_tools | menu | observed | S lines (31 slots 0, 7, 8, 9), `AA2C`, text "Tools Menu" |
| 33 | screen_goodies | menu | observed | S lines, `AC4A`, items EOS Bank..Station Right |
| 34 | screen_view | menu | inferred | code `AD58`, slot 9 with 10 items; not selected |
| 35 | screen_new_module | menu | observed | S lines, `AE30`, "Modular.."/"Advanced.." |
| 36 | screen_pick_world | menu | hypothesis | code `B057`, text "Earth"/"New Planet"; run by 64 after Launch Probe |
| 37 | screen_module_list | menu | observed | S lines, `B22C`, "More.."/"Tools Menu" |
| 38 | screen_modules_activities | menu | hypothesis | code `B3F1`, "Modules.."/"Advertise.."; reached from 37 cell 1 of slot 9 |
| 39 | menu_bar | draw | inferred | already in ops.tsv |
| 3A | screen_players | menu | observed | S lines, `B5B3`, "Players", "Next Quarter" |
| 3B | screen_player_type | menu | observed | S lines, `B6B3`, "Player Type?" |
| 40 | screen_stations | menu | observed | S lines, `D100`, "What Space Station?" |
| 41 | screen_station_grid | menu | observed | S lines (slot 10, 12x12), `D338` |
| 42 | screen_class_info | menu | observed | S lines; code in a high-RAM part (`I058d89f9` `$E358`), table entry 0 |
| 43 | alias_36 | other | hypothesis | `DF35` is `BRK 36 00` |
| 44 | screen_life_galley | menu | observed | S line, `DF4A`, "/Living:", "/Galley:" |
| 45 | screen_place_module | menu | observed | S lines, `D7F1`, "Place...", "Rotate It" |
| 47 | screen_module_use | menu | observed | S lines, `DAB2`, "Use for:", "Deliver" |
| 48 | screen_place_failed | menu | observed | S lines, `DE8A`, "Did not place module" |
| 50 | screen_charging | menu | observed | S lines (slot 10), `D42B`, "Chrg Up", "Chrg Dn" |
| 52 | screen_research | menu | inferred | slot set at `D881`, "Research Goal:" |
| 56 | screen_eos_bank | menu | observed | S lines, `DB6E`, "EOS Bank", "Make Loan" |
| 57 | screen_income_summary | menu | inferred | `DDE7` "INCOME SUMMARY", slot `09 0A .. 57` |
| 5B | screen_start | menu | observed | already in ops.tsv |
| 5C | screen_missions | menu | observed | already in ops.tsv |
| 61 | screen_who_winning | menu | inferred | `E90B` "Leave WhoWin"; table of 34 |
| 64 | screen_probes | menu | observed | S lines, `E291`, "Launch Probe" |
| 65 | screen_shuttles | menu | observed | S lines, `E4C7`, "Shuttle Mission" |
| 66 | screen_load_module | menu | observed | S lines, `E6E4`, "Load Module" |
| 6A | screen_trade_mods | menu | hypothesis | slot `E265` handler 6A, text "Trade Now"; never drawn |
| 6B | screen_trade_tech | menu | observed | S lines, `E2D3`, "Trade Tech" |
| 6C | screen_trade_cash | menu | hypothesis | `E42F` "Trade Cash"; never selected |
| 6E | screen_trade_with | menu | observed | S lines, `E55B`, "Trade With.." |
| 6D | scroll_station | other | hypothesis | 33 cells 9-12 run `6D n`; not read |
| 5D | save_game | other | hypothesis | 33 cell 8 runs `5D 00`; not read |

## 6. Screens drawn in the recordings (P6 T3)

Source: `analysis/screens.probe` (`D OP 00` lines: the dispatcher ran screen op OP
with argument 00), appended to the `play` checkpoint probe and replayed over the
8 keyed recordings (`eos`, `eos_menu_0` ... `eos_menu_6`) with their `.pkeys`.
The `C` and `H` lines are identical to a run without `screens.probe`
(`checkpoint.py diff` of the two outputs after dropping the `D`/`S` lines: no
difference in any of the 8). 32 distinct screen ops were drawn; T11 compares
exploration with this list. Observed.

Drawn in all 8 recordings (18): `30 31 39 3A 3B 3C 3E 3F 40 41 45 55 5B 5C 60 62 64 6F`.

Drawn in some recordings (op: recordings; `m0` = `eos_menu_0`):

| Op | Recordings |
| --- | --- |
| 37 | m0 m1 m2 m3 m4 m5 m6 |
| 50 | m0 m1 m2 m3 m4 m5 m6 |
| 56 | m0 m1 m2 m3 m4 m5 m6 |
| 6B | m0 m1 m2 m3 m4 m5 m6 |
| 47 | m0 m1 m3 m4 m5 m6 |
| 48 | m0 m1 m3 m4 m5 m6 |
| 52 | m0 m1 m3 m4 m5 m6 |
| 5E | eos m0 m1 m4 m5 m6 |
| 35 | m2 |
| 42 | m2 |
| 44 | m2 |
| 65 | m2 |
| 66 | m2 |
| 6E | m2 |
