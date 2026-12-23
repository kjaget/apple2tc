# EOS: the computer player, op 5E (P12 T3)

## 1. Summary

Op `5E n` (`play_computer_player`, `d3:13:05:C4`, `$E5C4`, overlay `I022a732b`) plays one
player of type (+$26) 3 or more at the quarter end ([`turn.md`](turn.md) 4.1 step 1). It adds
500 in quarter 1, builds one station from one of 8 fixed module plans, moves commerce and
research cells by a per-quarter percentage, sets the charges and research goals of modules
9-26 and adds 7 % to the cash. The plans, decoded for both technology tables, are in
[`../port-data/computer-plans.tsv`](../port-data/computer-plans.tsv) (table `a` 830 rows,
table `b` 894 rows).

Screens (not ported): the player name with "is building his station.." and the station
screen (op 41) while modules are placed; "is changing status on modules.." with each
station screen; then "Module Summary for <name>" (`$E90E`: per module 9-27 the name, the
modules in commerce, charge, modules in research, Enh/Brk). Delays between them are plain
loops of A x 65536 passes (`$E8FB`, A = 2, 4, 8) and draw no random numbers.

## 2. Answers

Commands are `python3 tools/re/view.py dis --image I022a732b` (the image is in the P6 work
directory) with the range shown; numbers D1-D8 are used again in section 3.

| # | range |
| --- | --- |
| D1 | `--from E685 --to E73E` |
| D2 | `--from E776 --to E815` |
| D3 | `--from E643 --to E6DB` |
| D4 | `--from E710 --to E737` |
| D5 | `--from E784 --to E7FA` |
| D6 | `--from E818 --to E8CF` |
| D7 | `--from E8DB --to E8F9` |
| D8 | `--from E64F --to E683` |

The run evidence is the P6 explore states `271.a2st` (before) and `5087.a2st` (after one
Next Quarter; `routines.tsv` row `d3:13:05:C4`), RAM read from the `RAM ` section.

