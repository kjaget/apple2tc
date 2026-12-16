# EOS: exploration coverage in the knowledge base (P6 T11)

Every number is observed in a run of the tools named here. `$WORK` is
`/home/ubuntu/eos/p6-work`; `KB` is `decoded/eos/kb`. The rows of
`explore.tsv` carry `explore:<root>:<path>` as their provenance.

## 1. What was run

* Normal exploration (`$WORK/x`): 8 roots (`main`, `m00`-`m06`, from
  `explore-roots.tsv`), 5 rounds (`explore-rounds.tsv`), 25,025 runs (5,005 a
  round), 12,684 nodes, 8,748 code keys, 26 timeouts, 0 fails. Budgets:
  `--runs 5000` a round, `--max-frames 12000`, `-j 4`. Keys J I K M Return G W
  (74 73 75 77 13 71 87). Round 5 added 38 keys over 8,710 (under 1 %), so the
  run stopped there. Observed.
* Exclusions: `ckpt-exclude.tsv` (7 ranges) and `explore-exclude.tsv` (6 zero
  page ranges: `$0034`, `$0040`, `$0048`, `$004E`, `$0058`, `$00C0`, with the
  reasons in the file: op-routine pointer and draw scratch, rewritten before
  they are read). `screens.probe` was appended to every
  run; it prints `D OP ARG` for screen ops with argument `00`, `S SLOT CELL OP`
  for op-08 selections, and `C n polls pc` checkpoints. The top bar `39` is
  drawn after every screen. Observed.
* Forced exploration (`$WORK/xf`): 39 forced roots from `forces.tsv` (9 force
  definitions): `cash_large_p1`..`p4` and `cash_large_cur` on each mission root
  `m00`-`m06` (35), and `last_quarter` on `m00`, `m02`, `m03`, `m06` (4). 2
  rounds, 10,010 runs, 5,830 nodes, 6,969 code keys, 0 timeouts. Round 2 added
  29 keys over 6,940. Its code set is separate from `$WORK/x`: its `new_code`
  counts against an empty set. Forced runs go into this coverage only, never to
  `apple2tc --run-data`. Observed.
* Projection: `images.py build` on all 1,438 runs with `new_code > 0` (795
  normal, 643 forced), run one at a time (about 0.02 s a run, about 5 minutes for
  all). `images.tsv` went from 437 to 32,974 rows. Recording ids are `x-ROOT-RUN`
  and `f-ROOT-RUN`. Observed.
* `coverage.py collect` ran once, with `coverage.py collect -j 16` (P6 T11b)
  in 3 min 12 s, on a copy of the knowledge base. The copy gave
  `collect: 32022 images, 0 projected bytes, 0 unprojected claimed bytes,
  4719353 transformed bytes`. Its `access.tsv` and `claims.tsv` were copied
  into `KB`. A first serial pass on a copy was killed by an out-of-memory
  restart and is not used. `coverage.py classify --kb` then changed 0 sectors.
  Observed.
* Copy check (per byte, `$WORK/t11/copycheck.py`): the old `access.tsv` had
  216,335 expanded bytes, the new one 230,321; 0 bytes lost, 0 flags dropped.
  Old `claims.tsv` 13,188 rows, 0 gone. Observed.

## 2. Numbers before and after

| Measure | Before | After |
| --- | --- | --- |
| `coverage.py report` d1 `code` | 24,333 | 24,333 |
| `coverage.py report` d3 `code` | 14,393 | 14,393 |
| `access.tsv` rows | 50,789 | 74,035 |
| `claims.tsv` rows | 13,188 | 13,188 |
| `oplists.tsv` disk-located rows whose BRK byte has `X` | 152 | 225 |

The `report` counts for d1 and d2 and d3 (claimed, unclaimed, classes) did not
change; the new flags are on bytes that were already claimed. Four disk-located
rows have offset `00` (BRK in the previous sector) and are not counted in
either column. Observed.

## 3. Screens (`notes/screens.md` section 6 is the recordings' list)

Exploration drew 30 screen ops (`D` lines in `$WORK/x/out` and `$WORK/xf/out`).
The 8 recordings drew 32. Union: 35.

* Drawn only by exploration (not in the recordings' 32): `36`, `38`, `51`.
  Observed. `36` is in 16 normal and 8 forced run outputs; its shallowest
  new-code run is `x-m06-761` (path `13.13.74.74.13.13`, 6 keys). `38` is in 2
  normal run outputs (`x-m00-19493`, path `13.13.77.13.74.13`, 6 keys). `51` is
  in 6 normal run outputs (`x-m00-19500`, path `13.13.77.13.74.13.13`, 7 keys).
  These are the two P4 unread-list ops `36` and `38` drawn for the first time.
* Drawn only by the recordings: `3E`, `44`, `5B`, `6B`, `6E`. Observed. `5B` is
  the Start screen (the first wait of the `main` root in `screens.md`, D 5B 00
  in the `eos` recording) but no exploration output contains `D 5B`. The cause is
  open (see 5).
* Never drawn by either: `33`, `34`, `61`, `6A` (listed in `keys.tsv`), and of
  P4's unread list `43`, `5D`, `69`, `6C`, `6D`, `70`-`77`. Observed for the
  outputs; whether these are screen ops at all is `hypothesis`. Deepest node
  that came closest: not recorded, because `screens.probe` prints only drawn
  ops. The deepest explored node was at depth 16 (`f`, `m06-cash_large_p1`,
  path of 16 keys), which drew `36`; no screen state for the never-drawn ops was
  written.
* P4's unread list: `6F` is already drawn (recordings and exploration); `36` and
  `38` are now drawn by exploration; the rest stay undrawn.

## 4. What forced roots added

* Code: 5 code keys are in `$WORK/xf` and not in `$WORK/x`: `00FC:000007`,
  `A7A8:600100`, `A9B8:601AC9`, `A9B8:60FD02`, `E81A:000000`. Observed (keys
  compared on the `key` column of both `code.tsv` files).
* Screens: forced runs drew no screen op that normal exploration did not draw.
  The forced set (22 ops) is a subset of the normal set (30). Observed.

## 5. Open questions

* Why `D 5B` (the Start screen, drawn in all 8 recordings) is absent from
  every exploration output, although the `main` root starts from power-on.
  Not resolved; the probe output of a `main` run should be checked first.
* The 4 BRK bytes at offset `00` (previous sector) are not counted; they need a
  sector-order lookup.
* The 5 forced-only code keys: which op or routine each belongs to, not yet read.
* Whether `33`, `34`, `61`, `6A`, `43`, `5D`, `69`, `6C`, `6D`, `70`-`77` are
  screen ops that the game draws at all (`hypothesis`: no route in the
  explored space reaches them).
