# EOS: Mission points (P12 T1)

## 1. Summary

Quarter step 4 is `score_stations_and_probes` (`$E561`), which calls
`award_mission_points` (`$E465`) for entries 3, 2, 1 of every named station's
location and then for entry 0 of every probe record that has arrived. Each
planet record holds 14 entries of 22 bytes at `+$CC`, one per location. A
payment sets the owner's two claimed bits (saved with the planet record), adds
a one-byte point value to the u16 `mission_points` and queues a type 3 or 4
news item. The rule itself draws no random number; the news call does (3.4).

Two things differ from a plain reading of `turn.md` 4.4: an entry with required
class 1 can never pay (its class mask is 0), and a probe record is not freed
when it arrives.

Images: `$W` = `/home/ubuntu/eos/p6-work/work`; the settlement overlay is
`$W/I00847f99`. "dis A-B" below means
`python3 tools/re/view.py dis --image $W/I00847f99 --from A --to B`. Planet
indexes are 0 Mercury, 1 Venus, 2 Earth, 3 Mars, 4 Jupiter, 5 Saturn, ... 8
Pluto. Confidence is `static` for what was read in the listing or the data; no
rule of sections 2-5 was run.

## 2. Answers

| Q | answer | confidence | evidence |
| --- | --- | --- | --- |
| M1 | 14 locations per planet, 308 = 14 x 22. The location index is the station's `+$10` (`$F470`) or the probe's byte 3 (`$F47F`); `$E070[2l]` points to `$04CC + 22l`. `+0` type, `+1` points, `+2` claimed. Entries 1, 2, 3 at `+3`, `+9`, `+15`: class, type, points, claimed (offsets `$E08C` = 0, 3, 9, 15; entry 0 has no class). `+7,+8`, `+13,+14`, `+19,+20` and `+21` are not read by `$E465`; see section 4. | static | dis E465-E4A7; `python3 tools/re/view.py hex --image $W/I00847f99 --region hi --range 0040-00BF` |
| M2 | Player p's bits are `$E09C[p]` = `03 0C 30 C0`. Paid already if `claimed AND mask != 0`; on payment `claimed = claimed OR mask` in the `$0400` copy (`$E532-$E539`), and the op list `12 06, 12 00` at `$E554-$E558` stores the planet record back. All claimed bytes are 0 in the 8 game states. | static | dis E4AA-E4BE, E532-E560; `view.py hex` as M1; `python3 -I /home/ubuntu/eos/p12-work/t1/decode.py` |
| M3 | Stations 127 down to 0; named = `$F460` (name length) != 0; entries 3, 2, 1. Class tests and quotas as in 3.2. | static | dis E561-E592, E4CC-E528, E1B0-E233 |
| M4 | 4-byte records at `$5E00+4n`: owner (`$64` free), countdown, planet, location. Order n = 0, 255, 254, ..., 1. Details in 3.3. Nothing is written but the countdown; `$64` is not written. | static | dis E594-E5CD |
| M5 | `62 03\|04 (P<<4 \| L) n d pts`: `$E55A` = 3 station, 4 probe; `$E55B` = planet<<4 \| location; `n` = type; `d` = `$06`, the kind-7 index, for a station, the owner for a probe; `pts`. Player p's slot k is record `32p + k`: `$E004` = `00 20 40 60`, slots are masked `AND #$1F`. | static | dis E465-E470, E4E0-E530, E554-E55F; dis 9D3F-9D45 (`STA $06`); `vars.tsv` `E004`; `construction.md` R1 |
| M6 | Points are one byte. They are added to `$F024/$F025` (big-endian u16, `$F025` low) with `CLC/ADC`; the carry out of the high byte is dropped, so the sum wraps mod 65536. | static | dis E542-E551 |
| M7 | 187 entries with a nonzero type in the named locations of the 8 states (section 5). All 14 values or ranges that `turn.md` 4.4 names match; 0 mismatches. | static | `python3 -I /home/ubuntu/eos/p12-work/t1/decode.py` (decodes `kGameStates` bytes of `port/data/generated/records.hpp`) |

