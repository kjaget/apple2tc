# P16: the art review fixes, done twice (Opus and Fable), for a comparison

Status (2026-12-23): written at Kevin's request after the art review of the same day. Closed 2026-12-24, one small question open (Q3), see "Run state". Kevin asked for the fixes to be
done once by Opus at effort xhigh and once by Fable at effort xhigh, and to compare the two results, for the modules and for the
cargo-built stations.

The review is in `decoded/eos/port/GRAPHICS.md`, section "Review of the pictures in the game (2026-12-23)": each finding with a
recommended fix. This phase gives the same tasks, with the same words, to two arms. Each arm works on its own branch and never sees
the other. A last task draws both results beside today's pictures. Kevin chooses; one more task takes the choice into the working
branch.

**This plan is for the coordinator and for review. Subagents do not read it.** The coordinator gives each subagent section 2, its own
task section and the format sections its **Reads:** line names.

Kevin's answers of 2026-12-23:

* **The scale target** of section 3.4 is approximate: about 12 to 15 m for each cell, for the six pictures in orbit. "This is a game,
  not hard scifi": a picture should be plausible, and a stretch for artistic reasons is no great matter. It goes against "much larger"
  of 2026-12-22; the comparison shows today's pictures beside both arms, so "base" stays a choice.
* **The Jupiter Explorer stays as it is:** an homage to Discovery.
* **Colours** can be revised in a separate step, if needed. This phase is a first pass over the overall scale and the faults of the
  review. It changes no colour of `style()` and leaves the review's finding "Colours that can be confused" alone.

Still open, **when it starts.** The plan assumes: after P15 is closed, because the machine's limit is 3 subagents at once and P14 and
P15 use it. Earlier only if Kevin stops the other run for the time.

## 0. What shapes this phase

* **All the art is code.** `art/round3/render.py` (1,383 lines) draws the 39 modules; `art/stations/render.py` (1,962 lines) draws the
  ten stations and uses the modules' parts (`port`, `kit`, `lamps`, `cupola`, `dish`). So in each arm the module tasks come first.
  `art/round1/render.py` is the renderer under both; no task changes it.
* **Measured on 2026-12-23**, each in a scope: all modules 23 s and 1.5 GB; one station by name (four stages) 3.0 GB; all ten stations
  61 s and 8.9 GB, which is over the usual 8G scope. `art/round3/render.py` with an OUTDIR fails in its last step (`sheet()` looks for
  `round1/` beside OUTDIR), after it has written the sprites.
* **Checks that exist.** `art/check_ports.py RAM art/round3/sprites` prints `324 sprites, 2376 edges, 0 bad` today. `art/pack.py`
  records the cells each sprite draws on (alpha over .05 at 64 px), and the check `ui_module_art` compares them with the module's
  footprint in the game.
* **The generated pictures are in git** and weigh 28 MB for each version (`frontend/art/*.png`). The arms therefore commit code only.
  Their pictures are made again from the code for the comparison, outside git. Only the chosen result is committed, once.
* **Both arms can be compared only if they are equal in everything but the model:** the same base commit, the same task text, the same
  checks, no word from one arm to the other.

## 1. Tasks at a glance

| Task | What | Model | Needs | Wave |
| --- | --- | --- | --- | --- |
| T1 | The comparison tool, the cell check, today's pictures as the base | sonnet | T0 | 1, alone |
| T2, T3 | Modules: faces, dishes, state lights | A: opus, xhigh; B: fable, xhigh | T1 | 2 |
| T4, T5 | Modules: the redraws (two labs, four cargo modules) | as above | T2, T3 | 3 |
| T6, T7 | Stations: scale and shared parts | as above | T4, T5 | 4 |
| T8, T9 | Stations: Catcher and Space Colony | as above | T6, T7 | 5 |
| T10, T11 | Stations: the other six | as above | T8, T9 | 6 |
| T12 | Both arms rendered, checked, built, and laid beside the base | sonnet | T10, T11 | 7, alone |
| | **Stop: Kevin compares and chooses (section 3.5)** | | | |
| T13 | The choice taken into the working branch, GRAPHICS.md | sonnet | Kevin's answer | 8 |
| T15 | Kevin's window note: five modules (added after Q2) | opus, xhigh | T13 | 9 |
| T16 | Kevin's crane note on the Moon stations, Dry Dock's ship from 75% (added after Q2) | opus, xhigh | T13 | 9 |
| T14 | Six modules the review did not name, fixed once (added after T2/T3, Q1) | opus, xhigh | T15 | 10, alone |
| T17 | Before-and-after sheets of all that came after T13, the built game (added after Q2) | sonnet | T14, T16 | 11, alone |

The odd task of each pair is arm A, the even one arm B.

