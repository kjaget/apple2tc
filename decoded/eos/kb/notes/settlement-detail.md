# EOS: station records and settlement steps 3, 6, 12, 14-15 (P12 T2)

Status: P12 T2. Read from code in the overlay images and from the `d3` image; no
emulator run. `view.py` is `tools/re/view.py`; `$IMGDIR` is
`/home/ubuntu/eos/p6-work/work`; `OV` = `--image $IMGDIR/I00847f99` (op 60, d3 track
`$10`), `NAT` = `--image $IMGDIR/Icf9ed653` (resident code). `dis` rows below are
`view.py dis <image> --from A --to B [--ops $KB/ops.tsv]`. Header = kind 7 (20 bytes,
`$F460`); body = kind 8 (320 bytes, `$F280`). "m" is a module index, "p" a player.

## 1. Summary

* Header and body are separate records with separate offsets. Every one of the 128
  header slots has a body row (block `n>>3`, row `n&7`).
* Step 3 moves units Ore Mine -> Catcher -> Materials Plant -> Fabrication Plant ->
  Space Colony per player and planet (the body of the planet is not tested), then walks
  the player's 32 slots (arrival count, refuel, unit counter, colony completion).
* Step 6 covers m = 9..27. `charge_prev` is written only for the players who take part.
* Step 12 charges and refunds module by module, m = 39..0, and tests the sign of cash
  once, after the loop.
* Step 15 first zeroes every player's ready stock (`$F0C8`), so unused ready modules are
  lost at each quarter.
* Nothing else runs between the steps of op 60. No paging effect on the settlement was
  found.

## 2. Answers

| Q | answer | confidence | evidence |
| --- | --- | --- | --- |
| D1 | Field tables in 3.1. Body `+$0E` fuel, `+$0F` units, `+$10-$13` delivery counters and `+$00` (cargo x crew) are confirmed. (a) No slot has a header without a body: the row is preallocated; an unused or planned station's body is zero except a grid of `$64` (125 of the 128 rows on the mission disk image). (b) No paging quirk affects the settlement. | static | `view.py dis OV --from E2E2 --to E464 --ops $KB/ops.tsv`; `view.py dis NAT --from 9C03 --to 9C2F --ops $KB/ops.tsv`; `view.py dis NAT --from 9CD4 --to 9F17`; bytes of `d3_mission.dsk` at sector `70+10b`, `+320(n&7)`, `b` = 0-15 |
| D2 | Rules 3.2. | static | `view.py dis OV --from E234 --to E464 --ops $KB/ops.tsv` |
| D3 | m = 9..27. Rules 3.3. | static | `view.py dis OV --from E679 --to E793 --ops $KB/ops.tsv`; `view.py dis OV --from EFEB --to EFF9` |
| D4 | Refund inside the loop, per m; charge uses `+$20`, refund `+$24`; one sign test after the loop. Rules 3.4. Op 59 is at `$DA2D` (bank 2); `$DB52` only loads module m. | static | `view.py dis OV --from ED46 --to EDE6 --ops $KB/ops.tsv`; `view.py dis --image $IMGDIR/I042f48a2 --bank 2 --from DA2D --to DA71 --ops $KB/ops.tsv`, `--from DB52 --to DB6C`, `--from D75B --to D798` |
| D5 | Rules 3.5. "`+$C8` counts = 0" clears the ready stock `$F0C8-$F117` of all four players. Records are delivered from the head of a list sorted by launch quarter and removed by moving the rest up. | static | `view.py dis OV --from EE7A --to EF45 --ops $KB/ops.tsv`; `view.py dis NAT --from 9DB8 --to 9DC5`; `view.py dis --image $IMGDIR/I0180e2c3 --from E895 --to EA25 --ops $KB/ops.tsv` |
| D6 | No. `$E100-$E132` is the calls of steps 1-10, the `$0019` test and step 11, steps 12 and 13, `INC $04`, step 15, `LDY #$02`, `RTS`. | static | `view.py dis OV --from E100 --to E132` |
| D7 | Cargoliner (and Jupiter Explorer) count `+$0E` drops in step 3 (`$E3EF`); the place changed already at launch (op `4A`). Probe count drops in step 4 (`$E5B0`). | static | `view.py dis OV --from E3D8 --to E40D`; `view.py dis OV --from E594 --to E5CD --ops $KB/ops.tsv`; `view.py dis --image $IMGDIR/I09e8d57b --from E62D --to E68C` |