M7 by mission: Dry Dock 2 of 2, Mars Rescue 1 of 1, Lunar Base 4 of 4, Space
Colony 5 of 5, Search Life 2 of 2 (probes 10-20, stations 20-250). `turn.md`
does not list every entry: Mars Rescue and Lunar Base also have Low Earth
entries (class 1, 20; class 9, 50), Space Colony has Low Earth entries (class 1,
25; class 8, 25; class 9, 50). Research (d2 and d3) and Shuttle! have none.

## 3. Rules

### 3.1 State at the start of step 4

1. Step 1 clears, per player, `tries` and the two quotas and the far flag
   (`$E05C-$E06C`) every quarter (`$E17A-$E186`).
2. Step 2, for every station record with class (`+$A`) >= `$20` and class AND 2:
   station quota `$E064[o]` += 3, probe quota `$E068[o]` += 7, and if its planet
   is >= 4 then `$E06C[o]` = 1 (`$E1BA-$E1F2`). No name or completion test.
   Without such a station both quotas are 0, so only Earth entries can pay.

### 3.2 award(planet P, location L, entry e, owner o) (`$E465`)

1. Load planet record P (`11 00 P+1`, `$E477`), and use the 22 bytes of
   location L (`$E47C-$E48A`). Read class (e = 1-3 only), type n, points,
   claimed (`$E48B-$E4A9`).
2. Stop if n = 0 (`$E4B6`).
3. Stop if claimed AND mask[o] != 0 (`$E4B8-$E4BE`).
4. Stop if P >= 5 and `$E06C[o]` = 0 (`$E4C0-$E4CA`).
5. e = 0 (probe): if P != 2, stop if `$E068[o]` = 0, else take 1 from it
   (`$E4D1-$E4DD`). News code 4, d = o (`$E4E0-$E4E5`). Go to 9.
6. e = 1-3, required class c >= 7: station class (`+$A`) must equal c, and
   station `+$E` (quarters in flight) must be 0, and, unless c = 7, station
   `+$B` (complete) must be nonzero (`$E4EE-$E508`).
7. e = 1-3, c < 7: station class must be >= `$20` and class AND
   `$E0A2[c]` != 0 (`$E50A-$E514`). `$E0A2[0..6]` = `00 00 01 02 04 08 10`, so
   c = 2..6 tests bit c-2 and **c = 0 or 1 never passes**. No completion or
   flight test.
8. If P != 2, stop if `$E064[o]` = 0, else take 1 from it (`$E519-$E525`). News
   code 3, d = station record index (`$E528-$E52F`).
9. claimed = claimed OR mask[o] (`$E532-$E539`); load player o
   (`11 06`, `$E53D`); `mission_points` = (mission_points + points) mod 65536
   (`$E542-$E551`); store the player, then the planet record (`$E554-$E558`);
   queue news `62 code (P<<4|L) n d points` (`$E559`).

A quota is used only by a payment: every other test comes first.

### 3.3 Order (`$E561`)

1. Stations s = 127 down to 0 (`$E561-$E592`): if the name length `$F460` is not
   0, with o = `+$D`, P = `+$F`, L = `+$10`, run 3.2 for e = 3, then 2, then 1.
   Player 3's stations are therefore scored first and use their quota in this
   order.
2. Probes, records n = 0, 255, 254, ..., 1 (`$E594-$E5CD`):
   1. if byte 0 = `$64`, skip (`$E5A1-$E5A6`);
   2. o = byte 0; if byte 1 != 0, take 1 from it and, if it is still not 0,
      skip (`$E5A8-$E5B3`);
   3. run 3.2 with P = byte 2, L = byte 3, e = 0 (`$E5B5-$E5C1`);
   4. store the record (`12 02`, `$E5C4`).

   So a countdown of k >= 1 first scores at the k-th quarter end, and the record
   stays with countdown 0 and is tried again every quarter. A probe stopped by
   the quota or the far flag can pay later; the claimed bits stop a second
   payment to the same player.

