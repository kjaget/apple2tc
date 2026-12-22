# EOS: the quarter end (P7 T11)

Reader of the `turn` group (`$WORK/t10/turn.txt`, 14 routine dossiers) and of
the routines its handlers reach. Everything below was read with
`view.py dis` from the images named in section 2 and, where a row says
`observed`, checked against one state pair of the explored set `x`
(`/home/ubuntu/eos/p6-work/x`). Scratch and the `.add.tsv` rows are in
`$WORK/t11` (`/home/ubuntu/eos/p7-work/t11`).

Units: money is a u32 big-endian count of tenths of a credit (2000 = 200.0).
"m" is a module index (0-39, `module_table` $5400 + 64m); the commerce modules
are 9-28. "t" is a technology (0-15, $6200 + 64t). "p" is a player (0-3; the
record at $7200 + $280p is worked on in the buffer $F000, `+$xx` below are
offsets in that record). `rand(n)` is op 2F: a number 0..n-1 from the generator
at $A9B9 (`notes/rng.md`). Station records: kind 7 = header (20 bytes, $F460),
kind 8 = body (320 bytes, $F280); player p owns kind-7 records 32p..32p+31
(`$E004` = 00 20 40 60).

## 1. Summary

The quarter ends only in screen 3A slot 8 (Next Quarter), $B672-$B6B2 in d1
track $0F. The order is:

1. `5E 00` .. `5E 03`: **computer players** (type >= 3) take their turn
   (d3 track $13, $E5C4): build, switch modules between commerce and research,
   set their charges, cash x 1.07.
2. `30 00` (d1 $B7B8, "Wait.."): stores the work records, runs **`60 00`, the
   settlement** (d3 track $10, $E100), then the even-quarter topic news.
3. `JSR $B74B`: the winner test into `$0012`.
4. End of mission: `61 02` Who Winning (with VICTORY! or No Winner) when the
   quarter limit is reached, or, in a mission without a limit, when `$0012` is
   not 0; otherwise `69 02` EOS News and back to `3A`.

The settlement (op 60) runs 14 steps in a fixed order: accounts and interest,
station bonuses, the space-colony supply chain, Mission points, technology
growth (with 4 random events), charge ranking, use percentages, income,
research rolls, technology levels and Tech points, sponsors (if on), upkeep
(negative cash becomes loan), price rises, `INC $0004`, deliveries and a topic
news. Every random draw is op 2F; section 4.7 lists them in order.

Two state checks back the reading: in x run 8713 (states/271 -> states/5087,
player 1 a Computer, quarter 1 -> 2) the 16 technology values move exactly as
13 steps of `v = v*f/10000 + 1` (2200 -> 2418, 2039 -> 2078, 2624 -> 3440,
1418 -> 1007, with the factor `f` of each record), and the computer built
modules (`+$28` counts 0 -> 1), set charges (`+$1E0` 200 -> 235 = 2200/2 x 200
x 1.07 / 1000) and ended with cash 599 (`+$16` = 172, its cash before op 60).

## 2. Routines

Images: d3 $13 overlay `I022a732b`; d3 $10 overlay `I00847f99`; d1 track $0F
`I00549b52` (30, B74B) and `I00456853` (3A); op 61 `I146d2d3e`; op 57
`I105bc615` bank 2; op 69 `I004945ab`.

Routines of `turn.txt`:

| key | name | subsys | confidence | what |
| --- | --- | --- | --- | --- |
| `d3:13:05:C4` | `play_computer_player` | opponents | observed | op 5E n, section 4.2 |
| `ram:E5C4:-:7e525fdc`, `ram:E5C4:-:ccca53cd` (static), `ram:E5C4:-:1195c822`, `ram:E5C4:-:faebfd0f`, `ram:E5C4:-:442a9e0f` | `play_computer_player` | opponents | inferred | the same code with operands patched by the code itself ($E5DC, $E619, $E634, ...) |
| `d3:13:08:FB`, `ram:E8FB:-:c16c2186` | - | util | inferred | delay: A x 65536 loop passes |
| `ram:E90E:-:6e340b9c` | - | ui | inferred | "Module Summary for <name>": per module 9-27 the name, modules in commerce, charge, modules in research, Enh/Brk |
| `d1:0F:08:B8` | `end_quarter` | turn | inferred | op 30, section 4.1 |
| `d3:15:0A:9E` | - | ui | inferred | op 69 EOS News (text $F500, Next/Previous) |
| `ram:E725:-:f1bc61ad` | - | ui | inferred | op 61 Who Winning (d3 track $14) |
| `ram:DDD9:2:b4eb4abb`, `ram:DDD9:2:42818bcc` | - | ui | inferred | op 57 Income Summary |