## 3. Rules

### 3.1 Station header and body

Addresses are those that read or write the field (settlement steps, ops 35, 40, 41/45,
42, 49, `4A`, computer builder). Found by scanning 13 overlay images for absolute
operands in `$F280-$F29F` and `$F460-$F473`, then reading the listings.

Header (kind 7, 20 bytes):

| offset | field | read / written |
| --- | --- | --- |
| `+$00-$05` | name, "E 100" | written `$D2D3` (op 40), `$E6BA` (computer); step 4 skips a slot with `+$00` = 0 (`$E56B`) |
| `+$06,+$07` | no reference found | - |
| `+$08` | computer plan | `$E691`, `$E6C0` |
| `+$09` | computer build step | `$E61B`, `$E696`, `$E734` |
| `+$0A` | class | written `$AFF2` (op 35), `$D6CC` (grid draw); read by steps 2, 3, 4, ops 42, `4A` |
| `+$0B` | complete | written `$E279` (step 3), `$E33B` (op 49); read by steps 3 and 4 |
| `+$0C` | start quarter | written `$D2DB`; read `$E3B4` (op 42) |
| `+$0D` | owner | written `$D2A6`, `$E69B`; read by steps 2 and 4 |
| `+$0E` | quarters to arrival | written `$E687` (op `4A`), `$E3EF` (step 3); read by step 4, ops 31, 35, 41, 42 |
| `+$0F` | planet (2 = Earth) | written `$D2E0`, `$B007`, `$E662`, `$E6A0`; read by steps 2, 3, 4 |
| `+$10` | body of the planet | written `$B002`, `$E667`; read by steps 3, 4 |
| `+$11-$13` | no reference found | - |

Body (kind 8, 320 bytes):

| offset | field | read / written |
| --- | --- | --- |
| `+$00` u16 | crew | grid draw and use change (bank 1 `$DC03-$DE0B`); written by step 3 for a complete Space Colony (`$E286`) as cargo_needed x crew of module 36 |
| `+$02-$0D` | three totals of 4 bytes (u16 demand, u16 supply): Life, GGym, Power | `$DD10`, `$DE22`; read `$E37E` (op 42). Not used by the settlement |
| `+$0E` | fuel | `$D2E5` (op 40, 20), `$E2CC`, `$E40A` (step 3, 20), `$E65D` (op `4A`); read by op 42 |
| `+$0F` | ore / units | written `$E420`, `$E436`, `$E442` (step 3); read `$E41A`, op 42 |
| `+$10-$13` | delivery counters | `$E2C0` (op 49, inc); read `$E42C` (step 3, `+$10` only), ops 31, 35, 42 |
| `+$14-$1F` | no reference found | - |
| `+$20-$AF` | 12x12 grid, `$64` empty | grid ops, computer builder `$E715` |
| `+$B0-$13F` | 12x12 state | grid ops, computer builder `$E725` |

Port: `Station::metadata` (`model/RecordTypes.hpp`) is one `$140`-byte array with the
header fields at header offsets. Seven of them fall on body fields: name (`+$00-$09`, on
crew and totals), class (`+$0A`), complete (`+$0B`), owner (`+$0D`) (all on the totals),
arrival (`+$0E`, on fuel), planet (`+$0F`, on units) and location (`+$10`, on the first
delivery counter). The port keeps fuel, ore and the counters at `+$14-$19`, which the
original body does not use. In a port model they are named members and need no offsets.

Empty and planned stations: op 40 loads the slot's body (`3F`, `$D264`) and sets fuel 20
(`$D2E3`). The computer builder sets header `+$08`, `+$09`, `+$0D`, `+$0F` and the name
(`$E685-$E6BE`) but not the fuel, the class or `+$0C`; it writes the grid into the body
it loaded with `3F` (`$E633`).

