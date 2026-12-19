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

## Manual route

`C`, `Return` (New Game), `Return` (mission 0), choose each of the four player
rows, choose `New Player` for the human slots or `Computer` for computer slots,
enter the first human turn, select one supported P9 action, `Next Quarter`,
`Save Game`, exit/restart, choose `Old Game`, then continue until mission end.
