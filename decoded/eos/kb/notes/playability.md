# Playability

## Supported session

The supported session is a cold launch through the EA/EOS splash, opening
animation, colour/monochrome television question, Start A.., New Game, one of
seven missions, four player human/computer choices, mission profile, the first
human turn, one rule action, Next Quarter/news, save and restart, Old Game, and
mission end.

## Route coverage

* `screens.tsv`: 44 rows (43 observed, 1 inferred), counted with
  `python3 csv.DictReader` over all records.
* `keys.tsv`: 42 rows, of which 40 are selectable screen rows; the remaining
  two global rows are the television C/B question and Return/G step selection.
  Counted over all records with `python3 csv.DictReader`.
* `ui-routes.tsv`: 274 records, covering the maximum selectable-cell
  inventory. The two `keys.tsv` rows for screen 47/slot 7 share the same
  three cells and therefore one route set; 147 records are explicitly blocked.
  Counts are checked by
  parsing `ui-routes.tsv` and grouping `screen`, `slot` and `cell`.
* Implemented rows: 127. Blocked rows: 147.

## Gaps

* `blocked:placement-outcome` — hypothesis; evidence
  `keys.tsv:41/s10` and `scenes-start.md` placement note: the selected grid
  outcome is not understood for every square.
* `blocked:mission-disk-creation` — inferred; evidence
  `keys.tsv:5C/s8/c0`: Make M-Disk is selected but its routine is not read.
* `blocked:trade-module-choice` — hypothesis; evidence
  `keys.tsv:6A/s7/c0` and `6A/s7/c1`: the two-choice layout and action were
  not exercised or drawn in the recordings.

## P10 T8 real-GUI attempt (2026-12-19)

* Launched `/home/ubuntu/eos/apple2tc/cmake-build-debug/decoded/eos/port/eos-modern`
  in the `:0` GUI with `EOS_SAVE_DIR=/tmp/eos-p10-t8-save`. The window was
  560x384; the X11 display was 3840x2160 at 59.98 Hz.
* Direct capture of the live window showed an `OPENING` frame on black, then
  black frames. The EA/EOS splash, B/C question, title/menu, and Players/Main
  screen were not observed.
* Tried XTest keyboard input `C`, `Return`, `C`, then sent one direct X11 `C`
  event. The X11 input focus remained PointerRoot (`XGetInputFocus` returned
  `0x0`); no selectable route or stable response to the inputs was observed.
  No human/physical keyboard was available in this session.
* No new-game setup, rule action, quarter advance, save, Old Game continuation,
  or second display-mode session was completed. No save file was found under
  `/tmp/eos-p10-t8-save`; no changed game state was measured.
* **P10 remains open.** A human/physical-keyboard GUI session is required to
  confirm selectable startup, gameplay, save/restart, and the second display
  mode. No conclusion about later screens or game visuals is supported by this
  attempt.

## Manual route

`C`, `Return` (New Game), `Return` (mission 0), choose each of the four player
rows, choose `New Player` for the human slots or `Computer` for computer slots,
enter the first human turn, select one supported P9 action, `Next Quarter`,
`Save Game`, exit/restart, choose `Old Game`, then continue until mission end.