Paging (`$3C`, op `3F`, `$9C03`): `3F n` writes the resident block back if `n>>3`
differs, reads the new one and loads header and body. Every body change of the
settlement (step 3) follows a `3F` of the same slot (`$E3DE`), so no update goes to a
body that is not resident and no stale body is read. Two writes have no gameplay
effect: `$E445-$E448` also runs for empty and modular slots, and `12 08` then stores the
body buffer again into the row of the last body loaded (`$07`, `$9E12`). The last dirty
block is written by the next `3F` of another block (op 30 runs `3F` again at `$B815`)
or by Save Game (`27 $3C 02`, `notes/data.md`). Paging quirks found that change the
settlement: none.

### 3.2 Step 3, space-colony supply (`$E2E2`, `find_station_of_class` `$E234`)

1. For p = 3..0 (`$E2E2`, `$E45C`), of any player type: load the player; clear the 32
   units `u[slot]` = `$E010` (`$E2EC`). `u` is kept over all planets.
2. `find` (`$E234`): the first of p's 32 slots in slot order with class = `$E03A`,
   planet `+$0F` = `$E036`, complete `+$0B` = `$E038` and `u[slot]` = 0. The body of the
   planet `+$10` is not tested.
3. For planet 8..0 (`$E2F6`, `$E3B7`): the counts ore, matIn, fabIn, colonyIn start at 0.
4. Each complete Ore Mine (`$14`): `u` += 1, ore += 1 (`$E309-$E321`).
5. Each complete Catcher (`$0B`): take 1 ore; stop when none is left; `u` += 1,
   matIn += 1 (`$E323-$E33B`).
6. Each complete Materials Plant (`$0C`): stop when matIn = 0; `u` = min(matIn, 4),
   taken from matIn, added to fabIn; after a plant that got less than 4, or the last
   units, stop (`$E33D-$E36C`).
7. Each complete Fabrication Plant (`$0D`): the same from fabIn into colonyIn
   (`$E36F-$E39E`).
8. The first **incomplete** Space Colony (`$0E`) there gets `u` = colonyIn
   (`$E3A1-$E3B4`). With no such colony the units are lost.
9. Then p's 32 slots in order (`$E3BF-$E455`). Class 0 or >= `$20`: nothing changes.
   Classes 1-`$1F`: load header and body.
   * If arrival `+$0E` != 0 and (class AND 7) = 7 (classes `07`, `0F`, `17`, `1F`):
     arrival -= 1 (`$E3E1-$E3EF`).
   * Class 7: fuel = 20 if one of p's slots holds a complete Fuel Depot (`$13`) with the
     same `+$0F` and `+$10` (`$E28C-$E2E1`); fuel = 20 if the place is planet 2, body 0
     (`$E3FC-$E40A`). Both use the place fields, which hold the destination in flight.
   * Class `$0E`: body `+$0F` = (`+$0F` + u[slot]) mod 256 (`$E419-$E420`). If it is
     >= 40 and body `+$10` >= cargo_needed of module 36 (`$E427-$E432`): `+$0F` = 40,
     complete = 1, body `+$00` = cargo_needed x crew of module 36 (`$E277-$E286`). This
     also runs again each quarter for a complete colony.
   * Any other class: body `+$0F` = u[slot] (`$E43F-$E442`), replacing the old value
     (0 for a station that took part in nothing).
10. Store header and body (`$E445`).

Without the cargo, a colony's `+$0F` keeps growing and wraps at 256.

### 3.3 Step 6, charge ranking (`$E69F`, `$E679`)

1. For m = 9..27 (`$E69F`; the loop ends at 28, `$E78C`): highest = 0, lowest =
   `$7FFFFFFF`, no holders.
2. For p = 3..0: p takes part when `module_count[m] - research_count[m]` != 0
   (`$E6CD-$E6E0`), whatever the type of p.
3. For a participant only: `charge_prev[m]` = `charge[m]` (`$E679-$E69C`).
4. charge > highest: highest holder = p; charge = highest: no highest holder (tie)
   (`$E6E5-$E70B`). charge < lowest: lowest holder = p; equal: no lowest holder
   (`$E70D-$E733`). A later, strictly better value clears a tie. A highest charge of 0
   has no holder.
5. For t = 15..0 and each of the 4 module ids of t that equals m (`$E741-$E77D`): first,
   if there is a lowest holder and its level number `+$38+p` < 199, level += 2
   (`$E754-$E762`); then, if there is a highest holder and its level >= 2, level -= 2
   (`$E765-$E773`).