### 3.4 Random draws

Steps 3.1-3.3 draw nothing. Each payment's op 62 does (`news.md` 2.2): none if
the queue is full; otherwise `rand(4)`, preceded by `rand(16)` if d = `$64`
(station record 100) and by `rand(8)` if points = `$64` (100 points). In those
two cases the news item, not the score, shows the drawn value.

## 4. Open

* `+7,+8`, `+13,+14`, `+19,+20` of a location entry: `64 00` in empty entries,
  other pairs (for example `0B 32`, `0B 64`) on some Search Life entries with
  250 points. `+21`: 0, 1, 3 or 7. Neither `$E465` nor the part of `$EE06` read
  uses them; meaning unknown.
* The Mercury record of every state holds the briefing text from `+$F8`, which
  is location 2 onwards of the entry table. Mercury has one named location, so
  the text is never scored; section 5 leaves out unnamed locations.
* The table of section 5 is the disk data. A Search Life game starts with other
  types and points: the mission load re-rolls them (section 6).
* Whether anything other than the quarter end frees a probe record is not
  known. The op 64 list at `$E306-$E455` of image `I45621164` only reads them.
* No run was made for sections 1-5; none of those rules is `observed`.

## 5. Entries with a nonzero type (M7)

Entry 0 is the probe entry and has no class. Disk values (before any re-roll).