Routines outside `turn.txt` that the quarter end reaches (rows also in
`labels.add.tsv` and `subsys.add.tsv`; the `ram:` keys of one address are
variants of the same code and carry the same name):

| key | name | subsys | confidence | what |
| --- | --- | --- | --- | --- |
| `d3:10:01:00` | `settle_quarter` | turn | observed | op 60: the 14 steps of 4.3, `INC $0004` at $E12B |
| `d3:10:01:33` | `roll_player_accounts` | economy | observed | 4.3 step 1 |
| `d3:10:01:B0` | `count_station_bonuses` | construction | inferred | 4.3 step 2 |
| `d3:10:02:34` | `find_station_of_class` | construction | inferred | search helper of step 3 |
| `d3:10:02:E2` | `supply_space_colony` | construction | inferred | 4.3 step 3 |
| `d3:10:05:61` | `score_stations_and_probes` | scoring | inferred | 4.3 step 4 |
| `d3:10:04:65` | `award_mission_points` | scoring | inferred | 4.4 |
| `d3:10:05:CE` | `grow_technologies` | economy | observed | 4.3 step 5 |
| `d3:10:06:79` | - | util | inferred | charge[m] -> $80 and charge_prev |
| `d3:10:06:9F` | `rank_charges` | economy | inferred | 4.3 step 6 |
| `d3:10:07:94` | `compute_use_percent` | economy | inferred | 4.3 step 7 |
| `d3:10:09:39` | `pay_income` | economy | inferred | 4.3 step 8 |
| `ram:EA84:-:*` (7 keys) | `roll_research` | economy | inferred | 4.3 step 9 |
| `ram:EB64:-:*` (3 keys) | `advance_technologies` | economy | inferred | 4.3 step 10 |
| `ram:EC95:-:*` (4 keys) | `assign_sponsors` | economy | inferred | 4.3 step 11 |
| `ram:ED46:-:*` (7 keys) | `pay_upkeep` | economy | inferred | 4.3 step 12 (the listing misaligns at $ED42; the routine starts at $ED46 `LDX #$03`) |
| `ram:EDE7:-:*` (11 keys) | `raise_module_prices` | economy | inferred | 4.3 step 13 |
| `ram:EE7A:-:*` (10 keys) | `deliver_scheduled_modules` | activities | hypothesis | 4.3 step 15 (meaning of the kind-5 records is a guess) |
| `ram:EF46:-:*` (4 keys) | `queue_news` | events | inferred | ops 62/7A: 4.6 |
| `d1:0F:08:4B` | `find_mission_winner` | scoring | inferred | B74B, 4.5 |

## 3. Variables

New rows are in `$WORK/t11/vars.add.tsv` (33). The ones the rules use:

| addr (buffer) | record | name | meaning |
| --- | --- | --- | --- |
| $0012 | - | `winner_bits` | 2 bits per player (03 0C 30 C0) of the leader, 4.5 |
| $0019 | - | `sponsors_on` | Goodies toggle cell 5; step 11 runs only when nonzero |
| $F012 | +$12 | `cur_player_cash32` | u32 cash (`cur_player_cash` $F014 is its low half) |
| $F016 | +$16 | `last_quarter_cash` | cash at the start of op 60 |
| $F01A | +$1A | `savings` | x107/100 per quarter |
| $F01E | +$1E | `loan` | x110/100 per quarter; takes negative cash |
| $F022 | +$22 | `tech_points` | u16 "Tech" |
| $F024 | +$24 | `mission_points` | u16 "Mission" |
| $F028 | +$28+2m | `module_count` | modules of type m not Inactive |
| $F118 | +$106+2m | `research_count` | modules of type m in Research (m 9-28) |
| $F168, $F190 | +$156+2m, +$17E+2m | `enhancements`, `breakthroughs` | rolled this quarter |
| $F1B8 | +$1AF+m | `research_goal` | 1 Enhancements, 2 Breakthroughs |
| $F1CC | +$1C3+m | `use_percent` | market share of module m |
| $F1E0, $F230 | +$1BC+4m, +$20C+4m | `charge`, `charge_prev` | u32 charge per module |
| $F2A0, $F330 | body +$20, +$B0 | `station_grid_module`, `station_grid_state` | 12x12 cells; state bit 4 = Commerce |
| $F468-$F470 | header +8..+$10 | `station_plan`, `station_build_step`, `station_class`, `station_complete`, `station_owner`, `station_planet`, `station_location` | |
| $F47C | kind 2 ($5E00+4n) | `probe_record` | player ($64 free), quarters left, planet, location |

Technology record fields used (`structs.tsv technology`): +$10 value_now, +$14
value_prev, +$18 u32 growth factor (the `varying` field, ~10000), +$1C value_c
and +$20 value_d (demand and price-sensitivity inputs), +$2C weight, +$2D
sponsor (100 = none), +$30+p letter per player (A..), +$34+p progress 0-99 per
player, +$38+p level number per player (50 at start), +$3C four module indexes
that use the technology (100 = none). Module fields: +$1C cost, +$20 op_cost,
+$24 op_cost of last quarter, +$28 base_charge.

## 4. Rules

### 4.1 Next Quarter (3A slot 8, $B672) - HT3, HT4

1. For n = 0, 1, 2, 3: `5E n` (4.2). No test of which players have acted (HT3).
2. `30 00` ($B7B8): print "Wait.."; store work records 1, 3, 6, 7, 8; `60 00`
   (4.3); r = rand(32); if the new `$0004` is even: load kind-4 record r
   ($6600+16r), rand(5) = k; if its byte +$0F is 0, set it to 1 and queue news
   `62 00 r (10+k)`.
3. `JSR $B74B` (4.5).
4. If `$0004 - 1 = mission_quarters` ($4039): `39 00`, `61 02` (end, HT2).
   Else if `mission_quarters != 0`: `69 02`, `3A 00`. Else if `$0012 != 0`:
   `61 02` (end). Else `69 02`, `3A 00`.

`$0004` is written only by op 60 (`calls.tsv`), and op 60 runs only from op 30
(HT4).

### 4.2 Computer player turn (op 5E n, $E5C4) - HT9

Detail and port rules: `opponents.md`.

1. Store records 1 3 6 7 8; load player n. If its type (+$26) < 3: return.
2. If `$0004 = 1`: cash += 500 (50.0).
3. "is building his station..": take the first of the player's 32 stations
   whose build step (+9) has bit 7 clear (so not one with 64 modules or more). If the step is 0 (new station): t0 =
   rand(16); t = the first of t0, t0+1, .. (mod 16) with value_now >= value_prev
   and value_now >= 2100, else t0; plan = `computer_station_plans`[t]
   (d3:13:01:58) if value_now - value_prev is even, else the second table
   (d3:13:01:68); with no t accepted, the difference is that of the last one
   tested (t0 - 1 mod 16); build step 0, owner n, planet 2 (Earth), name "E <n+1>0<k>"
   (k = station index AND 31, as a digit character); the class byte is set
   by op 41's redraw after each module.
   Then walk the plan (`list_pointers_8`, 2 bytes per module: module m =
   b0 AND $3F, rotation = b0 >> 6, cell = b1; $FF = done, step := $FF): if
   cash - cost(m) < 0 stop; else cash -= cost, grid[cell] = m, state[cell] =
   ($10 if m >= 9 else 0) OR rotation, module_count[m] += 1, step += 2.
   One station per quarter; it stops at the first module it cannot pay.
4. Wait (delay 2). "is changing status on modules..": for each station of the
   player until the first with step 0, for each cell 143..0 with 9 <= m <= 26:
   r = rand(100); if r < `computer_research_odds`[`$0004`] (d3:13:01:78: 0 for
   quarters 1-5, 10, 30, 101 for 6-8, 0 for 9-12, 10, 30, 50, 101 for 13-16, 30
   for 17-20, 40
   for 21-48, 70 for 49-64): a commerce cell goes to research (state AND $0F,
   research_count[m] += 1); else a research cell goes to commerce (state OR
   $10, research_count[m] -= 1). Wait (delay 4) per station.
5. For m = 9..26: S = sum of value_now*1000/2000 over the (t, slot) pairs whose
   +$3C list holds m, c = their number; charge[m] = (S / c) * base_charge(m) *
   (100 + rand(10)) / 100000. research_goal[m] = 1 if research_count[m] (low
   byte) < 5, else 2.
6. Module summary screen, delay 8; cash = cash * 107 / 100; store player.

### 4.3 The settlement (op 60, $E100) - HT7, HT8

Detail and port rules: `settlement-detail.md`.

In this order (each step runs for all four players):

1. Accounts ($E133): last_quarter_cash = cash; savings = savings*107/100;
   loan = loan*110/100; type 2 becomes 1; per-player counters
   $E05C/$E060/$E064/$E068/$E06C = 0, $920C = 1; the news queue $4050-$41FF is
   set to $FF and `gen_ptr` = $4050.
2. Station bonuses ($E1B0), for every station with class >= $20, owner o:
   bit 0: $E05C[o] += 1 (research tries); bit 1: $E064[o] += 3 and $E068[o] +=
   7 (scoring quotas), and $E06C[o] = 1 if its planet >= 4; bit 2: every
   technology's level number of o += 2 (if < 199); bit 3: $920C[o] += 1; bit 4:
   $E060[o] += 1 (research tries for modules 24-26).
3. Space-colony supply ($E2E2), per player and planet 8..0, completed stations
   only: each Ore Mine ($14) gives 1 unit; each Catcher ($0B) takes 1 unit; each
   Mat Plant ($0C) takes up to 4 Catcher units; each Fab Plant ($0D) up to 4 Mat
   Plant units; an unfinished Space Colony ($0E) gets the Fab Plant total. Then
   for each station of the player: a counter (+$E) of a class with low bits 7
   drops by 1; a Cargoliner (7) next to a Fuel Depot ($13), or in Low Earth
   orbit, gets body +$0E = 20; a Space Colony adds its units to body +$0F and is
   complete (+$B = 1) when +$0F >= 40 and body +$10 >= cargo_needed of module
   $24 (then +$0F = 40 and body +$00 = cargo_needed x crew of module $24);
   other classes keep their units in +$0F.
4. Mission points ($E561), 4.4: every station (entries 1-3 of its location)
   and every probe record whose count has run down (entry 0).