With one participant and a non-zero charge both holders are the same player: the level
is unchanged, except that a level of 199 or more drops by 2.

### 3.4 Step 12 and op 59 (`$ED46`, `$DA2D`)

1. For p = 3..0 (`$ED46-$EDE3`), every player type.
2. For m = 39..0 (`$ED50-$ED94`):
   a. cash = cash - `module_count[m]` (u16) x op_cost (module `+$20`), 32-bit, wrapping
      (`$ED5E-$ED74`).
   b. Op 59 (`$ED78`, `$DA2D`): only for 9 <= m <= 27 (`$DA33-$DA39`; m = 28 is never
      refunded). If any technology t = 15..0 has sponsor `+$2D` = p and m among its four
      ids `+$3C-$3F` (`$DA45-$DA60`): cash += `research_count[m]` x module `+$24`, last
      quarter's op_cost (`$D75B-$D794`, `$ED83`). Once per m, however many technologies.
3. `module_count_prev` (`+$78`, 40 u16) = `module_count` (`$ED96-$ED9F`).
4. If bit 31 of cash is set (`$EDA1`): loan = loan - cash (`$EDA7-$EDB0`), r = rand(4),
   news `62 09 p r $64 $64` (`$EDC5`), cash = 0.

### 3.5 Steps 14-15 (`$E12B`, `$EE7A`)

1. quarter `$0004` += 1 (`$E12B`).
2. For p = 3..0: ready stock `$F0C8-$F117` (`+$C8`, 40 u16) = 0 (`$EE7A-$EE93`). Unused
   ready modules are lost.
3. Kind-5 records (128, stride 20 from `$6800`; a load or store copies 16 bytes,
   `$9CC7`, `$9DB8`): `+$00` type (`$64` free), `+$01` flight, `+$02` launch quarter,
   `+$03` not read here, `+$04-$0B` cargo module per slot, `+$0C-$0F` owner of slots 0-3.
   The port's `VehicleState` offsets 0, 1, 2, 4-11 and 12 agree; its owners 16-19 have
   no bytes in the original record.
4. From record 0, while the launch quarter equals the new quarter (`$EE9A-$EED2`), for
   slot x = 7..0: if owner byte `$F45C+x` < 4, that player's ready count of module
   `+$04+x` += 1 (`$EEAB-$EEC8`). Stop at the first other quarter.
5. Remove the n delivered records: move records n..127 down by n (`$EED8-$EEFB`), then
   set type = `$64` and quarter = 0 in the last n (`$EEFD-$EF0E`). The list stays sorted
   by quarter: op 67 inserts new flights after all records with quarter <= its first
   argument (`$E8CA-$E92F`).
6. Up to 100 times: r = rand(20); if shuttle type r has `+$0F` != 0, queue news
   `62 00 r rand(10) $64 $64` and stop (`$EF10-$EF44`).

Port rule: a delivery counts only the slot that holds a module index whose owner is a
player; in a normal record that is the first slot of each loaded module (op 66, `$E827-
$E83E`, writes `$28` to the others).

Quirk (hypothesis, not needed for play): for x = 4..7 the "owner" `$F45C+x` is the
station header buffer `$F460-$F463`, which holds slot 0 of player 0 (the last header
step 4 loads, `$E561-$E592`). If that slot is empty the bytes are 0 and the slot's cargo
byte, normally `$64`, is counted for player 0: it increments `$F190`
(`breakthroughs[9]`), which step 9 clears at the next quarter (`$EA9E`).

## 4. Open

* Owner bytes `+$0D-$0F` of a new flight are not written by op 67; they keep what the
  record buffer held. Whether an old player owner can then deliver a `$28` or `$64`
  cargo byte was not followed.
* `notes/activities.md` R9 says op 67 purges records with a quarter below `a`;
  `$E8CA-$E8DD` only counts them. Not changed here.
* Blocks written to disk after a save are read again by a load of that save (only
  `$4000-$85FF` and the block resident at the save are saved, `notes/data.md`). This is
  a save effect, not a settlement one; not tested.
* Header `+$06,+$07,+$11-$13` and body `+$14-$1F`: "no reference" covers absolute
  operands only, not copies through pointers.
