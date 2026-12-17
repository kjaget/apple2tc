# EOS: where the game files and the manual disagree

Status: P3 (T17b), 2026-12-15. Later phases add rows to this note.

**The disk is what the game uses; the manual (`eos.pdf`) is not the authority.**
Wherever a value, a name or a text on the disks differs from the manual, the
disk value is the one that applies to the game, and the one to put into any
decompiled or re-implemented code. The manual is useful for names and meaning
(it is how the module columns were identified), but it was written from a
design, was set from OCR-able scans of a printed booklet, and, as the table
shows, is wrong in places. Do not "correct" a disk value to the manual.

Method: every row below was measured from the disk images
(`/home/ubuntu/eos/EOS_Crack/d*.dsk`, `check-disks.sh` for the hashes) and from
the manual page images (`pdftoppm -r 150`), not from the OCR text alone (the OCR
has errors such as `21 .O` for `21.0`). "PDF page" is the page of `eos.pdf`;
the printed page number is one lower. Disk coordinates are `disk:track:sector:offset`
(`notes/data.md` section 1 for the record layout). Numbers in the module record
are big-endian and scaled by 10: `00 00 00 B4` is 180, shown as 18.0.

## 1. Values in the game's data

The module records are the same in d3 and in the d2 records 0-4 (Research, Dry
Dock, Shuttle!, Mars Rescue, Lunar Base); the five first rows hold in **all
seven** d2 records and in d3 (measured: every record compared with the manual's
Appendix A, 39 modules x 7 columns).

| # | What | Disk coordinate (d3) | Disk value | Manual value | Manual page | See it again | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | Life B, Cost To Buy | `d3:01:05:1C` (module 4, field `cost`) | 18.0 (`00 00 00 B4`) | 16.0 | PDF p.10 (Appendix A) | `records.py show --at d3:01:05:00 --stride 64 --count 1 --struct module` | measured |
| 2 | Long Connector, Cost To Buy | `d3:01:06:1C` (module 8) | 8.0 (`00 00 00 50`) | 6.0 | PDF p.10 | `records.py show --at d3:01:06:00 ...` | measured |
| 3 | Chemical Lab, Base Charge | `d3:01:06:E8` (module 11, field `base_charge`) | 18.0 (`00 00 00 B4`) | 16.0 | PDF p.10 | `records.py show --at d3:01:06:C0 ...` | measured |
| 4 | Settlement Life, Power | `d3:01:0B:55` (module 29, field `power`) | -10 (`F6`) | +10 | PDF p.11 | `records.py show --at d3:01:0B:40 ...` | measured |
| 5 | Mass Driver, Cost To Op | `d3:01:0C:20` (module 32, field `op_cost`) | 8.0 (`00 00 00 50`) | 6.0 | PDF p.11 | `records.py show --at d3:01:0C:00 ...` | measured |
| 6 | Space Hospital, Cost To Buy and Base Charge | `d2:1A:0A:DC` and `:E8` (record 5, Space Colony); `d2:1F:0A:DC` and `:E8` (record 6, Search Life) | 90.0 and 160.0 | 60.0 and 100.0 (the disk has 60.0 and 100.0 in d3 and in d2 records 0-4, so the manual describes the other five missions) | PDF p.11 | the same `records.py show` at module 27 (`d2:1A:0A:C0`, `d2:1F:0A:C0`) | measured |
| 7 | Probe | `d3:01:0D:C0` (module 39, the 40th slot) | a module slot named `Probe` with all fields | not in Appendix A (39 modules) | PDF p.10-11 (Appendix A lists 39 module types) | `records.py show --at d3:01:0D:C0 ...` | measured |

All command lines take `--kb decoded/eos/kb` and the `d1= d2= d3=` image paths;
the field names are those of `structs.tsv` (struct `module`). Rows 1-5 come from
T17; row 6 is the difference T17 listed as "a different cost and base charge in
records 5 and 6" and compared here with the manual; row 7 is new (the manual's Appendix A has no Probe, which the disk has as slot 39).

The manual's footnote says the costs change during the game. These rows are the
*initial* values stored on disk; whether the game changes them in a running
game was not tested (hypothesis for the footnote, nothing measured).

## 2. Texts and names