5. Technologies ($E5CE): value_prev = value_now for all 16. Then 13 passes; in
   each pass, for every t: value_now = value_now * f / 10000 + 1 (f = +$18);
   if byte 2 of value_now (bits 8-15) >= $2B: f -= 20. In the first 4 passes:
   r = rand(96), op `55 (r AND 15)` draws a new f for that technology (op 55
   $D6E5: f = $921A + $6F +/- v, v = rand(X) + S/3, minus when v is odd; S =
   +$2E of the redrawn technology t, X = +$2E of the record loaded **before** t)
   and queues news `62 08 t ...`; if r >= 89: `$6F` = rand(90).
   * Facts (static, `view.py dis --image I00847f99 --bank 2 --from D6E5 --to
     D757 --ops ../ops.tsv`): `$D6EA LDA $F42E` / `STA $D705` patches the
     bound of `2F` before the list's `11 03 t` load at `$D6F1`; `S/3` (`$D6F4`)
     and the divisor of q (`$D714`) read `$F42E` after the load. Each pass
     loads 15..0 before its event (`--from E5CE --to E678`), so X = technology
     0's 20 at every event, also after an earlier one. At New Game (15..0) X is
     0 for t15, then the spread of t+1; it differs from S at t15, t11, t5, t0
     (0, 50, 250, 50). rand(0) is 0 and still steps the generator (`rng.md` 1).
     Spreads: t0 20, t1-t5 50, t6-t11 250, t12-t15 50. The New Game bounds are
     observed in all seven missions (P12 T8, probe on op 2F at `$D701`).
   * Effect (observed): in x state 271, t5 (S = 50) has f = 10209 with `$6F` =
     89, so v = 150; S allows at most 65, X = 250 (t6) allows it. In quarter
     events (X = 20) a spread-250 technology gets v = 83..102 and q = 0, so of
     its five market sentences only "steady" can appear; spread 50 gets v =
     16..35, q = -1..1, never the two extreme sentences.
   * Reading (inferred): a mistake, a read placed above the load it needs. The
     bound of `2F` is an immediate, so it has to be patched by 6502 code, which
     sits with the patch of the load's own argument ahead of the list; reading
     the new record needs the list split after `11 03`. The other two uses of
     `+$2E` read the new record, `S/3` and `q = 2v/S` assume v < S + S/3, and
     the result depends on record order. Another reading, a deliberate small
     range taken from the neighbouring record, is not excluded by the code, but
     nothing supports it. The port keeps the original rule by default; "own
     spread" (X = S) is a testing option on the New Game form (P12 T22).
6. Charge ranking ($E69F), m = 9..27: among the players with module_count[m]
   - research_count[m] > 0, the one with the lowest charge gets +2 on the level
   number (+$38+p, if < 199) of every technology linked to m, the one with the
   highest charge -2 (if >= 2); a tie at either end gives nothing.
   charge_prev = charge.
7. Use percent ($E794), m = 9..27, each player: over the linked technologies
   (c pairs): L = average level number of p, D = average value_d*100, V =
   average value_now*1000/2000. Fair = base_charge*V/1000; E44 = Fair*100/D;
   E4C = E44*V/2000; E48 = E44*1050/100 - E4C; slope = 100000/E48. U = 50 + L -
   (charge-Fair)*slope/1000 if charge >= Fair, else 50 + L + (Fair-charge)*
   slope/1000; U clamped to 0..250; use_percent[m] = U + 1. A player with no
   commerce module of type m gets 1.
8. Income ($E939), m = 9..27: over the linked technologies (c pairs): demand =
   (sum value_c)*220/c + (sum value_now)/c/20. Repeat: every nonzero
   use_percent drops by 1, total = sum of commerce_count*use_percent, until
   total <= demand. Then per player: use_percent = min(use_percent, 100);
   cash += commerce_count * use_percent * charge / 100 (commerce_count =
   module_count - research_count).
9. Research rolls ($EA84), m = 9..27, per module in research: tries =
   $E05C[p] (+ $E060[p] for m 24-26). Goal 1: 80 %: one Enhancement; else up to
   tries+1 rolls at 10 % for one Breakthrough. Goal 2: up to tries+1 rolls at
   20 % for one Breakthrough; if none, 10 % for one Enhancement.
   research_count_prev = research_count.
10. Technology levels ($EB64), per player: tech_points = 0; for each t:
    points = sum over its linked modules (up to the first 100) of 5 x
    enhancements + 20 x breakthroughs; P = ceil(points / number linked) +
    progress[p]; letter[p] += P / 100; progress[p] = P mod 100; tech_points +=
    ((letter[p] - 'A') * 100 + progress[p]) * weight / 100. Then news
    `62 01 rand(16) rand(4)`.
11. Sponsors ($EC95), only if `$0019 != 0`, per player: t = rand(16);
    S = ((sum of the 4 letters - 260)*100 + sum of the 4 progress + 20) / 2; if
    (letter[p]-'A')*100 + progress[p] >= S: sponsor (+$2D) = p, news
    `62 02 (16p+t) (t AND 3)`.