Why these models. T2-T11 are the subject of the phase: Kevin asked on 2026-12-23 for Opus at xhigh and Fable at xhigh, so pass both the
model and `effort: xhigh` in the Agent call (Fable costs more than the coordinator's own model; that is asked for too). T1 designs a
small tool inside a fixed format, T12 runs fixed commands but must judge a failed build, T13 edits a document from reports: sonnet.

For the coordinator:

* **T0, yours.** Check that this plan and the review in `GRAPHICS.md` are committed on the working branch; if `git status` shows either
  as changed, stop and ask. No other coordinator's wave may be running. Make `$WORK` = `/home/ubuntu/eos/p16-work` with `ram.sh` and
  `suite.sh` copied from the last phase's work directory. `$WORK/ram.sh` must print 30 or more.
* **Places** are in section 3.1. T1 runs in the base worktree: `git worktree add -b p16-base /home/ubuntu/eos/p16-wt/base HEAD`. After
  T1, cherry-pick its commit onto the working branch, then make the arms from it:
  `git worktree add -b p16-a /home/ubuntu/eos/p16-wt/a p16-base` and the same for `b`.
* **An arm's tasks all run in the arm's worktree, one after the other, and commit on its branch.** No worktree for each task, no
  cherry-pick, no merge into the working branch before T13. Call the prompt script with `--worktree /home/ubuntu/eos/p16-wt/a --branch
  p16-a` (or `b`).
* **Pair headings carry no model**, so the script prints `unknown`: take model and effort from the table above.
* **Equal prompts.** Build both prompts of a pair from the same section. The facts file of a task holds three lines and nothing else:
  the task number, `arm = a` (or `b`) and `$WORK/<arm>/t<n>`. Give the attribution line of the model that does the task. Pass nothing
  from one arm to the other, and no hint of your own. Launch both tasks of a pair in one message.
* **Checking a report.** The commit changes only the one `render.py` the task names. Run `check_ports.py` and `check_cells.py` yourself
  after a module task (seconds). Do not judge the pictures and do not ask for a better one: Kevin compares what each arm made.
* **When a task stops or fails.** Start it once more with the same prompt, after `git reset --hard` of the arm to its last good commit,
  and note it in Run state. If it fails again, mark it failed for that arm and go on with the arm's next task: the comparison then shows
  what is missing. A stop of one arm never holds the other arm back for more than its own wave.
* **Memory.** At most 3 subagents at once; this plan never needs more than 2. Run `$WORK/ram.sh` before each wave. T12 runs alone: it
  uses a 12G scope for the full station render.
* **No suite in waves 1 to 7:** the working branch gets nothing but T1's two Python tools. After T13, and again after T14, run the suite once, as usual.
* **The stop after T12.** End with the path of `$WORK/compare/index.html`, the two lines of numbers T12 reports, any task marked failed
  or run twice, and the answer form of section 3.5.
* **After T13 and T14:** remove the worktrees. Keep the branches `p16-a` and `p16-b` until Kevin says they can go.

* **T14 to T17, one worktree each** from the working branch's tip: `/home/ubuntu/eos/p16-wt/t<n>`, branch `p16-t<n>`. T15 and T14 change the
  same `art/round3/render.py`, so T14 starts after T15 is merged. T16 changes only `art/stations/render.py` and packs only the stations'
  pictures, so it runs beside T15. Both write in `GRAPHICS.md`: keep both parts when merging.

## 2. Rules (given to every subagent)

1. Work only in your worktree. Stage only the files your task names. Never use `git add -A`, `git add .` or `git commit -a`. Run
   `git status --short` before committing. Commit messages: `eos art: <what> (P16 T<n>)`.
2. Change only the file or files your task names, all under `decoded/eos/port/art/`. Never change `art/round1/render.py`, `art/pack.py`,
   `art/pack_stations.py`, `art/check_ports.py` or any C++ file. If a finding cannot be fixed without one of these, leave the finding
   and say so in your report.
3. Every pixel comes from the code. Python 3 with numpy and Pillow, as the art tools use. No file from outside, no network, no image
   model. A render gives the same bytes when run twice: any random number has a fixed seed.
4. The style is settled (`GRAPHICS.md`, "Round 2 style" and "Round 3 changes"). Do not change `style()`, `LAMP`, the band colours, the
   docking port or the sun at the upper left, unless your task names it.
5. What must stay as it is. Modules: the keys and numbers in `MODULES`, the states, the 324 sprites and their names, the cells each
   sprite draws on, the place of every docking port. Stations: the keys and classes in `STATIONS`, four stages each, 768 x 768 px, the
   file names, and the `step()` order unless your task changes a stage.
6. Memory: run every Python command inside `systemd-run --user --scope -q -p MemoryMax=8G -p MemorySwapMax=0 <command>`, one at a time.
   Modules: `python3 art/round3/render.py` with no argument, from `$PORT` (23 s; with an OUTDIR it fails). Stations: one station for each
   run, into your scratch directory: `python3 art/stations/render.py $WORK/art/stations <name>` (3 GB); `$WORK/art` is then an art
   directory for `compare.py`. Never the station render without a name:
   it needs 8.9 GB. A command that dies with no output has hit the cap: report it, never raise the cap.
7. Look at what you draw. Read the PNG files with the Read tool, at 2x or more (cut and enlarge with Pillow into `$WORK`): a module at
   128 px for each cell, then at 64 and 34 px, the sizes in the game, in every state and in two rotations; a station at 768 px, all four
   stages. For each finding of your task, see that it is gone. Then look for new faults of the same kinds: a face (two round things side
   by side, an eye over a row of lights), a thing that cannot work in a vacuum or in free fall, two viewpoints in one picture, a detail
   that says the wrong size.
8. Read only the files and sections in your **Reads:** line, the functions you change and the ones they call. Never read `docs/plans/`.
   Another agent does the same task in another worktree. Do not look at its work: under `/home/ubuntu/eos/p16-wt/` read only your own
   worktree and `base`; under `/home/ubuntu/eos/p16-work/` only your own directory and `base`; and no other `p16-` branch.
9. Rendering rewrites pictures that are in git (`art/round3/modules.png`, `art/round3/station-*.png`, `art/stations/stations.png`,
   `art/stations/stages.png`). Leave them changed in the worktree. Never stage a PNG file, unless your task says that it stages PNG files.
10. The "Fix:" text of a finding is a recommendation. Another way is fine when it removes the finding and the checks pass; say what you
    did. Fix what your task lists and nothing else. Do not launch subagents. Do not build the program, unless your task says so.
11. Stop and report instead of improvising when a named check fails for a reason outside your change, or when you would have to change a
    file rule 2 forbids for more than one finding.
12. Paths: `$ROOT` = your worktree root; `$PORT` = `$ROOT/decoded/eos/port`; `$WORK` = your scratch directory from the facts (never
    committed); `RAM` = `/home/ubuntu/eos/p6-work/work/I00249dee.ram`; base pictures: section 3.1 where your task reads it. In your
    report give one line for each finding (fixed as recommended, fixed another way and how, or left and why), the result line of each
    check, the path of your before-and-after sheets, and the commit.

## 3. Formats

### 3.1 Places

| What | Where |
| --- | --- |
| Base: today's code with the tools of T1, branch `p16-base` | `/home/ubuntu/eos/p16-wt/base` |
| Base pictures (written by T1, never changed after) | `/home/ubuntu/eos/p16-wt/base/decoded/eos/port/art`, called `$BASE` |
| Arm A, branch `p16-a`; arm B, branch `p16-b` | `/home/ubuntu/eos/p16-wt/a`, `/home/ubuntu/eos/p16-wt/b` |
| Scratch of a task | `/home/ubuntu/eos/p16-work/<arm>/t<n>` (`base/t1`, `a/t2`, ...) |
| The comparison (T12) | `/home/ubuntu/eos/p16-work/compare` |

An "art directory" is a port's `art` directory after both renders: it holds `round3/sprites/*.png` (128 px for each cell, 324 files),
`round3/small/*.png`, `round3/station-64px.png` and `stations/pictures/*.png` (40 files).

### 3.2 `art/compare.py`

`python3 art/compare.py --out DIR --label NAME=ARTDIR [--label NAME=ARTDIR ...] [--only modules|stations]`

Two or three labels; the first is the reference. Each picture is laid on the game's background (14, 18, 30), with the label over its
column. A picture missing in one art directory gives an empty place with "missing". It writes into DIR, the same bytes on each run:

* `modules-<nn>.png`: pages at most 1,800 px wide. A block for each module in the order of its number, with its name; in the block a row
  for each state; in the row, for each label, the unturned sprite at 128 px for each cell, and beside it the same at 64 px (the file in
  `round3/small/`) and at 34 px (Lanczos from the 64 px file).
* `rotations-<nn>.png`: for each module, its first state: the four rotations at 64 px for each cell (Lanczos), for each label.
* `grid.png`: `round3/station-64px.png` of each label, side by side.
* `station-<key>-<stage>.png`, 40 files, stage `25`, `50`, `75` or `100`: the labels' pictures side by side at 768 px.
* `stations.png`: a row for each station: the complete picture of each label at 384 px.
* `diff.tsv`: a header, then a row for each sprite and each station picture, sorted by name: `picture`, then for each label after the
  first the mean absolute difference from the reference over all four channels, 0 to 255 with two decimals; `missing` if a file is.
* `index.html`: every PNG above in this order under a heading, by relative path, at its own size.

### 3.3 `art/check_cells.py`

`python3 art/check_cells.py BASE_SPRITES SPRITES` compares two `round3/sprites` directories. For each `*-r[0-3].png` it finds the cells
(128 px squares) that hold a pixel with alpha over 12 of 255. It prints `BAD <file> <what>` for a file that is missing, extra, of
another size or with other cells, then `<n> sprites, <k> changed`, and exits 1 if k is not 0.

### 3.4 The size the stations are drawn at

The module grid is about 10 m for each cell: the Shuttle (37 m) is 3.8 cells long. In a station picture a cell is 64 px, as on the grid.

* **The three Moon pictures and the Jupiter Explorer keep their scale:** about 10 m for each cell (the lander is 9 m).
* **The six pictures in orbit** (Space Hospital, Dry Dock, Catcher, Materials Plant, Fabrication Plant, Space Colony) are drawn today
  at 20 to 30 m for each cell. The target is about 12 to 15 m. The numbers below are a guide, not a rule: this is a game, not hard
  science fiction (Kevin, 2026-12-23). A picture must be plausible. Where it has to stretch a little to look right, let it, and say
  in your report where and why.

| Thing | Today | Target, about |
| --- | --- | --- |
| A lit window (`decked()`: `hw`, `hh` are half sizes) | .034 x .048 cells | about .065 x .09 cells (4 x 6 px) |
| Rows of windows, one deck apart (3.5 m) | .15 cells apart | .25 cells apart or more |
| Rows of windows on one hull | up to 12 | about half of today's, in bands of at most two |
| The scale tug, an 11 m craft (`tug()`) | .3 to .6 cells long | .75 to .9 cells long |
| Craft in a hangar | 4 m pods | the same craft as the tug |
| Tanks, silos, girders, nets, mast ends | some have windows | no windows: nobody lives there |

The Space Hospital has its own windows, already near the target size: there only the rows change. After the change the Fabrication
Plant's sphere reads as about 100 to 130 m and the hospital's rock as about 140 to 175 m.

### 3.5 Kevin's answer after the comparison

Written under **Answer:** in Run state, or in the start message of the next session:

```
modules:  a | b | base
stations: a | b | base
notes:    <anything to change or to record, in free text>
```

`base` keeps today's pictures for that set. `modules` chooses `art/round3/render.py`, `stations` chooses `art/stations/render.py`.

## 4. Tasks

### T1 (sonnet): the comparison tool, the cell check, today's pictures as the base

**Reads:** sections 3.1, 3.2, 3.3; `$PORT/GRAPHICS.md` section "Tools"; `$PORT/art/pack.py` (how it finds a sprite's cells);
`$PORT/art/check_ports.py` (as the model of a small check); the last 60 lines of `$PORT/art/round3/render.py` and of
`$PORT/art/stations/render.py` (what the renders write and where).

1. Render today's pictures in your worktree (it is the base): `python3 art/round3/render.py` in an 8G scope, then
   `python3 art/stations/render.py` with no name in a scope of `MemoryMax=12G` (this once; you run alone). 324 sprites, 40 pictures.
2. Write `art/check_cells.py` (section 3.3) and `art/compare.py` (section 3.2). numpy and Pillow only.
3. Try them: `check_cells.py` of the base sprites against themselves prints `324 sprites, 0 changed`; against a copy in `$WORK` with one
   sprite's corner cell cleared it prints one `BAD` line and exits 1. `compare.py` with the labels `base`, `x`, `y`, all three the base
   art directory, into `$WORK/try`: every number in `diff.tsv` is `0.00`; a second run into `$WORK/try2` gives the same bytes
   (`diff -r`). Look at one page of each kind with the Read tool: nothing cut off, the labels readable.
4. `python3 art/check_ports.py RAM art/round3/sprites` prints `324 sprites, 2376 edges, 0 bad`.
5. Add both tools to the section "Tools" of `$PORT/GRAPHICS.md`, two lines each.

**Checks:** steps 3 and 4 as written; `diff.tsv` has 365 lines. **Commit:** `art/check_cells.py`, `art/compare.py`,
`GRAPHICS.md`; `eos art: tools to compare two sets of pictures (P16 T1)`. Rule 9 holds: no PNG.

### T2-T3: Modules: faces, dishes, state lights

| Task | Arm |
| --- | --- |
| T2 | A |
| T3 | B |

**Reads:** section 3.1; `$PORT/GRAPHICS.md` sections "Round 2 style (still the base)", "Round 3 changes", and in "Review of the pictures
in the game" the part "Modules", the findings "Faces", "Dishes read as three-bladed fans" and "State lights on things that cannot
glow"; in `$PORT/art/round3/render.py`: `style`, `skin`, `cupola`, `lamps`, `dish`, `node`, `telescope`, `weather`, `logistics`,
`life_a`, `materials`, and every function `grep` shows calling `node(`, `dish(` or `cupola(`.

1. Look at the base sprites of the modules named in the three findings (`$BASE/round3/sprites`), so that you see each fault yourself.
2. Faces: the two slanted panes of `node()`; the porthole over a row of panes on Logistics and Life A; the two pots of the Materials
   Plant cargo module.
3. Dishes: `dish()`, used by many modules and by the stations. It must still read as a dish at 64 px.
4. State lights: the Space Telescope's opening and the Weather Center's lens stay dark; Research, Commerce and Inactive must still be
   told apart at 64 px, by lights on the body.
5. Render. Look as rule 7 says at every module whose picture changed; `node()` and `dish()` change many, so use step 6 to find them.
6. `python3 art/compare.py --out $WORK/sheets --only modules --label base=$BASE --label new=$PORT/art`; `diff.tsv` lists what changed.
   A module that changed and is in none of the three findings must have changed only through `node()`, `dish()` or `cupola()`.

**Checks:** `check_ports.py RAM art/round3/sprites`: `324 sprites, 2376 edges, 0 bad`. `check_cells.py $BASE/round3/sprites
art/round3/sprites`: `324 sprites, 0 changed`. No face left in any module, in any rotation (say which you looked at).
**Commit:** `art/round3/render.py`; `eos art: module faces, dishes, state lights (P16 T<n>)`.

### T4-T5: Modules: the redraws

| Task | Arm |
| --- | --- |
| T4 | A |
| T5 | B |

**Reads:** section 3.1; `$PORT/GRAPHICS.md` sections "Round 2 style (still the base)", "Round 3 changes", and in "Review of the pictures
in the game" the findings "Two pictures do not match the game's own text", "Some modules are icons, not hardware" and "Small windows";
in `$PORT/art/round3/render.py`: `style`, `skin`, `kit`, `lamps`, `carrier`, `bed`, `forestry`, `computer`, `chemical`, `fabrication`,
`mine`, `explorer`, and for the look of the settled set `command`, `life_b`, `resource_platform`.

0. Before you change anything: render, and copy `art/round3/sprites` and `art/round3/small` to `$WORK/before/round3/`.
1. Forestry Lab: equipment that studies Earth's forests from orbit, not trees in a box. It keeps its one cell, its port and the green
   band, and must not be taken for the Resource Platform or the Weather Center at 64 px.
2. Computer Lab: a laboratory for semiconductor research, not computer racks. Same cells, same ports, the yellow band.
3. Chemical Lab: hardware of the size of the module, not three bottles in three colours.
4. Cargo modules (the load inside `carrier()`; the crate itself stays): Fabrication Plant without the cog, Mine/Ore without the cone
   drill. Each must still say what it is for.
5. At 34 px the Fabrication Plant and Jupiter Explorer cargo modules turn to mud. Give each one large shape and one colour, and then lay
   all eleven cargo modules side by side at 34 px: each can be told from the other ten.
6. Render, look as rule 7 says, and run `python3 art/compare.py --out $WORK/sheets --only modules --label base=$BASE
   --label before=$WORK/before --label new=$PORT/art`.

**Checks:** `check_ports.py`: `324 sprites, 2376 edges, 0 bad`. `check_cells.py`: `324 sprites, 0 changed`. Only sprites of modules 11, 14, 18, 31, 35
and 37 differ between `before` and `new`: check it with a second run of `compare.py` that has `before` as its first label.
**Commit:** `art/round3/render.py`; `eos art: Forestry, Computer and Chemical Lab, cargo modules redrawn (P16 T<n>)`.

### T6-T7: Stations: scale and shared parts

| Task | Arm |
| --- | --- |
| T6 | A |
| T7 | B |

**Reads:** sections 3.1, 3.4; `$PORT/GRAPHICS.md` section "Cargo-built stations", and in "Review of the pictures in the game" the part
"Scale of the cargo-built stations" and the findings "Hangars have floors", "Work lamps in the bare frames read as lit windows",
"Plating goes on at random" and "Equipment patches are noise at this size"; in `$PORT/art/stations/render.py`: the head of the file up
to and with `hangar()`, and in each station's function the calls of `decked(`, `tug(`, `hangar(`, `kit(` and `plates(` with `wins=`.

1. Bring the six pictures in orbit to about the size of section 3.4: windows, rows, tugs, hangar craft, and no windows on tanks, silos and
   mast ends. The Moon pictures and the Jupiter Explorer keep their scale. Later tasks of your arm replace the ship in the Dry Dock and
   the land of the Space Colony: leave those two as they are.
2. `hangar()`: no floor with craft standing on it and no lane lines; the craft are held at a port or in arms.
3. `bare()`: the lamps in an unplated frame do not read as lit windows; the plates go on in courses with a ragged edge, not as a
   checkerboard.
4. The patches of `kit()` on large hulls (the Materials Plant's tower, the Fabrication Plant's neck) read as fittings, not as noise.
5. Render each of the ten stations (rule 6), look at all four stages of the six (rule 7), and at the complete picture of the other four
   to see that they did not change in size.
6. `python3 art/compare.py --out $WORK/sheets --only stations --label base=$BASE --label new=$WORK/art`.

**Checks:** all 40 pictures render, with the names of the base. A table in the report, a row for each of the six: rows of windows before
and after, the tug's length in px before and after. No row of lit windows on a tank or a silo.
**Commit:** `art/stations/render.py`; `eos art: the orbital stations at 12 to 15 m a cell, hangars, bare frames (P16 T<n>)`.

### T8-T9: Stations: Catcher and Space Colony

| Task | Arm |
| --- | --- |
| T8 | A |
| T9 | B |

**Reads:** sections 3.1, 3.4; `$PORT/GRAPHICS.md` section "Cargo-built stations", and in "Review of the pictures in the game" the
findings "Catcher: the net is turned to us and the rest is not (Kevin)", "Catcher: the right power wing is the same at 50%, 75% and
100% (Kevin)" and "Space Colony: the land faces us like a map"; in `$PORT/art/stations/render.py`: `step`, `by_stage`, `array`, `lift`,
`girder`, `catcher`, `colony`, and `agriculture` of `$PORT/art/round3/render.py` for the look of crops under glass.

1. Catcher: one viewpoint for the whole picture. The net keeps its open mouth.
2. Catcher: the power wings change from stage to stage until they are complete, and are complete before 100%. Kevin named two ways: the
   panels fill in bit by bit, or a bare truss at one stage and all panels at the next.
3. Space Colony: no land laid out like a map on the face of the wheel. What is seen through the glass must be possible with the ground
   on the inside of the outer rim, and must say about the size of section 3.4, not kilometres.
4. Render both stations, all four stages; look as rule 7 says; then
   `python3 art/compare.py --out $WORK/sheets --only stations --label base=$BASE --label new=$WORK/art`.

**Checks:** both render at all four stages. Catcher: the pictures at 50% and at 75% differ in the area of the wings, and the pictures
at 75% and 100% show the same wings. Say in one line each how the collar, the drum and the carrier now agree with the net, and what
the colony's rim now shows. **Commit:** `art/stations/render.py`; `eos art: Catcher in one view, its wings by stage, the colony's rim
(P16 T<n>)`.

### T10-T11: Stations: the other six

| Task | Arm |
| --- | --- |
| T10 | A |
| T11 | B |

**Reads:** sections 3.1, 3.4; `$PORT/GRAPHICS.md` section "Cargo-built stations", and in "Review of the pictures in the game" the part
"Scale of the cargo-built stations" (the line on the Dry Dock) and the findings "Fuel Depot: fans on the Moon", "Fabrication Plant at
25%: three hoops float under the dome", "Materials Plant tanks: odd shadows" and "Jupiter Explorer: the engine nozzles nearly
vanish"; in `$PORT/art/stations/render.py`: `step`, `by_stage`, `girder`,
`drydock`, `depot`, `materials`, `fabrication`, `explorer`, `hospital`.

1. Dry Dock: the ship in the cradle is one the game says a Dry Dock builds: a Jupiter Explorer, or a module station with a Propulsion
   Unit. It is about as large as the Explorer in the Explorer's own picture, and it grows with the stages as today's ship does.
2. Fabrication Plant: at 25% nothing floats unjoined; the great door is one that could close a hull in space.
3. Materials Plant: the three tanks read as round, with no arch-shaped shadow under the walkways.
4. Fuel Depot: no fans.
5. Jupiter Explorer: the engine nozzles can be seen against the background.
6. Space Hospital: look at all four stages after your arm's earlier changes, and mend what no longer fits.
7. Render the six, all four stages; look as rule 7 says; then
   `python3 art/compare.py --out $WORK/sheets --only stations --label base=$BASE --label new=$WORK/art`.

**Checks:** the six render at all four stages; the report says for each numbered step what the picture now shows.
**Commit:** `art/stations/render.py`; `eos art: Dry Dock's ship, Fabrication and Materials Plant, Fuel Depot, Explorer (P16 T<n>)`.

### T12 (sonnet): both arms rendered, checked, built, and laid beside the base

**Reads:** sections 3.1, 3.2, 3.3; `$PORT/GRAPHICS.md` sections "In the game" and "Tools"; `$PORT/README.md` (how to build).

You work in the base worktree, and you run commands in the worktrees `a` and `b` too; rule 8's ban on the other arm is not for you.
You change no file that is in git. You run alone, so the station render with no name is allowed, in a scope of `MemoryMax=12G`.

1. For each arm, in its `$PORT`: `git status --short` shows no changed `.py` file. Then `python3 art/round3/render.py`,
   `python3 art/stations/render.py` (12G), `python3 art/pack.py`, `python3 art/pack_stations.py`; then
   `python3 art/check_ports.py RAM art/round3/sprites` and `python3 art/check_cells.py $BASE/round3/sprites art/round3/sprites`.
2. `python3 art/compare.py --out /home/ubuntu/eos/p16-work/compare --label base=$BASE --label A-opus=<a's art> --label B-fable=<b's art>`.
3. The program, three times, in the base worktree. Configure once in an 8G scope: `cmake -G Ninja -B cmake-build-app
   -DCMAKE_BUILD_TYPE=Debug -DFETCHCONTENT_SOURCE_DIR_SDL3=/home/ubuntu/eos/apple2tc/decoded/eos/port/build/_deps/sdl3-src`. Find the
   target of the check with `ninja -C cmake-build-app -t targets all | grep ui_module_art`. Then for base, a and b in turn: copy that
   tree's `frontend/art/*.png` and `frontend/art/*.inc` into the base worktree's `frontend/art/` (for base: `git checkout --
   decoded/eos/port/frontend/art`); `ninja -j6 -C cmake-build-app eos-modern <the check's target>` in an 8G scope, never bare `ninja`;
   run the check's program, which must print `ui_module_art passed`; copy `eos-modern` to
   `/home/ubuntu/eos/p16-work/compare/eos-modern-base`, `-A-opus`, `-B-fable`. At the end restore `frontend/art` with the same
   `git checkout`. The arms change only pictures, so one build tree serves all three.
4. If the program does not build, report why and go on: the sheets are the result, the three programs an extra.
5. From `diff.tsv`, for each arm: the number of sprites (of 324) and of station pictures (of 40) that differ from the base.

**Checks:** for each arm `324 sprites, 2376 edges, 0 bad`, `324 sprites, 0 changed`, `ui_module_art passed`; if one fails, stop and
report, with the `BAD` lines. The comparison holds `grid.png`, `stations.png`, 40 `station-*.png`, `diff.tsv` with 365 lines,
`index.html`, and pages of modules and rotations. **Commit:** none.

### T13 (sonnet): the choice taken into the working branch

**Reads:** sections 3.1, 3.5; `$PORT/GRAPHICS.md` in full; `$PORT/README.md` (the lines on the pictures). The facts give Kevin's answer
and, for each chosen arm, the lines of its reports that say which findings were fixed, fixed another way or left.

1. If both lines of the answer say `base`, go to step 5.
2. Take `art/round3/render.py` from the branch the answer names for `modules` (`git show p16-a:decoded/eos/port/art/round3/render.py`)
   and `art/stations/render.py` from the one it names for `stations`; `base` leaves the file as it is.
3. Render both (the stations in a 12G scope; ask the coordinator to let you run alone), `python3 art/pack.py`,
   `python3 art/pack_stations.py`, `check_ports.py` (`324 sprites, 2376 edges, 0 bad`), `check_cells.py` against `$BASE` (`324 sprites,
   0 changed`). Build the `ui` checks in `cmake-build-debug` (`-DEOS_BUILD_APP=OFF`, explicit targets, `-j6`, 8G scope) and run
   `$PORT/checks/run-checks.sh cmake-build-debug ui`.
4. If modules and stations come from different arms, the stations are now drawn with the other arm's parts. Run `compare.py --only
   stations` with the stations' own arm as the reference and your pictures as the second label; list the pictures that differ and look
   at each. One that looks wrong is a stop.
5. `GRAPHICS.md`: the date of the status; in the review section, each finding marked `fixed (P16)` or `open`, and its first paragraph
   brought up to date; a short part "Round 4 (P16)" on what changed and whose arm it came from; Kevin's notes under "Feedback so far";
   the seven modules of T14's table listed as open until T14 (the facts give the table); the text on the cargo loads (drill, gear and
   robot arm, dish and engine) and on the stations (roller door, the colony's land of fields and towns, the hangar) changed to what
   the chosen pictures show; in "Cargo-built stations" the sentence on small windows changed to the size of section 3.4, if the stations are not `base`.

**Checks:** the three result lines of step 3; the `ui` checks pass. **Commit:** the two `render.py`, `frontend/art/*.png` and `*.inc`,
`art/round3/modules.png`, `art/round3/station-64px.png`, `art/round3/station-44px.png`, `art/stations/stations.png`,
`art/stations/stages.png`, `GRAPHICS.md`; `eos art: the review fixes, modules of <arm>, stations of <arm> (P16 T13)`. This task stages
PNG files.

### T14 (opus): Modules the review did not name (added after T2/T3; Kevin's answer d to Q1)

One model, once, in a new worktree of the working branch, after T13 and T15 are merged. The pictures to compare with are those of the
branch as you find it (`$WORK/before`, step 0). Energy Platform (10) had a fault of this kind too (two lit strips side by side); T15 has
redrawn its windows at Kevin's request, so it is not yours: do not change it, nor the windows of Space Telescope, Chemical Lab, Resource
Platform and Agriculture Lab, which Kevin asked for.

**Reads:** section 3.1; `$PORT/GRAPHICS.md` sections "Round 2 style (still the base)", "Round 3 changes", "Round 4 (P16)", and in "Review
of the pictures in the game" the findings "Faces" and "Dishes read as three-bladed fans"; in `$PORT/art/round3/render.py`: `style`,
`skin`, `kit`, `lamps`, `cupola`, `dish`, `relay`, and the functions that draw the modules of the table (find them through `MODULES`).

| Module | Fault | Named by |
| --- | --- | --- |
| Settlement Life (29) | two domes side by side: goggles | T2 (the clearest), T3 |
| Life B (04) | a porthole over a row of panes, a round hatch beside it | T2, T3 |
| Deep Space Relay (16) | its own struts in `relay()`, not `dish()`: a three-bladed fan | T2, T3 |
| Long Connector (08) | two round ports side by side | T2 (weak), T3 |
| Solar Collector (09) | two lit panes side by side | T3 |
| Pharmaceutic Lab (21) | two drums with lit centres | T3 |

0. Before you change anything: render, and copy `art/round3/sprites` and `art/round3/small` to `$WORK/before/round3/`.
1. Look at each module of the table. If the fault is no longer there, or you do not see it, leave the module and say so.
2. Fix the rest so that no pair of round or lit things reads as eyes, in any rotation. Use what the chosen modules already do for the
   same fault. Change `dish()`, `cupola()` and other shared parts only if no other module's picture changes.
3. Render, look as rule 7 says, and run `python3 art/compare.py --out $WORK/sheets --only modules --label before=$WORK/before --label
   new=$PORT/art`. Then `python3 art/pack.py`.
4. `GRAPHICS.md`, "Round 4 (P16)": one line for each module.

**Checks:** `check_ports.py`: `324 sprites, 2376 edges, 0 bad`. `check_cells.py $WORK/before/round3/sprites art/round3/sprites`:
`324 sprites, 0 changed`. Only sprites of the modules of the table differ (`diff.tsv`). `ui_module_art passed` (the coordinator runs the
suite after the merge). **Commit:** `art/round3/render.py`, `frontend/art/*.png` and `*.inc` that the pack changed,
`art/round3/modules.png`, `art/round3/station-64px.png`, `art/round3/station-44px.png`, `GRAPHICS.md`; `eos art: faces on six more
modules (P16 T14)`. This task stages PNG files.

### T15 (opus): Five modules with curved windows at the left side (added after Q2; Kevin's note)

Kevin compared today's pictures (base) with arm A's (made by Opus) and chose arm A. T13 has taken arm A into your branch. His note, as
he wrote it:

> energy platform, space telescope and chemical lab, resource platform, agriculture lab use opus' right side new window location, but
> have them curved to match the surface they're on

and his correction of it, later the same day:

> right side windows was my mistake - should be left side windows, on the round part of the module

So: the **left** side, on the round part. The rest of the note stands.

**Reads:** sections 3.1, 3.2, 3.3; `$PORT/GRAPHICS.md` sections "Round 2 style (still the base)", "Round 3 changes", "Round 4 (P16)";
in `$PORT/art/round3/render.py`: `style`, `skin`, `kit`, `lamps`, `cupola`, and the functions that draw the five modules (find them
through `MODULES`), with the helpers they call. You may look at the pictures of `base` and at those of arm A
(`/home/ubuntu/eos/p16-wt/a/decoded/eos/port/art`), not at arm B's.

0. Before you change anything: render, and copy `art/round3/sprites`, `art/round3/small` and `art/round3/station-64px.png` to
   `$WORK/before/round3/`. These pictures are arm A's.
1. **Find what the note means, from the pictures.** Make a sheet of base against `before` (`compare.py --out $WORK/note --only modules
   --label base=$BASE --label opus=$WORK/before`) and look at the five modules the note names: Energy Platform (10), Space Telescope
   (12), Chemical Lab (11), Resource Platform (17), Agriculture Lab (19). For each: which windows did arm A move or add, where are they
   in the unturned picture, and what surface are they on (drum, dome, flat wall)? Which are at the left, on the round part? Write this
   down as a table for your report. **If the note does not fit what you see** (a module without arm A's windows at the left on a round
   part, two places that could be meant, a name that could be another module), change nothing for that module, do the ones that are
   clear, and put the question in your report with the paths of the pictures that show it. Do not guess.
2. In each module that is clear: keep the windows at arm A's place, and draw them curved to follow the surface they are on. On a drum
   they follow its outline and its foreshortening towards the edge; on a dome, its circle; they take the surface's own shade and lie in
   it, not on it. Right in all four rotations and all states, and still legible as a window at 34 px. One helper for all, if that is
   the simplest way.
3. Energy Platform has another fault, which you treat with the windows: its two lit strips side by side can read as eyes. After your
   change no pair of lit things on it does.
4. Render, look as rule 7 says, run `python3 art/compare.py --out $WORK/sheets --only modules --label before=$WORK/before --label
   new=$PORT/art`, then `python3 art/pack.py`. Make one picture `$WORK/windows.png`: for each of the five modules a row with its name,
   before and new, at 128 px for each cell enlarged 2x, and the same at 34 px.
5. `GRAPHICS.md`, "Round 4 (P16)": a line on what was done; mark this request as done where T13 listed it as open.

**Checks:** `check_ports.py`: `324 sprites, 2376 edges, 0 bad`. `check_cells.py $WORK/before/round3/sprites art/round3/sprites`:
`324 sprites, 0 changed`. Only sprites of the five modules differ (`diff.tsv` of the sheets). **Commit:** `art/round3/render.py`,
`frontend/art/*.png` and `*.inc` that the pack changed, `art/round3/modules.png`, `art/round3/station-64px.png`,
`art/round3/station-44px.png`, `GRAPHICS.md`; `eos art: windows that follow the hull on five modules (P16 T15)`. This task stages PNG
files.

### T16 (opus): Cranes that rise from the Moon, the Dry Dock's ship from 75% (added after Q2; Kevin's notes)

Kevin compared the pictures and chose arm A (made by Opus), which is in your branch. His notes on the stations, as he wrote them:

> for the surface stations (settlement, depot, mine) the cranes (yellow arms) should look like they're coming up from the surface rather
> than working in a flat 2d plane

> Dry dock ship at 75%

**Reads:** sections 3.1, 3.2, 3.4; `$PORT/GRAPHICS.md` sections "Round 4 (P16)" and "Cargo-built stations"; in
`$PORT/art/stations/render.py`: `step`, `by_stage`, `crane`, `arm`, `tug`, the functions of the three Moon stations and of the Dry Dock (find them
through `STATIONS`), and the helpers they call.

0. Before you change anything: render `settlement`, `depot`, `mine`, `drydock` (rule 6) and copy the pictures to
   `$WORK/before/stations/pictures/`.
1. **Cranes.** Look at the three Moon stations in all four stages and list every yellow arm. A crane there now lies in the picture's
   plane. Find out from which side each scene looks at the ground (from above, or at a slant), and draw each crane so that it stands on
   the ground and rises from it: a foot or a base on the soil, a mast that comes up towards the viewer in the scene's own view, a jib
   that reaches over the work above it, a hook line down to the load, light on the upper parts, and a shadow on the ground, away from
   the foot and in the direction of the scene's other shadows, whose length says how high it stands. The jib covers what it passes
   over. It stays yellow and stays at its work; its place may move a little if the foot would stand in a building. Size as the scene's
   scale says (section 3.4). If stations in orbit use the same helper, theirs stay unchanged.
2. **Dry Dock.** The ship, today only at 100%, appears from 75%. Whether it is less far built at 75% is your choice; what is there at
   75% must still be there at 100%, at the same place. What the dock itself lacks at 75% must not leave the ship floating: something
   holds it. The dock's 100% picture does not change.
3. Look as rule 7 says at all four stages of the four stations. `$WORK/art` as in rule 6; `python3 art/compare.py --out $WORK/sheets
   --only stations --label before=$WORK/before --label new=$WORK/art` (the six other stations show as missing; that is right). Make
   one picture `$WORK/cranes.png`: each crane before and new, cut out and enlarged 3x, with the station and stage.
4. The complete render, for the packed pictures: `python3 art/stations/render.py` with no name, in a scope of `MemoryMax=12G` (allowed for
   this task, once, at the end; the coordinator keeps the memory free for it). The six other stations must be byte-identical to
   `/home/ubuntu/eos/p16-wt/t13/decoded/eos/port/art/stations/pictures` (you may read that directory). Then `python3
   art/pack_stations.py`.
5. `GRAPHICS.md`: in "Round 4 (P16)" a line for each of the two; mark both requests as done where T13 listed them as open; and
   "Cargo-built stations" where it speaks of cranes or of the ship.

**Checks:** 40 pictures; only `settlement`, `depot`, `mine` and the Dry Dock's 75% picture differ. A second run of one station gives the
same bytes. **Commit:** `art/stations/render.py`, `frontend/art/*.png` and `*.inc` that the pack changed, `art/stations/stations.png`,
`art/stations/stages.png`, `GRAPHICS.md`; `eos art: cranes that rise from the Moon, the Dry Dock's ship from 75% (P16 T16)`. This task
stages PNG files.

### T17 (sonnet): Before-and-after sheets and the built game (added after Q2)

**Reads:** sections 3.1, 3.2, 3.3; `$PORT/README.md` (how to build). You change no file that is in git and commit nothing. You run
alone, so the station render with no name is allowed, in a scope of `MemoryMax=12G`. The program is yours to build (step 5).

1. Render both sets in your worktree. The before pictures are those of T13's worktree
   (`/home/ubuntu/eos/p16-wt/t13/decoded/eos/port/art`): that is what Kevin chose (arm A), before his requested changes.
2. `python3 art/compare.py --out /home/ubuntu/eos/p16-work/final --label before=<T13's art> --label after=$PORT/art`.
3. In `/home/ubuntu/eos/p16-work/final`, put first in `index.html`, under the heading "Requested changes", three pictures you cut with
   Pillow from the two art directories, labelled before and after: `windows.png` (the modules T15 changed: unturned at 128 px for each
   cell enlarged 2x, and at 34 px), `moon.png` (settlement, depot, mine: a row for each stage that differs, 768 px), `drydock.png` (75%
   and 100%, 768 px); then under "Six more modules (T14)" `faces.png`, the modules T14 changed, as `windows.png`. The facts name the
   modules. The rest of the page follows as `compare.py` wrote it.
4. `python3 art/pack.py`, `python3 art/pack_stations.py`: `git status --short` must show no change under `frontend/art/`: the packed
   pictures in git are those of the code.
5. The game: configure in an 8G scope `cmake -G Ninja -B cmake-build-app -DCMAKE_BUILD_TYPE=Debug
   -DFETCHCONTENT_SOURCE_DIR_SDL3=/home/ubuntu/eos/apple2tc/decoded/eos/port/build/_deps/sdl3-src`, then `ninja -j6 -C cmake-build-app
   eos-modern <the target of the check ui_module_art>` in an 8G scope, never bare `ninja`. Run the check; copy `eos-modern` to
   `/home/ubuntu/eos/p16-work/final/eos-modern`.
6. Look at the four pictures of step 3 and say if one is cut wrongly or shows the wrong module.

**Checks:** `324 sprites, 2376 edges, 0 bad`; `324 sprites, 0 changed` against T13's sprites; `ui_module_art passed`; step 4 shows no
change; from `diff.tsv` the list of modules and station pictures that differ. **Commit:** none.

## 5. Exit criteria

1. `p16-a` and `p16-b` each hold five commits over `p16-base`, and each changes one `render.py` only. A missing one has its reason in
   Run state.
2. For each arm: `324 sprites, 2376 edges, 0 bad`; `324 sprites, 0 changed`; `ui_module_art passed`.
3. `/home/ubuntu/eos/p16-work/compare/` holds the files of section 3.2 for three labels, and the three programs or the reason they are
   missing.
4. Kevin's answer is in Run state. The working branch holds what it names; the `ui` checks pass and the suite ends in `Success!`.
5. Every finding of the review in `GRAPHICS.md` is marked fixed or open. T14, T15 and T16 are merged, or Kevin has dropped them.
   `/home/ubuntu/eos/p16-work/final/` holds the sheets and the program of T17.
6. Outside `decoded/eos/port/art/`, `decoded/eos/port/frontend/art/` (pictures and tables), `GRAPHICS.md` and this plan, nothing
   changed. The worktrees are removed.

## 6. Not in this phase

* **Memory of the pictures** (all five images decoded at the start, 190 MB). It is a change in C++, the same for both arms, so it
  compares nothing. A single small task later.
* **Film likeness.** The Jupiter Explorer stays close to Discovery: an homage (Kevin, 2026-12-23). The Fabrication Plant loses most of
  its likeness to the Death Star through the scale change.
* **Colours.** The purple Fabrication band beside magenta Research lights, and the green light on the Fuel Depot's hub (the review's
  finding "Colours that can be confused"). A separate step, if needed, after this first pass (Kevin, 2026-12-23).
* **New screenshots of the game** for `GRAPHICS.md`: no tool for them is written down.
* **Mixing single pictures of the two arms** (the Catcher of one, the rest of the other). The shared parts differ between the arms, so
  it is more than a copy. If Kevin asks for it in his notes, it is a new task after T13.
* **A blind comparison, a third model, other efforts.** Not asked for.
* **UI skin, splash screen, backgrounds, encyclopedia pictures, icons:** still "not started" in `GRAPHICS.md`.

## Run state (coordinator)

Updated 2026-12-24, after T17: all tasks done, exit criteria met.

Waves: 1 (T1) merged at 732d39c. 2 to 7 (T2 to T12) on the arms' branches. 8 (T13) merged at 307bd38, suite Success!. 9 (T15, T16) and
10 (T14) merged, tip 8ce06e3, suite Success! on that tip (port checks 8 passed, 0 failed). 11 (T17) no commit.
Next: Kevin looks at the result and answers Q3 (small). Nothing else is left to run.

To look at: `/home/ubuntu/eos/p16-work/final/index.html` (before = arm A as chosen, after = with the changes): `windows.png`, `moon.png`,
`drydock.png`, `faces.png`, then all modules and stations. The game: `/home/ubuntu/eos/p16-work/final/eos-modern`.

| Task | State | Commit | Facts for later tasks |
| --- | --- | --- | --- |
| T0 | done | - | |
| T1 | merged | 149bf49 on `p16-base`, 732d39c on the working branch | 324 sprites, 40 station pictures; `compare.py` with three equal labels gives only 0.00; `--only modules` also writes `grid.png` |
| T2 (a) | committed; faces left in seven modules, see T14 | 9d174f9 on `p16-a` | 2376 edges, 0 bad; 0 changed cells; 19 modules changed. `cupola()` changed too: seven panes lit alike |
| T3 (b) | committed; faces left in seven modules, see T14 | 398fdf4 on `p16-b` | 2376 edges, 0 bad; 0 changed cells; 15 modules changed. `cupola()` untouched; `skin()` has a new optional argument |
| T4 (a) | committed, all checks met | 9375de5 on `p16-a` | modules 11, 14, 18, 31, 35, 37 differ, no other; new helper `turned()`, no shared part changed |
| T5 (b) | committed, all checks met | 59c386c on `p16-b` | the same six modules, no other; no shared part changed. Its own doubt: the Computer Lab's four gold tubes can read as bottles when upright |
| T6 (a) | committed, all checks met | cc256af on `p16-a` | 40 pictures; tug 52 px in all six (was 19 to 39); rows of windows about halved, none on tanks or silos. Has replaced the Fabrication Plant's great door already (T10 lists it) |
| T7 (b) | committed, all checks met | ad6330c on `p16-b` | 40 pictures; tug 52 to 53 px; rows of windows about halved, none on tanks or silos. The great door is left for T11. Its own doubt: the Fabrication sphere still reads large |
| T8 (a) | committed, all checks met | 3981a8e on `p16-a` | Catcher: wings bare trusses at 50%, all panels from 75%. Colony: rim shows farm decks by the spokes, parks between them. Other 8 stations byte-identical. Seen, left: the carrier's open holds heaped with ore; the dish's shadow on the drum |
| T9 (b) | committed, all checks met | 1944985 on `p16-b` | Catcher: 3 of 7 panel columns at 50%, all from 75%. Colony: three terraces of crops. Other 8 stations byte-identical |
| T10 (a) | committed, all checks met | a20db1e on `p16-a` | Dry Dock holds a part-built Jupiter Explorer, at 100% only, as the base's ship; other 4 stations byte-identical. Seen, left: Materials Plant's melting hall unjoined at 50%; Explorer's stores float beside its cradle |
| T11 (b) | committed, all checks met | 8523943 on `p16-b` | the same reading of the Dry Dock's ship (100% only). Seen, left: Fuel Depot's empty-pad target can read as a fan; Materials walkways run past unbuilt tanks at 50% |
| T12 | done, all checks met, no commit | - | A-opus: 208 of 324 sprites and 40 of 40 station pictures differ from the base; B-fable: 176 and 34. `ui_module_art passed` for base, a and b |
| T13 | merged | 307bd38 | both `render.py` equal to `p16-a`; 324 sprites, 2376 edges, 0 bad; 0 changed cells; `ui` checks pass |
| T15 | merged | 2b8fe8b | the note (left side, on the ball) fits all five modules; helper `gore()`, `node(curved=True)`; Energy Platform's two lit strips are one row now; only modules 10, 11, 12, 17, 19 differ |
| T16 | merged | 6b65a81 | Moon scenes look straight down: cranes are drawn as beams in space (`raised()`, `crane()`, `digger()`); 11 station pictures differ; the ship is held by six of the dock's arms at 75%, engine block and head still open there. Depot's 75% crane moved to the lower right tank. The Depot crane's shadow runs over the picture's right edge at 25% and 75% |
| T14 | merged | 9fc033f, 8ce06e3 | all six modules had the fault, all fixed; Pharmaceutic Lab (one centrifuge, a cabinet) and Settlement Life (a dome and a hut) changed shape, the others only windows, hatches or struts; 52 sprites differ. The coordinator changed one line of `GRAPHICS.md` (Materials Plant's load) |
| T17 | done, no commit | - | `diff.tsv` names exactly the 11 modules and 11 station pictures above; `ui_module_art passed`; packed pictures equal the code's |

No task was run twice, none failed. The worktrees under `/home/ubuntu/eos/p16-wt` are removed. The branches `p16-base`, `p16-a` and `p16-b`
stay until Kevin says they can go. `/home/ubuntu/eos/p16-work` holds the sheets and the scripts. Open in the review (`GRAPHICS.md`),
as planned: colours that can be confused, memory of the pictures, old screenshots.

### Q1: Some modules outside the review's findings still show a face or a fan. Fix them in this phase? (settled)
T2 and T3 fixed all they were told to; seven modules the review does not name keep a face or a fan in both arms (table: task T14).
Options were a) a pair of tasks for four of them, b) a pair for all seven, c) leave them, d) once, by one model, after the choice.
Answer: "d, and I like the t2 results from opus" (Kevin, 2026-12-23). So: task T14, after T13. The remark on T2 is an early impression
of arm A, not the choice of section 3.5; both arms run as planned and the choice is still asked for after T12.

### Q2: Which arm's pictures go into the game? (the choice of section 3.5) (answered)
What happened: both arms did all five tasks, none was run twice or failed. Faces are left in seven modules in both (T14). In both arms: `324 sprites, 2376 edges, 0 bad`;
`324 sprites, 0 changed` cells; `ui_module_art passed`.
Evidence: `/home/ubuntu/eos/p16-work/compare/index.html` (base, A-opus, B-fable side by side: `grid.png`, `stations.png`, 40
`station-*.png`, 14 `modules-*.png`, 6 `rotations-*.png`, `diff.tsv`). The game with each set: `eos-modern-base`, `eos-modern-A-opus`,
`eos-modern-B-fable` in the same directory.
Where the arms differ most: Computer Lab (A: one crystal furnace; B: four gold tubes, which can read as bottles upright), Forestry Lab
(A: camera on an arm; B: foil-wrapped camera with sunshade), Catcher's wings at 50% (A: bare trusses; B: 3 of 7 panel columns), Colony's
rim (A: farms and parks; B: crops only), Dry Dock's ship (A: half built; B: nearly complete).
Side question, for the notes: today's Dry Dock shows its ship only at 100%, and both arms kept that. Should it grow from 50% or 75%?
It would be one small task on the chosen `art/stations/render.py`.
Options: for `modules` and for `stations`, each a, b or base. If they come from different arms, T13 step 4 checks the stations drawn with
the other arm's parts.
Recommendation: none; the choice is Kevin's by plan. His early remark (Q1) was in favour of arm A's T2, a part of `modules` only.
**Answer:** (Kevin, 2026-12-24)

> 1. opus for everything. Requested changes :
>  - energy platform, space telescope and chemical lab, resource platform, agriculture lab use opus' right side new window location, but have them curved to match the surface they're on
>  - for the surface stations (settlement, depot, mine) the cranes (yellow arms) should look like they're coming up from the surface rather than working in a flat 2d plane
>  - Dry dock ship at 75%

Correction by Kevin, the same day, before any task had started:

> right side windows was my mistake - should be left side windows, on the round part of the module

So: modules a, stations a; the changes are tasks T15 (windows, left side) and T16 (cranes, the Dry Dock's ship from 75%).

### Q3: Should Space Alloys Lab (24) and Building Platform (26) get the curved windows too?
What happened: Kevin's note names five modules. T15 found the same ball with arm A's same straight strip of three panes on these two as well,
and left them, since the note does not name them. They now differ from the other five.
Evidence: `/home/ubuntu/eos/p16-work/final/index.html`, the blocks of modules 24 and 26 beside those of `windows.png`.
Options: a) curve them too: `curved=True` in one line of each module in `art/round3/render.py`, render, pack; b) leave them.
Recommendation: a, for one look on all modules with a ball.
Answer:
