# EOS: the news queue and the EOS News screen (op 62, op 69)

Status: 2026-12-21. A spec for porting the news: what queues an item, what
random numbers it draws, and how op 69 turns the 7 bytes of an item into the
lines on the screen. Read from the overlays named in section 7 with `view.py
dis` and checked in the emulator (section 6). The string tables are in
[`../port-data/news-texts.tsv`](../port-data/news-texts.tsv), written by
[`../analysis/news.py`](../analysis/news.py) `texts`; `news.py render SNAPSHOT`
prints every queued item of a memory image by the rules below and is the
reference implementation of section 3.

Confidence words as in the KB README: `observed` (seen in a run), `static`
(read from the code), `inferred`, `hypothesis`.

Units as in `turn.md`: `rand(n)` is op 2F (`rng.md`), a number 0..n-1. Money
is a big-endian count of tenths. `l6[i]` is item i of list 6, the `*`-list at
`$E100` (d3 T15 S01 +00, rows `list6:i` of the TSV); item 0 is the text before
the first `*`.

## 1. Summary

* An item is 7 bytes in the queue `$4050-$41FA`, written by `queue_news`
  (`$EF46`, op `62 a b c d e`). The settlement clears the queue every quarter.
  It holds **61** items, not 25 or 43 (section 2.1).
* Who queues what, in queue order: step 4 Mission points (types 3, 4), step 5
  the 4 technology re-draws (type 8, Wall Street "Markets"), step 10 one
  technology news (type 1), step 11 sponsors (type 2), step 12 emergency loans
  (type 9), step 13 price rises (types 5, 6), step 15 a shuttle news (type 0),
  then op 30 a new shuttle in even quarters (type 0). Types 7 and 10 have
  topic names but nothing queues them, and their sentence is empty.
* Every settlement call passes `d = e = $64` ("draw it"); only Mission points
  pass real values. So each call draws `rand(6)` (most types), `rand(16)`,
  `rand(8)`, `rand(4)`, in that order (section 2.2). **The port passes 0, 0
  and so misses two draws per item.**
* The sentence is `[when ", "] [who "  " verb "  "] body "."`. The first byte
  of the item (rand(6)) picks the form: 0-1 body only, 2-3 with who and verb,
  4-5 also with when. The body depends on the type (section 3.3) and comes
  from list 6 (d3 T15) or from a 2-sector `*`-list read from d3 T19-T1E.
* The text is printed exactly as stored. The EOS font draws some capitals with
  lower-case shapes (B, D, J, P, R, T), which is why screen captures seem to
  change case ("topic", "bank Chmn james buchanon"). Nothing changes case.

## 2. The queue

### 2.1 Layout and capacity (static; observed)

`gen_ptr` (`$3E/$3F`) is the write pointer. Settlement step 1 (`$E133`) fills
`$4050-$41FF` with `$FF` and sets `gen_ptr = $4050`. Item k (1-based) is at
`$4050 + 7(k-1)`:

| byte | RAM while shown | name | value |
| --- | --- | --- | --- |
| 0 | `$E004` | form | `rand(6)`, or 0 for types 0, 3, 4, 10 |
| 1 | `$E006` | type | `a` |
| 2 | `$E008` | b | `b` |
| 3 | `$E00A` | c | `c` |
| 4 | `$E00C` | d (who) | `d`; if `d = $64`: `rand(16)`, + 16 for types 5-9 |
| 5 | `$E00E` | e (verb) | `e`; if `e = $64`: `rand(8)` |
| 6 | `$E010` | when | `rand(4)`, + 4 if `d` was drawn and the draw was >= 8 |

`queue_news` refuses an item when the low byte of `gen_ptr` is `$FB`
(`$EF53-$EF59`). The first address with that low byte that `$4050 + 7k`
reaches is `$41FB` (k = 61), so the queue holds 61 items (`$4050-$41FA`).
`turn.md` 4.6 says "stops at `$40FB`" (25 items); that address is never
reached, because `$40FB - $4050` is not a multiple of 7. The port's 43
(`Events.hpp` `kNewsCapacity`, GAM-24) has no source. A full queue makes
**no** draws and writes nothing (static; the port draws and then fails the
append).

An unused item has byte 0 = `$FF`. Before the first settlement of a game the
queue holds the bytes of the mission record (`$20` from d3 T00 S00 +$50 and
the same in the d2 missions); op 69 treats a type >= `$20` in item 1 as an
empty queue (section 4.4). The settlement also runs once when a mission
starts (op 30 from the make routine, `setup.md`), so after that the queue
always has items (step 5 always adds 4, step 10 one).

### 2.2 queue_news (`$EF46`, op `62 a b c d e`, 6 bytes) - static, observed

```
if low(gen_ptr) == $FB: return                       # full: no draws
byte0 = 0 if a in {0, 3, 4, 10} else rand(6)
raw = 0
if d == $64: raw = rand(16); d = raw + (16 if 5 <= a <= 9 else 0)
if e == $64: e = rand(8)
last = rand(4) + (4 if raw >= 8 else 0)
write byte0, a, b, c, d, e, last; gen_ptr += 7
```

`raw` starts at 0 (`STY $E0E5`), so `last` gets the +4 only after a `rand(16)`
of 8-15. `Events.cpp` `queue_news` matches this except the full case.

Quirk the port must keep: the test is on the value, so a Mission-points item
with 100 points (`e = $64`, for example the L2 Catcher of Space Colony) draws
`rand(8)` and shows 0-7 points instead of 100; a type-3 item for station
record 100 (`d = $64`) draws `rand(16)` and names another station (static,
not seen in a run).

### 2.3 The generators, in queue order

All are in the settlement overlay (d3 T10, `$E100`) except the last (d1 T0F).
The op string is the one in the code; `b`, `c` (and `d`, `e` for 3/4) are
patched in just before it runs.

| # | where | rule (static) | op | draws before the op | port |
| --- | --- | --- | --- | --- | --- |
| 1 | step 4 `$E465` (`$E559`), stations | for station record s = 127..0 with a name, for its location entries 3, 2, 1 (`turn.md` 4.4): when the entry pays | `62 03 (P<<4 \| L) n s pts` | none | blocked (step 4) |
| 2 | step 4 `$E465`, probes | kind-2 records 0, 255, 254, ..., 1 whose countdown reaches 0 (entry 0 of the location): when it pays | `62 04 (P<<4 \| L) n owner pts` | none | blocked |
| 3 | step 5 `$E640-$E665` | 4 passes: r = `rand(96)`, t = r AND 15, op `55 t`, then the news | `62 08 t (q+2) $64 $64` | `rand(96)`, op 55's `rand` | yes, but `c = 0`, `d = e = 0` |
| 4 | step 10 `$EC74-$EC8D`, once after the player loop | t = `rand(16)`, i = `rand(4)` | `62 01 t i $64 $64` | `rand(16)`, `rand(4)` | yes, but `d = e = 0`; the port calls i "player" |
| 5 | step 11 `$EC95-$ED36`, only if `$0019` (Sponsors on) != 0, players p = 3..0 | t = `rand(16)`; if `(letter[p]-'A')*100 + progress[p] >= S` (`turn.md` 4.3 step 11): tech t `+$2D = p`, news | `62 02 (16p+t) (t AND 3) $64 $64` | `rand(16)` per player | placeholder (no news) |
| 6 | step 12 `$EDA1-$EDC5`, players p = 3..0 | if cash < 0 after upkeep: loan -= cash, i = `rand(4)`, news, cash = 0 | `62 09 p i $64 $64` | `rand(4)` | blocked |
| 7 | step 13 `$EDE7-$EE68`, modules m = 38..0 | `rand(100) < 5`: op_cost = op_cost*(12000+`rand(1000)`)/10000, i = `rand(4)`, news; then (always) `rand(100) < 5`: cost = cost*(11000+`rand(1000)`)/10000, i = `rand(4)`, news | `62 05 m i $64 $64`, `62 06 m i $64 $64` | see rule | blocked |
| 8 | step 15 `$EF10-$EF3E` | up to 100 tries: r = `rand(20)`; if kind-4 record r `+$0F` != 0: i = `rand(10)`, news, stop | `62 00 r i $64 $64` | see rule | yes, but `d = e = 0` |
| 9 | op 30 `$B7D2-$B804` (d1 T0F), after op 60 | r = `rand(32)`; if the new quarter is even: load kind-4 r, k = `rand(5)`; if `+$0F` = 0: set it to 1, news | `62 00 r (10+k) $64 $64` | `rand(32)`, `rand(5)` | yes, but `d = e = 0` |