12. Upkeep ($ED46), per player, m = 39..0: cash -= module_count[m] * op_cost(m);
    op 59: for m 9-27, if a technology linked to m has sponsor p: cash +=
    research_count[m] * last quarter's op_cost(m). Then module_count_prev =
    module_count. **If cash < 0: loan -= cash, news `62 09 p rand(4)`, cash = 0**
    (HT8).
13. Price rises ($EDE7), m = 38..0: last op_cost = op_cost; if rand(100) < 5:
    op_cost = op_cost*(12000+rand(1000))/10000, news `62 05 m rand(4)`; if
    rand(100) < 5: cost = cost*(11000+rand(1000))/10000, news `62 06 m rand(4)`.
    Prices only rise.
14. `$0004` += 1.
15. Deliveries ($EE7A): every player's +$C8 counts = 0; for each kind-5 record
    (16 bytes, $67EC+20(n+1)) whose +2 equals the new `$0004`: for x = 7..0 with
    player +$C+x < 4: that player's count of module +$4+x += 1; the used records
    are removed. Then up to 100 tries: r = rand(20); if kind-4 record r has its
    flag: news `62 00 r rand(10)`, stop.

Modules: Inactive ones are not in module_count (the Use-for code at bank1
$DD0E subtracts them), so they pay no upkeep and earn nothing; Commerce and
Research modules pay op_cost each quarter; only Commerce earns income; only
Research rolls for technology (HT7).

### 4.4 Mission points (`award_mission_points`, $E465) - HT12, HT13

Detail and port rules: `mission-points.md`.

A planet record (kind 0, loaded to $0400) holds at +$CC one 22-byte entry per
location: entry 0 at +0 (news type, points, claimed bits), entries 1-3 at +3,
+9, +15 (required class, news type, points, claimed bits). An entry pays when
its type is not 0 and the claimed bits of the owner are clear:

* any entry at a planet >= 5 needs $E06C[owner] (4.3 step 2);
* entry 0 (a probe that arrived): if the planet is not Earth (2), the owner's
  quota $E068 must be > 0 and drops by 1;
* entries 1-3 (a station of the owner at this planet and location): class >= 7:
  the station class must equal it, +$E must be 0, and the station must be
  complete (or be class 7); class < 7: the station class must be >= $20 and
  have bit (class - 2) set; if the planet is not Earth the quota $E064 must be
  > 0 and drops by 1.

Paying: claimed |= the owner's bits; mission_points += points; news
`62 03|04 ...`. Points on the disks (d2 mission records, planet n at track
base + $200(n+1)): Dry Dock: Low Earth class 1 20, class 9 (Dry Dock) 200;
Mars Rescue: Mars class 8 (Sp Hsptal) 250; Lunar Base: The Moon Ore Mine 250,
Fuel Depot 225, Settlmnt 200, probe 20 (HT12); Space Colony: L1 Mat Plant 150,
Fab Plant 150, Sp Colony 250, L2 Catcher 100, Moon Ore Mine 75; Search Life:
probes 10-20 and stations 20-250 on every world (HT13).

### 4.5 Winner and mission end ($B74B) - HT2, HT10, HT11

best = 1, `$0012` = 0. For p = 3..0: if tech_points >= mission +$3A (0 in
all 7 missions) and mission_points >= mission +$3C (Dry Dock 200, Mars Rescue
300, Lunar Base 250, Space Colony 800, others 0) and T = tech + mission >= best:
if T > best `$0012` = bits(p) else `$0012` |= bits(p); best = T. The end test
of 4.1 step 4 uses it only in missions without a quarter limit; Who Winning
prints VICTORY! when `$0012 != 0`, No Winner otherwise, and frames the players
in `$0012`.

### 4.6 News (op 62/7A, $EF46) - HT6

`62 a b c d e` appends 7 bytes at `gen_ptr` (stops at $40FB): rand(6) (0 for
types 0, 3, 4, 10), a, b, c, d (rand(16), +16 for types 5-9, when d = $64), e
(rand(8) when $64), rand(4) (+4 when the random d was >= 8). Types seen in
the quarter end: 0 topic (4.1 step 2, 4.3 step 15), 1 technology, 2 sponsor,
3/4 Mission points, 5 op-cost rise, 6 cost rise, 8 technology factor, 9 loan.

