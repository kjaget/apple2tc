# EOS: exploration coverage in the knowledge base (P6 T11, T13)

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
* Roots before the unreached screens (P6 T13, `$WORK/xs`): T11 found that `keys.tsv`
  screens 44, 6A, 6B and 6E were not reached. A root is saved at a wait and is
  after the draw of the screen that follows that wait, so the new roots are the
  last wait before the first `D OP 00` whose next key is at least 20 polls ahead
  (T3's rule), in `explore-roots.tsv` (comment "wait before OP"): `s44` (`eos_menu_2`,
  count 441, stamp 434159, node 1, 28,414 frames), `s6E` (`eos_menu_2`, count
  501, stamp 435989, node 2, 30,698 frames) and `s6B` (`eos_menu_0`, the first
  mission recording that draws 6B, count 554, stamp 426800, node 3, 28,412
  frames). Restore identity (T6 step 2): `differ 0` over 81, 21 and 81
  checkpoints. Observed. No root for 6A: no recording draws it.
  Same round command as the normal exploration. 3 rounds (`s` rows of
  `explore-rounds.tsv`): round 1 5,005 runs, 6,612 new code keys, 3,300 nodes, 2
  timeouts; round 2 454 new over 6,612, 6,363 nodes, 16 timeouts (0.3 %); round 3
  162 new over 7,066, 9,110 nodes, 0 timeouts. 7,228 code keys, 15,015 runs, 0
  fails. Stopped after round 3 as the plan says (round 3 was still 2.3 % of the
  set, so the stop is the round limit, not the 1 % rule). Its code set is
  separate from `x` and `f`. Observed.
* T13 projection and collect: 312 runs with `new_code > 0` (`explore.tsv` set
  `s`, recording ids `s-ROOT-RUN`); `images.tsv` 32,974 -> 37,729 rows. One
  `coverage.py collect -j 16` on a copy in 3 min 21 s:
  `collect: 36472 images, 0 projected bytes, 0 unprojected claimed bytes,
  5116637 transformed bytes`. Copy check (`$WORK/t11/copycheck.py`): 230,321 old
  expanded bytes, 233,712 new, 0 lost, 0 flags dropped; claims 13,188 old, 13,188
  new, 0 gone. `classify`: 0 sectors changed. Observed.