| state | planet | location | entry | class | type | points |
| --- | --- | --- | --- | --- | --- | --- |
| d2 T05:S00 Dry Dock | Earth | 0 Low Earth | 1 | 1 | 66 | 20 |
| d2 T05:S00 Dry Dock | Earth | 0 Low Earth | 2 | 9 | 74 | 200 |
| d2 T0F:S00 Mars Rescue | Earth | 0 Low Earth | 1 | 1 | 66 | 20 |
| d2 T0F:S00 Mars Rescue | Earth | 0 Low Earth | 2 | 9 | 74 | 50 |
| d2 T0F:S00 Mars Rescue | Mars | 0 Mars | 1 | 8 | 73 | 250 |
| d2 T14:S00 Lunar Base | Earth | 0 Low Earth | 1 | 1 | 66 | 20 |
| d2 T14:S00 Lunar Base | Earth | 0 Low Earth | 2 | 9 | 74 | 50 |
| d2 T14:S00 Lunar Base | Earth | 3 The Moon | 0 | - | 53 | 20 |
| d2 T14:S00 Lunar Base | Earth | 3 The Moon | 1 | 20 | 75 | 250 |
| d2 T14:S00 Lunar Base | Earth | 3 The Moon | 2 | 19 | 75 | 225 |
| d2 T14:S00 Lunar Base | Earth | 3 The Moon | 3 | 10 | 75 | 200 |
| d2 T19:S00 Space Colony | Earth | 0 Low Earth | 1 | 1 | 66 | 25 |
| d2 T19:S00 Space Colony | Earth | 0 Low Earth | 2 | 8 | 73 | 25 |
| d2 T19:S00 Space Colony | Earth | 0 Low Earth | 3 | 9 | 74 | 50 |
| d2 T19:S00 Space Colony | Earth | 1 Lagrnge 1 | 1 | 12 | 77 | 150 |
| d2 T19:S00 Space Colony | Earth | 1 Lagrnge 1 | 2 | 13 | 78 | 150 |
| d2 T19:S00 Space Colony | Earth | 1 Lagrnge 1 | 3 | 14 | 79 | 250 |
| d2 T19:S00 Space Colony | Earth | 2 Lagrnge 2 | 1 | 11 | 76 | 100 |
| d2 T19:S00 Space Colony | Earth | 3 The Moon | 0 | - | 53 | 20 |
| d2 T19:S00 Space Colony | Earth | 3 The Moon | 1 | 20 | 75 | 75 |
| d2 T1E:S00 Search Life | Mercury | 0 Mercury | 0 | - | 49 | 20 |
| d2 T1E:S00 Search Life | Mercury | 0 Mercury | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Mercury | 0 Mercury | 2 | 6 | 52 | 40 |
| d2 T1E:S00 Search Life | Mercury | 0 Mercury | 3 | 15 | 50 | 30 |
| d2 T1E:S00 Search Life | Venus | 0 Venus | 0 | - | 6 | 10 |
| d2 T1E:S00 Search Life | Venus | 0 Venus | 1 | 4 | 17 | 150 |
| d2 T1E:S00 Search Life | Venus | 0 Venus | 2 | 2 | 2 | 30 |
| d2 T1E:S00 Search Life | Venus | 0 Venus | 3 | 15 | 36 | 50 |
| d2 T1E:S00 Search Life | Earth | 3 The Moon | 0 | - | 50 | 20 |
| d2 T1E:S00 Search Life | Earth | 3 The Moon | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Earth | 3 The Moon | 2 | 6 | 54 | 40 |
| d2 T1E:S00 Search Life | Earth | 3 The Moon | 3 | 15 | 51 | 30 |
| d2 T1E:S00 Search Life | Mars | 0 Mars | 0 | - | 17 | 20 |
| d2 T1E:S00 Search Life | Mars | 0 Mars | 1 | 10 | 21 | 250 |
| d2 T1E:S00 Search Life | Mars | 0 Mars | 2 | 4 | 19 | 150 |
| d2 T1E:S00 Search Life | Mars | 0 Mars | 3 | 15 | 18 | 50 |
| d2 T1E:S00 Search Life | Mars | 1 Phobos | 0 | - | 58 | 20 |
| d2 T1E:S00 Search Life | Mars | 1 Phobos | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Mars | 1 Phobos | 2 | 6 | 64 | 40 |
| d2 T1E:S00 Search Life | Mars | 1 Phobos | 3 | 15 | 59 | 30 |
| d2 T1E:S00 Search Life | Mars | 2 Deimos | 0 | - | 58 | 20 |
| d2 T1E:S00 Search Life | Mars | 2 Deimos | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Mars | 2 Deimos | 2 | 6 | 60 | 40 |
| d2 T1E:S00 Search Life | Mars | 2 Deimos | 3 | 15 | 58 | 30 |
| d2 T1E:S00 Search Life | Jupiter | 0 Jupiter | 0 | - | 38 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 0 Jupiter | 1 | 4 | 44 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 0 Jupiter | 2 | 2 | 3 | 30 |
| d2 T1E:S00 Search Life | Jupiter | 0 Jupiter | 3 | 15 | 40 | 50 |
| d2 T1E:S00 Search Life | Jupiter | 1 Almaltheo | 0 | - | 46 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 1 Almaltheo | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 1 Almaltheo | 2 | 6 | 50 | 40 |
| d2 T1E:S00 Search Life | Jupiter | 1 Almaltheo | 3 | 15 | 13 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 2 Io | 0 | - | 36 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 2 Io | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 2 Io | 2 | 2 | 12 | 30 |
| d2 T1E:S00 Search Life | Jupiter | 2 Io | 3 | 15 | 2 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 3 Europa | 0 | - | 28 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 3 Europa | 1 | 10 | 34 | 250 |
| d2 T1E:S00 Search Life | Jupiter | 3 Europa | 2 | 4 | 32 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 3 Europa | 3 | 15 | 30 | 50 |
| d2 T1E:S00 Search Life | Jupiter | 4 Ganymede | 0 | - | 28 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 4 Ganymede | 1 | 10 | 34 | 250 |
| d2 T1E:S00 Search Life | Jupiter | 4 Ganymede | 2 | 4 | 32 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 4 Ganymede | 3 | 15 | 30 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 5 Callisto | 0 | - | 58 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 5 Callisto | 1 | 4 | 26 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 5 Callisto | 2 | 6 | 62 | 40 |
| d2 T1E:S00 Search Life | Jupiter | 5 Callisto | 3 | 15 | 26 | 50 |
| d2 T1E:S00 Search Life | Jupiter | 6 Leda | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 6 Leda | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 6 Leda | 2 | 6 | 59 | 40 |
| d2 T1E:S00 Search Life | Jupiter | 6 Leda | 3 | 15 | 16 | 50 |
| d2 T1E:S00 Search Life | Jupiter | 7 Himalia | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 7 Himalia | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 7 Himalia | 2 | 6 | 59 | 40 |
| d2 T1E:S00 Search Life | Jupiter | 7 Himalia | 3 | 15 | 16 | 50 |
| d2 T1E:S00 Search Life | Jupiter | 8 Elara | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 8 Elara | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 8 Elara | 2 | 6 | 59 | 40 |
| d2 T1E:S00 Search Life | Jupiter | 8 Elara | 3 | 15 | 16 | 50 |
| d2 T1E:S00 Search Life | Jupiter | 9 Lysithea | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 9 Lysithea | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 9 Lysithea | 2 | 6 | 59 | 40 |
| d2 T1E:S00 Search Life | Jupiter | 9 Lysithea | 3 | 15 | 16 | 50 |
| d2 T1E:S00 Search Life | Jupiter | 10 Ananke | 0 | - | 17 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 10 Ananke | 1 | 10 | 20 | 250 |
| d2 T1E:S00 Search Life | Jupiter | 10 Ananke | 2 | 4 | 19 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 10 Ananke | 3 | 15 | 18 | 50 |
| d2 T1E:S00 Search Life | Jupiter | 11 Carme | 0 | - | 17 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 11 Carme | 1 | 10 | 20 | 250 |
| d2 T1E:S00 Search Life | Jupiter | 11 Carme | 2 | 4 | 19 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 11 Carme | 3 | 15 | 18 | 50 |
| d2 T1E:S00 Search Life | Jupiter | 12 Pasiphae | 0 | - | 17 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 12 Pasiphae | 1 | 10 | 20 | 250 |
| d2 T1E:S00 Search Life | Jupiter | 12 Pasiphae | 2 | 4 | 19 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 12 Pasiphae | 3 | 15 | 18 | 50 |
| d2 T1E:S00 Search Life | Jupiter | 13 Sinope | 0 | - | 17 | 20 |
| d2 T1E:S00 Search Life | Jupiter | 13 Sinope | 1 | 10 | 20 | 250 |
| d2 T1E:S00 Search Life | Jupiter | 13 Sinope | 2 | 4 | 19 | 150 |
| d2 T1E:S00 Search Life | Jupiter | 13 Sinope | 3 | 15 | 18 | 50 |
| d2 T1E:S00 Search Life | Saturn | 0 Saturn | 0 | - | 39 | 20 |
| d2 T1E:S00 Search Life | Saturn | 0 Saturn | 1 | 4 | 44 | 150 |
| d2 T1E:S00 Search Life | Saturn | 0 Saturn | 2 | 2 | 3 | 30 |
| d2 T1E:S00 Search Life | Saturn | 0 Saturn | 3 | 15 | 41 | 50 |
| d2 T1E:S00 Search Life | Saturn | 1 Janus | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Saturn | 1 Janus | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Saturn | 1 Janus | 2 | 6 | 52 | 40 |
| d2 T1E:S00 Search Life | Saturn | 1 Janus | 3 | 15 | 49 | 30 |
| d2 T1E:S00 Search Life | Saturn | 2 Mimas | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Saturn | 2 Mimas | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Saturn | 2 Mimas | 2 | 2 | 8 | 30 |
| d2 T1E:S00 Search Life | Saturn | 2 Mimas | 3 | 15 | 5 | 20 |
| d2 T1E:S00 Search Life | Saturn | 3 Enceladus | 0 | - | 28 | 20 |
| d2 T1E:S00 Search Life | Saturn | 3 Enceladus | 1 | 10 | 32 | 250 |
| d2 T1E:S00 Search Life | Saturn | 3 Enceladus | 2 | 4 | 31 | 150 |
| d2 T1E:S00 Search Life | Saturn | 3 Enceladus | 3 | 15 | 29 | 50 |
| d2 T1E:S00 Search Life | Saturn | 4 Tethys | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Saturn | 4 Tethys | 1 | 4 | 26 | 150 |
| d2 T1E:S00 Search Life | Saturn | 4 Tethys | 2 | 2 | 13 | 30 |
| d2 T1E:S00 Search Life | Saturn | 4 Tethys | 3 | 15 | 1 | 20 |
| d2 T1E:S00 Search Life | Saturn | 5 Dione | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Saturn | 5 Dione | 1 | 4 | 26 | 150 |
| d2 T1E:S00 Search Life | Saturn | 5 Dione | 2 | 2 | 9 | 30 |
| d2 T1E:S00 Search Life | Saturn | 5 Dione | 3 | 15 | 18 | 50 |
| d2 T1E:S00 Search Life | Saturn | 6 Rhea | 0 | - | 17 | 20 |
| d2 T1E:S00 Search Life | Saturn | 6 Rhea | 1 | 10 | 20 | 250 |
| d2 T1E:S00 Search Life | Saturn | 6 Rhea | 2 | 4 | 19 | 150 |
| d2 T1E:S00 Search Life | Saturn | 6 Rhea | 3 | 15 | 18 | 50 |
| d2 T1E:S00 Search Life | Saturn | 7 Titan | 0 | - | 18 | 20 |
| d2 T1E:S00 Search Life | Saturn | 7 Titan | 1 | 10 | 24 | 250 |
| d2 T1E:S00 Search Life | Saturn | 7 Titan | 2 | 4 | 22 | 150 |
| d2 T1E:S00 Search Life | Saturn | 7 Titan | 3 | 15 | 20 | 50 |
| d2 T1E:S00 Search Life | Saturn | 8 Hyperion | 0 | - | 58 | 20 |
| d2 T1E:S00 Search Life | Saturn | 8 Hyperion | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Saturn | 8 Hyperion | 2 | 6 | 61 | 40 |
| d2 T1E:S00 Search Life | Saturn | 8 Hyperion | 3 | 15 | 60 | 30 |
| d2 T1E:S00 Search Life | Saturn | 9 Iapetus | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Saturn | 9 Iapetus | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Saturn | 9 Iapetus | 2 | 2 | 13 | 30 |
| d2 T1E:S00 Search Life | Saturn | 9 Iapetus | 3 | 15 | 1 | 20 |
| d2 T1E:S00 Search Life | Saturn | 10 Phoebe | 0 | - | 58 | 20 |
| d2 T1E:S00 Search Life | Saturn | 10 Phoebe | 1 | 4 | 26 | 150 |
| d2 T1E:S00 Search Life | Saturn | 10 Phoebe | 2 | 6 | 64 | 40 |
| d2 T1E:S00 Search Life | Saturn | 10 Phoebe | 3 | 15 | 61 | 30 |
| d2 T1E:S00 Search Life | Uranus | 0 Uranus | 0 | - | 38 | 20 |
| d2 T1E:S00 Search Life | Uranus | 0 Uranus | 1 | 4 | 42 | 150 |
| d2 T1E:S00 Search Life | Uranus | 0 Uranus | 2 | 2 | 7 | 30 |
| d2 T1E:S00 Search Life | Uranus | 0 Uranus | 3 | 15 | 40 | 50 |
| d2 T1E:S00 Search Life | Uranus | 1 Miranda | 0 | - | 28 | 20 |
| d2 T1E:S00 Search Life | Uranus | 1 Miranda | 1 | 10 | 32 | 250 |
| d2 T1E:S00 Search Life | Uranus | 1 Miranda | 2 | 4 | 30 | 150 |
| d2 T1E:S00 Search Life | Uranus | 1 Miranda | 3 | 15 | 31 | 50 |
| d2 T1E:S00 Search Life | Uranus | 2 Ariel | 0 | - | 57 | 20 |
| d2 T1E:S00 Search Life | Uranus | 2 Ariel | 1 | 4 | 26 | 150 |
| d2 T1E:S00 Search Life | Uranus | 2 Ariel | 2 | 6 | 59 | 40 |
| d2 T1E:S00 Search Life | Uranus | 2 Ariel | 3 | 15 | 58 | 30 |
| d2 T1E:S00 Search Life | Uranus | 3 Umbriel | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Uranus | 3 Umbriel | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Uranus | 3 Umbriel | 2 | 2 | 9 | 30 |
| d2 T1E:S00 Search Life | Uranus | 3 Umbriel | 3 | 15 | 26 | 50 |
| d2 T1E:S00 Search Life | Uranus | 4 Titania | 0 | - | 16 | 20 |
| d2 T1E:S00 Search Life | Uranus | 4 Titania | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Uranus | 4 Titania | 2 | 2 | 10 | 30 |
| d2 T1E:S00 Search Life | Uranus | 4 Titania | 3 | 15 | 1 | 20 |
| d2 T1E:S00 Search Life | Uranus | 5 Oberon | 0 | - | 18 | 20 |
| d2 T1E:S00 Search Life | Uranus | 5 Oberon | 1 | 10 | 20 | 250 |
| d2 T1E:S00 Search Life | Uranus | 5 Oberon | 2 | 4 | 19 | 150 |
| d2 T1E:S00 Search Life | Uranus | 5 Oberon | 3 | 15 | 18 | 50 |
| d2 T1E:S00 Search Life | Neptune | 0 Neptune | 0 | - | 39 | 20 |
| d2 T1E:S00 Search Life | Neptune | 0 Neptune | 1 | 4 | 42 | 150 |
| d2 T1E:S00 Search Life | Neptune | 0 Neptune | 2 | 2 | 10 | 30 |
| d2 T1E:S00 Search Life | Neptune | 0 Neptune | 3 | 15 | 40 | 50 |
| d2 T1E:S00 Search Life | Neptune | 1 Triton | 0 | - | 19 | 20 |
| d2 T1E:S00 Search Life | Neptune | 1 Triton | 1 | 10 | 24 | 250 |
| d2 T1E:S00 Search Life | Neptune | 1 Triton | 2 | 4 | 22 | 150 |
| d2 T1E:S00 Search Life | Neptune | 1 Triton | 3 | 15 | 20 | 50 |
| d2 T1E:S00 Search Life | Neptune | 2 Nereid | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Neptune | 2 Nereid | 1 | 4 | 26 | 150 |
| d2 T1E:S00 Search Life | Neptune | 2 Nereid | 2 | 6 | 57 | 40 |
| d2 T1E:S00 Search Life | Neptune | 2 Nereid | 3 | 15 | 56 | 30 |
| d2 T1E:S00 Search Life | Pluto | 0 Pluto | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Pluto | 0 Pluto | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Pluto | 0 Pluto | 2 | 2 | 11 | 30 |
| d2 T1E:S00 Search Life | Pluto | 0 Pluto | 3 | 15 | 26 | 50 |
| d2 T1E:S00 Search Life | Pluto | 1 Charon | 0 | - | 26 | 20 |
| d2 T1E:S00 Search Life | Pluto | 1 Charon | 1 | 4 | 16 | 150 |
| d2 T1E:S00 Search Life | Pluto | 1 Charon | 3 | 15 | 26 | 50 |