| Q | answer | confidence | evidence |
| --- | --- | --- | --- |
| C1 | Tables `a` (`d3:13:01:58`) = 2 0 7 1 1 1 0 0 7 3 2 2 3 1 3 2, `b` (`:68`) = 3 1 0 6 6 6 4 4 0 5 4 4 5 7 5 4 (index t, value = plan). Plan pointers `$E5AB`: E1B9 E225 E28B E2F3 E34B E3C7 E427 E4A1. Modules per plan 0-7: 53 50 51 43 61 47 60 69, all in 0-26; cost 11770 12020 12880 10560 12430 9880 11980 13000 tenths. In all 8 plans: 0 cells outside 0-143, 0 repeated cells, and, with the modules' tiles and the rotation formulas of `$D43E-$D487`, 0 tiles outside the grid and 0 overlaps | static | D1; d3 track $13 sectors 1-5 equal the RAM pages E1-E5 of the image; module records `d3:01:04:00` |
| C2 | The table is `$E178 + quarter_no`: indexes 0-64 (`$E178-$E1B8`): 0-5: 0; 6, 7, 8: 10, 30, 101; 9-12: 0; 13-16: 10, 30, 50, 101; 17-20: 30; 21-48: 40; 49-64: 70. Plan 0 starts at `$E1B9`, so quarter 65 and later read plan bytes (65: `$C8`, 66: `$10`, ...) up to `$E277` at quarter 255 | static | D2; `view.py hex --image I022a732b --region hi --range 0150-01C3` |
| C3 | Header written: +0..+5 name (length 5, `E`, space, `'1'+player`, `0`, `'0'+slot`), +8 plan, +9 step, +$D owner, +$F = 2. Body written: grid and state of each placed cell only. The class +$A is not written by 5E, but op 41's draw (`BRK 41 00`, after each module) recomputes it: `$20` OR the group bits. Not written: +6, +7, +$B, +$C, +$E, fuel, footprint filler cells | observed | D3, D4, D8; `view.py dis --image I0039ceb5 --bank 1 --from D338 --to D376` and `--image I00980901 --bank 1 --from D69B --to D736`; state 5087 header of record 0: `05 45 20 31 30 30 00 00 07 14 20 00 00 00 00 02 00 00 00 00` |
| C4 | State = (`$10` if m >= 9, else 0) OR rotation. This agrees with [`construction.md`](construction.md) (R2, R4; low bits rotation, high nibble use state): 0 = Research or Support, `$10` = Commerce, `$20` = Inactive. Two differences from a human placement: the module is active at once (a human's kind 1/2 module starts Inactive), and only the anchor cell is filled. No plan has m above 26 | static | D4; 10 cells of state 5087 row 0 equal plan 7 modules 0-9 with these states |
| C5 | Stations in slot order, stopping at the first with step byte 0 (any nonzero step counts, `$FF` too); cells 143 down to 0; only 9 <= m <= 26; `rand(100)` for each such cell, whatever its state; other m draw nothing | static | D2, D5 |
| C6 | Section 3, step 5. All 18 charges of state 5087 equal the formula with r in 0-9 and the generator's own r (C8); all 18 goals are 1. c = 0 gives a quotient of `$FFFFFFFF`; with the disk technology ids every module 9-26 has c = 1-3, so it does not happen | observed (c = 0: static) | D6; `view.py dis --image Icf9ed653 --from A8FE --to A94A`; technology ids `d3:02:02:00` +$3C |
| C7 | Cash is u32be (player +$12). Quarter 1: +500, wraps mod 2^32. Purchase test: (cash - cost) signed, bit 31 set means stop. End: cash * 107 mod 2^32, then unsigned / 100. The product wraps only above 40,139,881 tenths | static | D1, D7; `view.py dis --image I022a732b --from E5E8 --to E5FC`; `--image Icf9ed653 --from A8BC --to A94A` |
| C8 | Section 3, "Random draws". In state 271, the generator run from `$A9B9` gives, in 22 draws: t0 = 12; three `rand(100)` (the three commerce-kind cells); 18 `rand(10)` matching the 18 charges. No other draw by op 5E | observed | generator `view.py dis --image Icf9ed653 --from A9C5 --to AA2B` (entry carry 0), one match in 300,000 draws |

## 3. Rules

All arithmetic is unsigned 32-bit integer with truncating division unless said.
`rand(c)` = step the generator (`$A9C5`), then (first four state bytes, big-endian, mod
10000) * c / 10000.

1. Entry (`$E5C4-$E5FC`): store work records 1, 3, 6, 7, 8; load player n. Type (+$26)
   < 3: return (`$E5DE`). If quarter_no = 1: cash += 500 (`$E5E8`).
2. Choose the station (`$E60E-$E62A`): slots 0-31 of the player in order; take the first
   whose step byte (+9) has bit 7 clear. None: go to step 3f without building.
3. Build (`$E62D-$E73E`):
   a. Load the slot's header and body (`$E632`).
   b. Step != 0: continue at 3e (`$E63B`).
   c. New station. t0 = `rand(16)` (`$E643`). For t = t0, t0+1, .. mod 16 (`$E64F-$E683`):
      d = value_now(t) - value_prev(t) (signed). Accept the first t with d >= 0 and
      value_now - 2100 >= 0. If none is accepted, t = t0, but d is the one of the last
      technology tested (t0 - 1 mod 16).
   d. plan = table `a`[t] if d is even, else table `b`[t] (`$E685`). Set step = 0,
      owner n, planet 2, name `E <'1'+n>0<'0'+slot>` (`$E691-$E6BE`; slot 10 and up give
      the characters after `9`).
   e. Loop (`$E6C0-$E73E`): entry at byte offset `step` of the plan. `$FF`: step = `$FF`,
      go to 3f. Else m = b0 AND $3F, rotation = b0 >> 6, cell = b1. If cash - cost(m) is
      negative (signed), go to 3f. Else cash -= cost, grid[cell] = m, state[cell] =
      (`$10` if m >= 9) OR rotation, module_count[m] += 1 (the active count, +$28),
      step += 2 (a byte), redraw (class recompute), repeat.
   f. Store player, header, body (`$E741`).

   No technology, connection, Command/Logistics, crew or support test is made, no licence
   is paid and `$920C` is not used. One station is worked on per quarter. A plan that
   stops for money continues at its step in a later quarter; an unpaid first module
   leaves step 0, so the next quarter chooses t and plan again. The quarter that writes
   `$FF` starts no second station.

   Step byte quirk (`$E61B`, BPL): after 64 modules step is >= `$80`, so the station is
   skipped from the next quarter on. Only plan 7 (69 modules) is long enough: its
   modules 64-68 are built only if paid in the same quarter as module 63 or before.

   The port deliberately differs here (user decision 2026-12-21, D6): only the `$FF` end
   mark finishes a station, so modules 64-68 can be built in later quarters.
   The computer never looks at the Shuttles rule (static, `$E62D-$E73E`). The port
   deliberately differs here (user decision, 2026-12-23): in a Rebalanced game with
   Shuttles on a computer places only ready modules and loads the next ones of its plan a
   quarter ahead. Each computer that loads looks at the schedule once in its turn, and that
   look adds its own flights (`activities.md` R7; `port-gaps.md`, "the computer players obey
   the shuttle rule").
4. Status change (`$E761-$E815`): for slots 0, 1, .. while step != 0 (at most 32). Load
   the station; for cell = 143 down to 0 with m = grid[cell] in 9..26: r = `rand(100)`;
   v = byte at `$E178 + quarter_no`; "hit" = bit 7 of ((r - v) AND $FF) is set (for
   v <= 101 this is r < v).
   * hit and state AND $F0 != 0: state = state AND $0F, research_count[m] += 1.
   * not hit and state AND $F0 = 0: state = state OR $10, research_count[m] -= 1.

   research_count is u16be (+$106 + 2m). Then store player, header, body and redraw
   (class recompute). A station built this quarter is included.

   The port deliberately differs here (user decision 2026-12-21, D6): the table has
   quarters 0-64, and from quarter 65 on the port uses the entry of quarter 64 (70).
5. Charges (`$E818-$E8CF`): for m = 9..26:
   * S = 0, c = 0. For t = 15 down to 0, for each of the four ids at technology +$3C
     equal to m (from the last id to the first): S += value_now(t) * 1000 / 2000, c += 1.
   * q = S / c (c = 0: q = `$FFFFFFFF`; all products mod 2^32).
   * charge[m] = q * base_charge(m) * (100 + `rand(10)`) / 100000, stored as u32be at
     player +$1BC + 4m. base_charge is module record +$28.
   * research_goal[m] (+$1AF + m) = 1 if the low byte of research_count[m] < 5, else 2.
6. Module summary, then cash = cash * 107 / 100 and store the player (`$E8D2-$E8F6`).

The class recompute (op 41 draw, `$D33F-$D376`, `$D69B-$D736`) runs when the old class is
below 8 or at least `$20`, and writes only if some cell holds a module and the class is not 7.
It is construction.md R5.

Random draws of one call, in order:

1. `rand(16)`, only when the chosen station has step 0 (even if no module is then paid).
2. `rand(100)` for every cell with m in 9..26: stations in slot order, cells 143..0.
3. `rand(10)` once for each m = 9..26 (18 draws).

This corrects [`turn.md`](turn.md) 4.2 and 4.7 in two points: `rand(100)` is drawn for
research cells too, not only commerce cells; and the class byte is set, by op 41's redraw.

## 4. Open

* The research/commerce moves of step 4 were not seen run: at quarter 1 the odds are 0
  and every cell was commerce.
* With all 32 slots skipped, `$E741` stores the header and body buffers without loading
  them in this call, to the records last selected. Not reached in any run; a port can
  ignore it.
* Whether a later rule changes the technology ids (so that c = 0 could happen) was not
  searched. The seven d2 archive copies of the ids equal d3's.
* The body of an unused station slot is not cleared by op 5E. The `d3` image has non-empty
  grids in body rows 0, 1 and 32 although all 128 headers are zero; in state 271 the
  resident rows 0-7 are empty. Where the bodies are cleared was not read.
* The port decides how to hold computer modules (anchor only in the original). The plans'
  footprints do not overlap, so filling footprints is consistent with them.