Notes on the arguments:

* Step 4: P is the planet (`$E090`), L the location (`$E092`), n the "news
  type" byte of the planet entry (`$E55C`, read just before the points; 0 means
  the entry is not used and nothing is paid), pts the points byte (`$E55E`).
  For a station d is the kind-7 record index (`$06`), for a probe the owner
  player (`$E096`). Types 3 and 4 have no form byte (always 0).
* Step 5: `q` is `$921C`, written by op 55 (`$D6E5`, bank 2): `v =
  rand(+$2E of the technology in the buffer before) + (+$2E of t)/3`; `q =
  (2v) / (+$2E of t)` (integer, the low byte stored); if v is odd, `q = -q`
  (and f uses `-v`). So `c = q + 2` is 0-4 when the two spreads are equal:
  0-1 the market falls, 2 steady, 3-4 rises (the five sentences of each
  technology, section 3.3). A larger previous spread can give `q` = 3 and an
  unused item 5 (garbage: `$FF` fill). The port's `drawGrowthFactor` must also
  return q. (static: `view.py dis --image I00847f99 --bank 2 --from D6E5 --to D757`)
* Step 5: at a quarter end the bound of op 55's `rand` is technology 0's spread
  (20) at every event, which limits which sentences can appear: `turn.md` 4.3
  step 5.
* Step 5's 62 comes after op 55 and before the `r >= 89` test.
* Steps 5, 10: one news per pass, one per quarter.

## 3. The sentence (op 69, `draw_news_item` `$EB57`)

### 3.1 Header (static, observed)

For the item at `gen_ptr`, op 69 copies its 7 bytes to `$E004..$E010` (even
addresses) and draws, after clearing the body `(8,38)-(188,161)`:

| y | text |
| --- | --- |
| 38 | `print_quarter q`: list 0 item `$50 + (q AND 3)` (`Winter `, `Spring `, `Summer `, `Fall `), then the year `1996 + (q >> 2)` and a space; then list 0 item `$4B` `-`; then the item number (1-61) and a space. q is `$0004`, the quarter **after** the settlement, so the news of the step from Spring to Summer says "Summer 1996". The string is `Summer 1996 -1 `; the `-` glyph is 7 px wide with blank sides, so it reads "Summer 1996 - 1" on the screen. |
| 50 | `From: ` (l6[6]) then `l6[from[type]]` |
| 59 | `Topic : ` (l6[11]) then `l6[type + 12]` |
| 73 | the sentence, wrapped (3.4) |

All at x = 14. `from[type]` is the byte table `$E012` (d3 T15 S00 +$12):

| type | From | Topic (`l6[type+12]`) | queued by |
| --- | --- | --- | --- |
| 0 | EarthPort | Shuttles | steps 15, op 30 |
| 1 | Space Center | Technology | step 10 |
| 2 | EOS Central | Sponsors | step 11 |
| 3 | EOS Central | Missions | step 4 (station) |
| 4 | EOS Central | Probes | step 4 (probe) |
| 5 | Space Center | Op Costs | step 13 |
| 6 | Space Center | Buy Modules | step 13 |
| 7 | Wall Street | Economy | nothing |
| 8 | Wall Street | Markets | step 5 |
| 9 | EOS Central | Em Loans | step 12 |
| 10 | EOS Central | Disasters | nothing |

### 3.2 The form (static, observed)

With the item bytes named as in 2.1 (`form`, `type`, `b`, `c`, `d`, `e`,
`last`), the sentence is the concatenation, with no other spaces:

```
if form >= 4:  l6[$48 + last]  ", "                (when)
if form >= 2:  l6[$20 + d]  "  "  l6[$40 + e]  "  " (who, verb)
body(type)                                         (3.3)
"."                                                (l6[$1C])
```