| # | What | Disk | Manual | Manual page | See it again | Status |
| --- | --- | --- | --- | --- | --- | --- |
| 8 | Research mission, end date | `d2:03:0C:B5` (`...most technology points by Spring 1998 declared winner.`; also d3 T14 S04, which holds a copy at RAM `$E4B5`) | "by the beginning of the Spring 1996" (all missions begin in Spring 1996 and Research lasts 8 quarters, so the disk's 1998 is the consistent date: the manual has a typo) | PDF p.13 (printed 12, Appendix D) | `xxd -s $((0x3000+0xCB5)) -l 80 d2_archive.dsk`; render the page | measured (disk text, page image); the typo reading is inferred |
| 9 | Mars Rescue, starting cash | `d2:12:0C:EB` (`Each Space Director has been given 1000mcr to speed the rescue.`) | "1000 credits" | PDF p.13 | `xxd -s $((0x12000+0xCEB)) -l 60 d2_archive.dsk` | measured. The game's unit is `mcr`; the manual says credits. Cash on disk is `2710` (10000 = 1000.0 with the scale 10) in this record, as in the manual |
| 10 | Mission texts in general | the seven `*`-delimited briefings at d2 T03, T08, T0D, T12, T17, T1C, T21 S0C | Appendix D describes the same seven missions in other words ("The Federation recommends that a Space Hospital be built in Mars Orbit by Fall 1999", the manual: "must be built") | PDF p.13 | `strings.tsv` rows of those sectors | measured (wording only; the dates of Shuttle! (Spring 2000), Mars Rescue (Fall 1999) and the ten years of Search Life agree) |

## 3. What the manual does not say, and the disk holds

Not differences as such, but things to know when the manual is silent
(measured on disk, meaning as in `notes/data.md`):

* The module record has a **crew** byte (`12`) that is not a manual column.
* The per-technology byte at `$2C` of each technology record (`notes/data.md`
  1.3): a share or weight that adds up to 100. The manual does not mention it.
* The mission header (`d3:00:00:00`) has a disk-type tag `EOS` plus a letter at
  `40-43`: `EOSM` on d3 (the mission disk) and `EOS7` in every d2 record (the
  archive). See `notes/data.md` section 4.
* Technology bytes `1A-1B` of each technology record are a number near 10,000
  that differs between d3 and d2 (zero in d2) and is drawn at random each time
  a mission disk is made (`notes/data.md` section 4).

## 4. Corrections to earlier notes (not the manual)

These are not manual differences; they are places where an earlier note of this
knowledge base disagrees with the disk. Listed here so that all the disk-versus-text
conflicts are in one place.

| # | Earlier claim | What the disk shows | Status |
| --- | --- | --- | --- |
| a | P2 `notes/code-map.md` section 4: the byte at offset `$2C` of each 64-byte record is "a status field" of the d2 record, one byte per 64 | It belongs to the **technology** records (`d2:02:02:00 + 64n + 2C`, 16 per mission), and is not a module byte (the module bytes at `2C-2F` never change in any image) | measured (T17) |
| b | T17, `notes/data.md` 1.3: the disk value is `20`, `5` or `2` "(Search Life)" | By the track of the record (`d2:20:02:2C` is the Search Life record): Research `14` (20), Dry Dock `05`, Shuttle! `14`, Mars Rescue `05`, Lunar Base `05`, Space Colony `02` (all 16 bytes), and **Search Life `02 0A 05 02 0A 02 05 05 05 19 05 05 0A 02 02 05`**, which is exactly the table that the program has in memory whichever mission was loaded. So the table in memory is the Search Life record's values (the sum 100 is unchanged) | measured (T17b: `python3` over the seven d2 records at `0x2200+64n+0x2C` of each 4-track record) |
| c | T17, `notes/data.md` 1.3 and `structs.tsv`: the mission-header u32 at `18` is "a target score" (204, 495, ...) | The program packs the Goodies toggles into header bytes `1A-1B` when it saves (`$EC27`: `$401B` = flags `$1A`,`$19`,`$16`; `$401A` = flag `$1D`) and unpacks them when it starts a mission or loads a game (`$EC06`, called from `$E9B3` and, inside the mission-disk routine, `$EAD5`). So bits 0, 1 and 4 of `1B` and bit 1 of `1A` are flags the program rewrites; the "target score" reading of the whole u32 does not account for that (the other bits of `1B` are not used by that code) | measured (code, `notes/data.md` section 4); the original meaning of the other bytes is open |

## 5. P7

Rows from the P7 readers' section 5 (`notes/turn.md`, `notes/construction.md`, `notes/activities.md`). The other readers (`finance`, `setup`, `services`, `storage`) have no row. Disk coordinates as the reader notes give them (RAM address in the named image where stated).

| # | What | Disk coordinate | Disk value | Manual value | Manual page | See it again | Status |
| --- | --- | --- | --- | --- | --- | --- | --- |
| turn T1 | Running out of money (HT8) | `d3:10:0D:A1` ($EDA1) | negative cash moves to the loan (+$1E), cash 0, loan grows 10 %/quarter; no bankruptcy test | "out of money", heads for bankruptcy | PDF p. 4, 14 | `view.py dis --image I00847f99 --from EDA1 --to EDD7` | read |
| turn T2 | Who is winning (HT10) | `d1:0F:08:4B` ($B74B) | rank by Tech + Mission points in every mission | technology points in Research and Shuttle! | PDF p. 7, 13 | `view.py dis --image I00549b52 --from B74B --to B7B7` | read |
| turn T3 | Win in Dry Dock, Lunar Base, Space Colony, Mars Rescue (HT11) | `d1:0F:09:89` ($B689); d2 `05:00:3C` | at the quarter end after Mission >= 200 / 250 / 800 with the best total; Mars Rescue only at quarter 14, VICTORY! if Mission >= 300 | first to complete the station wins at once | PDF p. 13 | B74B and `view.py dis --image I00456853 --from B689 --to B6B2` | read |
| turn T4 | Income Summary lines (HT5) | `d1` op 57 ($DDD9 bank 2) | 9 values, including Expected and Actual Earnings, Cash To Loan | four things | PDF p. 3 | `view.py dis --image I105bc615 --bank 2 --from DDD9 --to DEB6` | read |
| construction C1 | Trans Base class threshold | `$D701-$D70C` in `I0039ceb5` bank 1 | 3 x Shuttle Ports + Space Tugs >= 7 (2 ports + 1 tug qualify) | 3 Shuttle Ports or 7 Space Tugs | PDF p.12 | `view.py dis --image $IMGDIR/I0039ceb5 --bank 1 --from D69B --to D736 --symbols $WORK/t10/syms/I0039ceb5.txt --ops $KB/ops.tsv` | code (T12) |
| construction C2 | Space Colony requirement | `$E2FF-$E309` in `Ic15f17bb`; table `$E09A`+14 and `$E07E` in `I09e8d57b` | 100 cargo modules and 40 ore | Appendix B: 100 modules, 40 tons; chapter 2: 100 ore, 40 modules | PDF p.9, 12 | `view.py dis --image $IMGDIR/Ic15f17bb --from E290 --to E33F --ops $KB/ops.tsv` | code (T12): chapter 2 is wrong |
| construction C3 | What counts toward a class | `$D6A7-$D6BB` | only modules not Inactive | modules (no state mentioned) | PDF p.12 | same command, `--from D69B` | code (T12) |
| construction C4 | Class 2 | `$D6C1-$D6CC` | any non-Cargoliner station with at least one module | Command plus Logistics | PDF p.12 | same | code (T12); other code that sets `$F46A` was not read |
| construction C5 | Six-module station excess power | module table values in `d3` (power Station Power +35, Life A -5, Galley & Gym -10) | 20 | 15 | PDF p.4 | `records.py show --at d3:01:04:00 --stride 64 --count 9 --struct module` | computed from the table; the manual's six modules may differ |
| construction C6 | Class change: Class 1 | `$923E` table | `$F46A` is recomputed from the modules at each draw of op 41, so a class chosen in op 35 can be replaced by the computed one | choice by the player | PDF p.12 | hypothesis only, see section 6 | open |
| activities 1 | Ad strength limit | op 68, `$EAED` / `$EB05` | the buying player's byte is capped at `$C8` (200) per technology and starts at 50; the others floor at 0; no 50 limit per purchase | an ad cannot move a player's use by more than 50% | PDF p.5 | `view.py dis --image I8fde9f5b --from EA27 --to EB45 --symbols syms/I3799688e.txt` | code-read; only a difference if the byte is the use percentage (open) |
| activities 2 | Probe limit | op 64 `$E300-$E31C` | no Com Base or probe count test: only a free record among 256 and cash >= 40.0 | a Com Base handles 7 probes | PDF p.13 | `view.py dis --image I45621164 --from E291 --to E4C6` | code-read (the limit may be applied elsewhere) |