## 6. Search Life re-roll (`$EE06`, P12 T20)

Confidence `observed` for the rule, the order and the draw count: a replay and
the root state m06 agree with it (evidence at the end). Listing: `python3
tools/re/view.py dis --image /home/ubuntu/eos/p6-work/work/I0b784e8d --from
EE06 --to EEC1 --ops decoded/eos/kb/ops.tsv`; tables: `view.py hex --image
<same> --region hi --range 0040-00BF` (`$E040-$E0BF`). The listing of image
`I2a3cfbf8` differs only in the self-modified bytes `$EE0E` and `$EE5F`.

1. The mission load calls `$EE06` only if `$401A AND 8` is not 0
   (`$EADB-$EAE2`); of the 7 d2 missions only Search Life has it (flags `0BEF`).
2. Planet records 8..0 (Pluto first): `$EE0E` counts 9..1 as the operand of
   `11 00` (`$EE06-$EE0F`, `$EEB9-$EEBE`); each record is stored with `12 00`
   after its locations (`$EEB5-$EEB8`).
3. In a planet, locations 13..0, named or not (`$EE10-$EE22`, pointer table
   `$E080`, `$EEAD-$EEB2`).
4. At each location the cap `$E0AC` is set to 9 (`$EE24-$EE26`).
5. In a location, entries 1, 2, 3, then 0 (the probe entry): `$E0AA` counts 3..0
   into the offsets `$E09C` = `00 0F 09 03`; an offset other than 0 is stepped
   past the class byte (`$EE31-$EE36`).
6. An entry is re-rolled only if `$0F <= type <= $2C` (`$EE42-$EE4B`). With x =
   type - `$0F`: `v = rand($E040[x] + 1)` (`$EE4D-$EE60`); `$E040[x]` = x mod 10
   for x = 0..29, so the bound is 1..10 (a bound of 1 still draws).
7. `v = min(v, cap)`, then `cap = v` (`$EE61-$EE6D`): later entries of the same
   location cannot draw above an earlier one.
8. New type = `$E060[x] + v`; `$E060` holds `$0F`, `$19`, `$23` for the three
   groups of ten, so the type stays in its group (`$EE76-$EE7A`).
9. New points = the low byte of `(points / 10) * (v + 1)`: the points byte is
   loaded, divided by 10 with the remainder dropped, then multiplied (`2C A2 E0
   00`, `2B 0000000A`, `2D A6 E0 00 02`, `2E A2 E0 00`; `$E0A6` = v + 1,
   `$EE70-$EE73`). 8 bits do not overflow for points up to 255.
10. Only the type and points bytes are written (`$EE91-$EEA3`); class and
    claimed bytes stay.

Draws of the mission load: one per re-rolled entry (120 on the disk's records),
with nothing between them. No draw of the load comes before; the generator
there holds what the key polls and earlier screens left. The next draws are `$6F
= rand(90)` (`$EAE9`) and the 16 of op 55, technologies 15..0.

Evidence of the run: `rerun.py --kb decoded/eos/kb --a2run $A2
d1=$IMG/d1_boot.dsk d2=$IMG/d2_archive.dsk d3=$IMG/d3_mission.dsk eos_menu_6 --
--probe=/home/ubuntu/eos/p12-work/t20/load.probe --probe-out=OUT` (a probe at
`$A9C5` printing the call number, `$E0/$E1`, `$A9B9-$A9BD` and the bound of
every call but the key polls; scratch, not committed). Calls 459-578 are all at
`$EE5B`, with the bounds in the order above; the state before call 459 is
`94 69 87 D3 E3` (458 draws from the initial state), call 579 is at `$EAE9` with
state `A8 8E 72 BB 5B`, and 580-595 are op 55. The root state m06 (p6
`x/states/8.a2st`, `$A9B9-$A9BD` = `54 FF 5D 69 FD`, 740 draws) has `$6F` =
`$0C`, which is that `rand(90)`; its planet records (`$4200 + $200n`) differ from
the disk's in 203 bytes, all type or points bytes of re-rolled entries: 118 of
the 504 entries differ. A search over generator positions 0-65999
(`/home/ubuntu/eos/p12-work/t20/prove.py`) matches all entries at position 458
only. The port's check is `checks/q_search_life.cpp`.