`", "` is l6[`$1B`], `"  "` (two spaces) is l6[`$1F`]. So form 0-1 (two in six)
is the body alone, 2-3 adds who and verb, 4-5 adds when as well. Who is
`$20-$2F` (officials and scientists) for types 0-4 and `$30-$3F` (economists,
bankers) for types 5-9, because of the +16 of 2.1. When is `$48-$4B` ("in a
news conference" .. "after a closed door meeting") if the `rand(16)` of `d`
was 0-7 and `$4C-$4F` ("last month" .. "according to unnamed sources") if it
was 8-15. The tables: rows `list6:32`..`list6:79` of the TSV.

### 3.3 The body per type (static; each observed by a run, section 6)

`list4(T, S, i)` is item i of the `*`-list in the two sectors T/S and T/S+1
of d3 (`0F T S 01 02 F5`: read to `$F500`, list 4). `name(x)` is a Pascal
string (length byte, then the text) printed as one unit (op 3C). `num(x)` is
the 32-bit number x in tenths with one decimal and a space after it:
`821` -> `82.1 `, `5` -> `0.5 `, `0` -> `0.0 ` (op 3D `$A19F`, `$A1E4`,
`$A1D3`).

| type | body | strings (TSV keys) |
| --- | --- | --- |
| 0 | `"Space Shuttle "` name(kind-4 record b, `$6600+16b`) `"  "` shuttle[c] | shuttle[c] = list4(`$1E`, `$0C`, c) for c < 8, list4(`$1E`, `$0E`, c-8) for c >= 8 (`shuttle:0`..`14`): c 0-9 from step 15 (landings, missions), 10-14 from op 30 (new shuttle) |
| 1 | technology[b][c] = list4(`$19` + 2b/16, 2b AND 15, c) | `technology:t:i`, 16 x 4 |
| 2 | company[b AND 15] `"  "` l6[`$50` + c] name(player b>>4, `$7200+$280p`) | `company:t` = list4(`$1E`, `$04`, t), 16 names; l6 80-83 "will sponsor " .. |
| 3 | `"Space Station "` name(kind-7 record d, `$7BEC+20(d+1)`) `"  "` `" has reported."`, **new line at (14, 91)**, mission[c] location(b) `"  "` `"("` num(10e) `" mission points)"` | `mission:c` (3.3.1) |
| 4 | name(player d) `"'s probe"` `" has reported."`, new line at (14, 91), then as type 3 | |
| 5 | l6[`$54` + c] name(module b) `" module to "` num(op_cost of b, `+$20`) | l6 84-87 |
| 6 | l6[`$58` + c] name(module b) `" module to "` num(cost of b, `+$1C`) | l6 88-91 |
| 7 | nothing (handler is `RTS`) | |
| 8 | market[b][c] = list4(`$1B` + 2b/16, 2b AND 15, c) | `market:t:i`, 16 x 5 |
| 9 | name(player b) `"  "` l6[`$5C` + c] | l6 92-95 |
| 10 | nothing (`RTS`); the disaster sentences l6 96-100 are not used by any code | |

Names and prices are read when the item is shown, from the records then in
memory (the module's price is the one after the rise; nothing changes it again
before the next settlement). location(b) is the 10-byte Pascal name at `+$40 +
10L` of the planet record P+1 (kind 0 index P+1, `$4000 + 512(P+1)`), b = P<<4
| L: for example Earth's are Low Earth, Lagrnge 1, Lagrnge 2, The Moon. The
points are printed as num(10e), so 25 points show `25.0 `, and the text ends
`(25.0  mission points).`.

#### 3.3.1 The Mission-points sentences (`$E020`)

mission[c] (c 0-84) is item `$E020[2c]` of list4(`$1D` + (k>>4), k AND 15)
with k = `$E021[2c]` (d3 T15 S00 +$20). The table is regular:

| c | block | items |
| --- | --- | --- |
| 0-7 | T1D S00 | 0-7 (item 0 is `Null`) |
| 8-14 | T1D S02 | 0-6 |
| 15-24 | T1D S04 | 0-9 |
| 25-34 | T1D S06 | 0-9 |
| 35-44 | T1D S08 | 0-9 |
| 45-54 | T1D S0A | 0-9 |
| 55-64 | T1D S0C | 0-9 |
| 65-72 | T1D S0E | 0-7 |
| 73-80 | T1E S00 | 0-7 |
| 81-84 | T1E S02 | 0-3 |

Each sentence ends with a space (or a tab, which the font draws as nothing,
width 0) for the location name that follows. The `c` byte comes from the
planet records of the mission (`turn.md` 4.4).

### 3.4 Printing and wrap (static)

Each part goes through op 1F (`$A056`, list items) or op 3C (`$A0A5`, names,
numbers). Op 1F splits an item after every space: a chunk is a word with its
trailing space, and each further space is a chunk of its own. Op 3C prints its
whole string as one chunk. Before a chunk: W = sum of the glyph widths
(`$FC80` table, space 2 px, tab 0) - 1; if `x/2 + W/2 >= 92` (both integer),
go to x = 14, y + 9. So the right margin is pixel 184 of the panel that ends
at 188. A short last chunk such as `"."` after a price can wrap alone (seen:
"module to 34.0" / "."). The port's own text layout can stand in for this;
the strings are what must match.

## 4. The screen (op 69, `$EA9E`)

### 4.1 When it is shown (static, observed)

* `69 02` after Next Quarter (`turn.md` 4.1 step 4), unless the mission ends
  (`61 02`). Then `3A 00` draws the Players screen in the right panel; the
  news stays in the left panel with its Next/Previous buttons live
  (`scenes-start.md` 69; observed in `eos` frames 14633-14800).
* `69 00` from View menu cell 5 (`keys.tsv` 34/9), any time in the quarter.

`69 02` and `69 00` draw the same; both start at item 1.

The settlement run when the game starts already queues news, and the original
shows it only from the View menu (observed: the two routes above are the only
ones). The port deliberately differs here (user decision 2026-12-22): closing
the mission briefing of a new or restarted game opens EOS News at item 1.

### 4.2 Frame (static, observed)

Panels c and d cleared; rule `(8,31)-(188,32)`; `EOS NEWS` (14,21) (l6[1]),
`Via Satellite` (120,21) (l6[2]); bars `(8,162)-(188,163)` and
`(8,166)-(188,179)`; `Next` (24,170), `Previous` (75,170); `Exit News`
(134,170) and a 3-cell slot unless `$60` (the last screen op) is `$3A`, then a
2-cell slot (inferred: after Next Quarter `$60` is `$3A`; from the View menu
while the Players screen is up it may also be `$3A`, hypothesis). Slot 10 at
(8,167), cells 59x11, dx 60, handler 69.

Not to port: `$EADB` sets `$9208 = $15` when `$921A` (high byte of
growth_base, 9970 = `$26F2`) is not `$26`, a tamper check (`storage.md`,
`construction.md`).

### 4.3 Next, Previous, Exit (static)

`$E002` is the item number, `gen_ptr` the item shown.

* Next (cell 0): item + 1; if that passes the last item (address `$41FB` or
  byte 0 = `$FF`), back to item 1. One item: Next redraws it.
* Previous (cell `$10`): item - 1; from item 1 it goes to the last item
  (scans down from 61 over `$FF` items).
* Exit News (cell `$20`): clears panel c and leaves through `($900E)`
  (`return_to_main_loop`).

Each step redraws the body (3.1-3.4). Note that op 69 moves `gen_ptr`; the
next settlement resets it.

### 4.4 Empty queue (static)

If byte 1 of item 1 is >= `$20`: panels c and d are cleared, the top-bar
Tools slot is set (slot 9, handler 31) and the op returns. No frame, no text.
This happens only before the first settlement of a mission (2.1).

## 5. What the port needs (summary for the implementer)

1. `Events.hpp`: capacity 61; `queue_news` returns before any draw when full.
2. Every settlement and op-30 call passes `kNewsRandomField` for d and e
   (2.3), which adds `rand(16)` and `rand(8)` per item to the draw order.
   Mission points pass `d` and `e = points` (and inherit the `$64` quirk).
3. Step 5: `c = q + 2` from op 55 (2.3 notes). Step 10: c is the sentence
   index, not a player.
4. New generators: step 4 (types 3, 4), step 11 (type 2, with `$0019`),
   step 12 (type 9), step 13 (types 5, 6 with their draws). Types 7 and 10:
   none.
5. `queries/Standings.cpp` `news`: build the header and sentence by section 3
   from `news-texts.tsv` (or from the disk at the same coordinates through
   `embed_data.py`), the current module, player, station, shuttle and planet
   records. The original has double spaces and a space before the final `.`
   after a number; the port removes them on purpose (user decision, 2026-12-22:
   `queries/News.cpp` `tidyNewsLine`). Keep the strings' own typos ("Buchanon",
   "moniter", "Furthur"). Strip or ignore tabs (no glyph, no width).