* Projection (T11): `images.py build` on all 1,438 runs with `new_code > 0` (795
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

| Measure | Before | After T11 | After T13 |
| --- | --- | --- | --- |
| `coverage.py report` d1 `code` | 24,333 | 24,333 | 24,333 |
| `coverage.py report` d3 `code` | 14,393 | 14,393 | 14,393 |
| `access.tsv` rows | 50,789 | 74,035 | 87,494 |
| `claims.tsv` rows | 13,188 | 13,188 | 13,188 |
| `oplists.tsv` disk-located rows whose BRK byte has `X` | 152 | 225 | 235 |
| Executed bytes (bytes with `X` in `access.tsv`), d1 | 4,986 | 5,344 (+358) | 5,410 (+66) |
| Executed bytes (bytes with `X` in `access.tsv`), d3 | 1,512 | 2,146 (+634) | 2,210 (+64) |
| Executed bytes, d2 | none | none | none |

T13 numbers (`access.tsv` rows 87,494; BRK count with `$WORK/t11/brkcount.py`:
436 disk-located rows, 235 with an executed BRK byte, 4 at offset `00`; executed
bytes counted from `access.tsv` by me) are observed. Claims did not change in T13
either.

T11's executed-byte counts are the coordinator's, from `$WORK/t11b/kb-pre/access.tsv`
and `$WORK/t11b/full/access.tsv`; the new-bytes split below is checked by me.

The `report` `code` counts (d1, d3) did not move because they come from claims
(`reach.py` code-obs), and the explored images add no claims: `claims.tsv` is
unchanged. The new `X` flags are on bytes that already have a non-code claim.
Checked: of the 992 bytes that gained `X` (d1 358, d3 634), all 358 on d1 and
590 of 634 on d3 have a claim of another kind in `claims.tsv`; the other 44 on
d3 have no claim. None of the new bytes has a `code` claim. Observed. Four disk-located
rows have offset `00` (BRK in the previous sector) and are not counted in
either column. Observed.

## 3. Screens (`notes/screens.md` section 6 is the recordings' list)

Exploration drew 30 screen ops (`D` lines in `$WORK/x/out` and `$WORK/xf/out`;
T11). The 8 recordings drew 32. Union: 35. P6 T13 (`$WORK/xs`, `D OP 00` lines
over `$WORK/xs/out`) draws 34 ops; those not drawn by `x` or `xf` are `44`, `53`,
`57`, `5D`, `6A`, `6B`, `6C`, `6E`. Observed. Draws in `xs`: `44` 10 run outputs, `6B` 20, `6E`
26, `6A` 58. `6A` is therefore drawn for the first time (no recording draws it).
Of the 26 screen ops in `keys.tsv`, exploration (`x`, `xf`, `xs`) now draws all but
`33`, `34`, `5B` and `61` (see below; the list is `keys.tsv` column 1 against the
`D OP 00` lines of the three sets). Observed.

* Drawn only by exploration (not in the recordings' 32): `36`, `38`, `51`.
  Observed. `36` is in 16 normal and 8 forced run outputs; its shallowest
  new-code run is `x-m06-761` (path `13.13.74.74.13.13`, 6 keys). `38` is in 2
  normal run outputs (`x-m00-19493`, path `13.13.77.13.74.13`, 6 keys). `51` is
  in 6 normal run outputs (`x-m00-19500`, path `13.13.77.13.74.13.13`, 7 keys).
  These are the two P4 unread-list ops `36` and `38` drawn for the first time.
* Drawn only by the recordings: `3E`, `44`, `5B`, `6B`, `6E`. Observed. From
  `screens.md` section 6: `44` and `6E` are drawn in the recordings of `m2` only,
  `6B` in all seven mission roots, `3E` and `5B` in all eight. Exploration
  reaches `5B` as a handler (see below) but has no `D 5B` line. The cause is
  resolved in the next paragraph.
* Reached by exploration as handlers but never drawn as `D OP 00`: `33`, `34`,
  `61`. `screens.probe` prints `S SLOT CELL OP` for every op-08 selection, so
  these ops run when selected even though no `D` line is printed. Observed by
  `grep` (counts of `S` lines, field 4, over `$WORK/x/out` and `$WORK/xf/out`):
  `33` 32 (normal) and 4 (forced), `34` 32 and 4, `61` 18 and 26. `5B` 272
  (normal), 0 forced. Command: `cat $WORK/x/out/*.txt | awk '$1=="S"{print $4}' | grep -cx 5B`.
  The `5B` draw is not missing: the `main` root's saved state is taken at the
  `5B` wait, after `5B` was drawn, and a root is not a run, so that draw is in no
  run output. This is the coordinator's reading of the state save, not checked
  by me against the root file. Observed for the `S` counts, `hypothesis` for the
  save point.
* T11: never reached by exploration (in `keys.tsv` but neither `D` nor `S` in any
  output): `44`, `6A`, `6B`, `6E`. T13 reaches all four from the new roots
  (`S` lines over `xs/out`: `44` 20, `6A` 22, `6B` 24, `6E` 120). Observed by the same grep. `44`, `6B` and
  `6E` are drawn in the recordings (above), so they are not missing from the
  game, only from exploration. `6A` is never drawn in the recordings either
  (`screens.md` line 142: "never drawn").
* After T13 never drawn by anything: `43`, `69`, `6D`, `70`-`77` (`5D` and `6C`
  are drawn in `xs`, and `53`, `57` too; they are not in `keys.tsv`). Before T13 the
  list was:
  `43`, `5D`, `69`, `6C`, `6D`, `70`-`77` (P4's unread
  list, none of them in `keys.tsv`). Observed for the outputs; whether these are
  screen ops at all is `hypothesis`. Deepest node that came closest: not
  recorded, because `screens.probe` prints only drawn ops. Explored nodes reach
  depth 30, the `--max-depth` limit (90 nodes of `$WORK/x`; `explore.tsv` has
  new-code runs with 30-key paths, e.g. `x` run 4257 from `m01`); no screen
  state for the never-drawn ops was written.
* P4's unread list: `6F` is already drawn (recordings and exploration); `36` and
  `38` are now drawn by exploration; the rest stay undrawn.

## 4. What forced roots added

* Code: 5 code keys are in `$WORK/xf` and not in `$WORK/x`: `00FC:000007`,
  `A7A8:600100`, `A9B8:601AC9`, `A9B8:60FD02`, `E81A:000000`. Observed (keys
  compared on the `key` column of both `code.tsv` files).
* Screens: forced runs drew no screen op that normal exploration did not draw.
  The forced set (22 ops) is a subset of the normal set (30). Observed.

## 5. Open questions

* Resolved (section 3): `D 5B` is absent from exploration output because the
  `main` root's saved state is taken at the `5B` wait, after the draw, and a root
  is not a run. Exploration still reaches `5B` as a handler (272 `S` lines).
  The save-point reading is the coordinator's and is not checked against the root
  file.
* `44`, `6B`, `6E` (and `6A`) are now reached from roots at the wait before each
  draw. The recordings reach them only after 441 (`s44`), 501 (`s6E`) and 554
  (`s6B`) key lines (`explore-roots.tsv` `count`), while explored nodes stop at
  depth 30, the `--max-depth` limit (`nodes.tsv` of `$WORK/x` and `$WORK/xf`:
  largest `depth` 30); observed. That the T6 roots did not reach them because
  the routes are longer than 30 keys is a `hypothesis`; the code that leads to
  them is not read.
* Still open: `33`, `34`, `61` run only as handlers and `5B` is drawn only before
  the `main` root, so criterion 5(a) stays unmet for those four.
* The 4 BRK bytes at offset `00` (previous sector) are not counted; they need a
  sector-order lookup.
* The 5 forced-only code keys: which op or routine each belongs to, not yet read.
* Whether `43`, `5D`, `69`, `6C`, `6D`, `70`-`77` are screen ops that the game
  draws at all (`hypothesis`: no route in the explored space reaches them).
  `33`, `34`, `61` are reached as handlers, so they are not in this list. `6A`
  is never drawn in the recordings and is not reached by exploration either.