Correction (2026-12-21, [`news.md`](news.md) 2.1-2.3): the full test is on the
low byte of `gen_ptr` only, so the queue stops at `$41FB` (61 items), not at
`$40FB`; a full queue makes no draws. Every call of the quarter end passes
`d = e = $64` (step 5: `62 08 t ($921C+2) $64 $64`; step 10: `62 01 t i $64
$64`, i a sentence index); Mission points pass `62 03|04 (P<<4|L) n d points`.

### 4.7 Where the random generator enters (in order)

5E per computer player: rand(16) per new station; rand(100) per cell with a module
9-26, in commerce or in research;
rand(10) per module 9-26 (18 draws). Op 60: step 5 (4 x rand(96), op 55 rand(+$2E) and
rand(20) inside, op 62 fields, rand(90) when r >= 89); step 9 (rand(100) per
roll); step 10 (rand(16), rand(4) and op 62 fields); step 11 rand(16) per
player; step 12 rand(4) per indebted player; step 13 two rand(100) per module
plus rand(1000), rand(4); step 15 rand(20) per try, rand(10). Op 30: rand(32),
rand(5). Every op 62 call draws 1 to 4 more numbers.

## 5. Differences from the manual

| # | What | Disk coordinate (d3) | Disk value | Manual value | Manual page | See it again | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| T1 | Running out of money (HT8) | `d3:10:0D:A1` ($EDA1) | negative cash moves to the loan (+$1E), cash 0, loan grows 10 %/quarter; no bankruptcy test | "out of money", heads for bankruptcy | PDF p. 4, 14 | `view.py dis --image I00847f99 --from EDA1 --to EDD7` | read |
| T2 | Who is winning (HT10) | `d1:0F:08:4B` ($B74B) | rank by Tech + Mission points in every mission | technology points in Research and Shuttle! | PDF p. 7, 13 | `view.py dis --image I00549b52 --from B74B --to B7B7` | read |
| T3 | Win in Dry Dock, Lunar Base, Space Colony, Mars Rescue (HT11) | `d1:0F:09:89` ($B689); d2 `05:00:3C` | at the quarter end after Mission >= 200 / 250 / 800 with the best total; Mars Rescue only at quarter 14, VICTORY! if Mission >= 300 | first to complete the station wins at once | PDF p. 13 | B74B and `view.py dis --image I00456853 --from B689 --to B6B2` | read |
| T4 | Income Summary lines (HT5) | `d1` op 57 ($DDD9 bank 2) | 9 values, including Expected and Actual Earnings, Cash To Loan | four things | PDF p. 3 | `view.py dis --image I105bc615 --bank 2 --from DDD9 --to DEB6` | read |

## 6. Open

* The year printed for quarter 1 (1996) was not checked; only the season
  (list0 $51 Spring).
* 8 images have an op-08 edge `d1:07:09:A5 -> op 30`; no slot with handler 30
  was found. Op 30 ignores its argument, so such a call would run a whole
  quarter end.
* Meaning of the kind-4 records ($6600, 16 bytes, flag +$0F) and kind-5 records
  ($67EC+20(n+1); `deliver_scheduled_modules` is a guess: shuttle deliveries).
  (answered: `settlement-detail.md` D5, 3.5; `activities.md` R7, R9)
* `$920C[p]` (1 + bit-3 stations) and `$E06C` are set here, used elsewhere.
* `op 59`'s `JSR $DB52` was not followed. (answered: `settlement-detail.md` D4)
* list5 item 59 on the Income Summary (text compressed on the disk).
* The class-list mapping (class k = list0 item $5B+k) rests on the points
  tables (Dry Dock = 9 at 200, Sp Hsptal = 8 at Mars), not on the class code.
* `computer_research_odds` was read for quarters 0-47 (40 is the longest
  mission); where the table ends was not checked. (answered: `opponents.md` C2)
* Ui/util rows (section 2) have no names, as the task asks.