6. The screen: the header line, From/Topic, body; Next/Previous wrap around;
   Exit News only from the View menu.

## 6. Checks run

Recording `eos` (`recordings.tsv`): the only Next Quarter is quarter 1 -> 2;
settlement draws at frames 13119-14443, op 69 (`69 02`) at 14633, the item
drawn by 14800.

```shell
S=$WORK   # any scratch directory
A="--headless --no-sound --from-rom --key-file=decoded/eos/eos.keys \
   --disk1=$EOS_DISK_DIR/d1_boot.dsk --disk2=$EOS_DISK_DIR/d2_archive.dsk \
   --disk2-alt=$EOS_DISK_DIR/d3_mission.dsk"
printf '14700\n14800\n' > $S/f.txt
build/tools/a2run/a2run $A --frames=14810 --snapshot-frames=$S/f.txt --snapshot-dir=$S/snap
python3 decoded/eos/kb/analysis/news.py render $S/snap/00014700
python3 tools/re/view.py hgr --image $S/snap/00014800 --addr 2000 --out $S/news.png
# one item of any type: save the state before op 69, poke item 1, run on
build/tools/a2run/a2run $A --frames=14600 --save-state=$S/q.a2st
python3 tools/re/statefile.py poke $S/q.a2st $S/q2.a2st 4050=04061A030A0504
echo 200 > $S/f200.txt
build/tools/a2run/a2run $A --restore=$S/q2.a2st --frames=201 --snapshot-frames=$S/f200.txt --snapshot-dir=$S/p
python3 tools/re/view.py hgr --image $S/p/00000200 --addr 2000 --out $S/item.png
```

The queue at frame 14700 (observed), with the sentences that `news.py render`
gives for it:

| # | bytes | From / Topic | sentence |
| --- | --- | --- | --- |
| 1 | `05 08 06 02 15 05 01` | Wall Street / Markets | in a prepared statement, EOS Bank Chmn James Buchanon  reported  Alleghany Resources forecasts steady growth. |
| 2 | `03 08 05 03 11 04 00` | Wall Street / Markets | NASA Dir Dan Lokinar  stated that  sequels to a 1970's space fantasy movie are being released next month. |
| 3 | `05 08 0F 03 10 00 01` | Wall Street / Markets | in a prepared statement, EOS Dir Robert Kann  said  new technology has improved the profitability of the construction industry. |
| 4 | `01 08 09 02 1F 00 05` | Wall Street / Markets | biological material production is expected to remain steady. |
| 5 | `00 01 04 02 04 04 00` | Space Center / Technology | engineers built a prototype personal telephone network. |
| 6 | `03 05 1A 02 1B 06 06` | Space Center / Op Costs | space industry insiders  reported that  higher supply charges drove up the operating cost for the Building Platform module to 3.0 . |
| 7 | `00 05 18 02 1D 04 07` | Space Center / Op Costs | higher supply charges drove up the operating cost for the Space Alloys Lab module to 5.1 . |
| 8 | `00 05 16 03 1E 06 04` | Space Center / Op Costs | skyrocketing maintenance expenses increased the cost of the ShuttlePort module to 11.7 . |
| 9 | `00 00 05 08 09 07 05` | EarthPort / Shuttles | Space Shuttle America  successfully deployed several space station modules during its mission. |
| 10 | `00 00 11 0E 0B 03 06` | EarthPort / Shuttles | Space Shuttle Plymouth  is the newest Space Shuttle in a successful space transport system. |

The order (4 x type 8, type 1, three type 5 for modules 26, 24, 22, step 15's
shuttle, op 30's new shuttle Plymouth whose `+$0F` went 0 -> 1) is that of
2.3. Item 1 is on the screen at frame 14800 word for word, header "Summer
1996 - 1" (observed). Items poked into place and drawn by the original
(observed, same method): type 6 form 4 (`04 06 1A 03 0A 05 04`: "last month,
a group of Space Station Directors  reported  Hopkins Construction announced
a price increase for the Building Platform module to 34.0 ."), type 5 form 3
(item 6 above), type 4 (`00 04 23 49 00 19 00`: "Player 1's probe has
reported." then at y 91 "Medical treatment is available from a Space
Hospital in orbit at The Moon  (25.0  mission points)."), type 3 (station "E
100", c = 0: "Null" + "Mercury"), type 2 form 2 ("EOS Dir Robert Kann  said
KedCom Computer  has agreed to sponsor Player 1."), type 9 form 5 ("according
to unnamed sources, EOS Dir Robert Kann  said  Player 1  had major expenses,
warranting an emergency loan."), type 0, type 1, type 10 (only "."). Every
one matched `news.py render` on the same image.

The six captures given with the task, explained (inferred from the rule, the
first two forms also seen above):

| capture | type, b, c | form |
| --- | --- | --- |
| Wall Street / Markets: "Valley Energy has predicted a strong upswing in the energy market" | 8, t 0, c 3 (`market:0:3`) | 0-1 |
| Wall Street / Markets: "during the last quarter, a wall street report said that alleghany resources forecasts steady growth" | 8, t 6, c 2 (`market:6:2`) | 4-5: last 5, d 30 (`l6[$3E]`), e 2 (`said that`) |
| Wall Street / Markets: "Forestry satellites have improved forestry management" | 8, t 7, c 2 | 0-1 |
| "Industry has been reaping benefits from high strength space alloys." | 8, t 13, c 3 (`market:13:3`; "strenght" is not on the disk) | 0-1 |
| Space Center / Technology: "A bold technology effort is being mounted by KedCom Computer" | 1, t 3, c 3 (`technology:3:3`) | 0-1 |
| Space Center / Buy Modules: "Last month, space economists reported hopkins construction announced a price increase for the space colony module to 82.1" | 6, m 36 (Space Colony, cost 70.0 -> 82.1 = 700 x 11730/10000), c 3 | 4-5: last 4, d 26, e 5 |

## 7. Sources

| what | key | how to see it again | confidence |
| --- | --- | --- | --- |
| op 69, frame, header, Next/Previous, dispatch, handlers | `d3:15:0A:9E`-`d3:15:0E:B4` (`$EA9E-$EEB4`) | `view.py dis --image $P6/I004945ab --from EA9E --to EEB4 --ops kb/ops.tsv --symbols $P7/t10/syms/I004945ab.txt` | static, observed |
| handler table | `d3:15:0C:A7` (`$ECA7`): 0 `$ECBD` (+`$ECCE`), 1 `$ECF7`, 2 `$ED20`, 3 `$ED5D`, 4 `$ED81` (3 and 4 go on at `$ED9F`), 5 `$EE0C`, 6 `$EE37`, 7 `$EE62` RTS, 8 `$EE63`, 9 `$EE8C`, 10 `$EEB4` RTS | as above | static |
| From table, Mission table | d3 T15 S00 +$12 (11 bytes), +$20 (85 pairs) | `news.py texts` | static |
| list 6 | d3 T15 S01 +00 .. S0A +$9C (items 0-103) | `news.py texts` | static |
| op 1F, 3C, 3D, 25 | `$A056`, `$A0A5`, `$A19F`, `$A7AE` | `view.py dis --image $P6/I004945ab --from 9FA4 --to A260` | static |
| queue_news | `ram:EF46` in d3 T10 (`$EF46-$EFEA`) | `view.py dis --image $P6/I00847f99 --from EF46 --to EFEA` | static, observed |
| settlement callers | `$E465-$E55F`, `$E5CE-$E678`, `$EC74-$EC8D`, `$EC95-$ED41`, `$ED46-$EDE6`, `$EDE7-$EE79`, `$EF10-$EF45` | `view.py dis --image $P6/I00847f99 --from E100 --to EF45 --ops kb/ops.tsv` | static, observed (order) |
| op 55 and `$921C` | bank 2 `$D6E5-$D75A` | `view.py dis --image $P6/I00847f99 --bank 2 --from D6E5 --to D75A` | static |
| op 30 shuttle news | `d1:0F:07:D2` (`$B7D2-$B80A`) | `view.py dis --image $P6/I00549b52 --from B7B8 --to B817` | static |

`$P6` is `/home/ubuntu/eos/p6-work/work`, `$P7` is `/home/ubuntu/eos/p7-work`.

## 8. Open

* Whether `$60` is `$3A` when EOS News is opened from the View menu on the
  Players screen (the Exit News button), hypothesis.
* The A register that step 5 tests against `$59` after the op list with 62
  (`$E666`); `turn.md` reads it as r. Not changed here.
* The pixel wrap of 3.4 was read, not measured against many items; the items
  seen wrapped as it says.
