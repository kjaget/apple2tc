# Generation: remaining work after the regions, language-card and IR plans

Status (2026-12-13): not started. Written after a code review of the
[replacement-regions plan](2026-12-12-replacement-regions-plan.md) (R0-R9),
the [language-card plan](2026-12-12-language-card-generation-plan.md) (L0-L9,
11.17-11.26) and the [IR and IR-C plan](2026-12-13-ir-generation-plan.md)
(I0-I12), commits `006c6cc..b73afda`.

This plan collects every item those plans and the
[generation follow-up plan](2026-12-11-generation-follow-up-plan.md) left open,
removes the ones that are done, and puts the rest in one order. Each task is
small enough to finish, test and commit on its own. Section 1 is the review.
Section 2 has the rules. Section 3 shows the dependencies. Sections 4-10 are the
tasks.

## 1. Review results

### 1.1 Fixed during the review (in the working tree, not committed)

| Fix | File |
| --- | --- |
| The legacy two-recording check expected "Recording lacks Disk2Mounted" as an error. Since I10 that is a note, and the refusal is "Multiple --run-data files require generation output". The assertion now checks both. | `tests/generation-local-multi-test.sh` |
| The abort-message table limit was a plain `assert`. A release build would wrap past 240 messages and print the wrong fail-closed text. It is now `PANIC_ASSERT_MSG`, which also checks in release builds. | `tools/apple2tc/ir/IR.h` |
| Status headers of the three phase plans contradicted their own results sections. They now point here. | the three plans and the follow-up plan |

### 1.2 Findings that need work (tasks below)

| # | Finding | Severity | Task |
| --- | --- | --- | --- |
| F1 | HEAD did not compile (fixed by amending, now `dc1dbf4`). `b73afda` called `collectVirtualBlocks()` with a fifth argument (`isSplitEntry`), but the matching `VariantPlan.h` change was never committed. The region split-entry rule in the same commit is also not in the commit message, the plans or any test. | build break | A1, A6 |
| F2 | **Fail-open plain entries.** Plan 11.18 item 1 makes `introducedBlockIsStable()` skip a state whose *known* entry byte was never executed. Plan 11.17 item 2 and 11.20 filter site-table observations in the same way. When that leaves one body, the entry becomes `Plain`, and plain entries have no runtime check. A state that really holds the other bytes then runs the wrong body. `generation-local-multi-test.sh` fails on this (`$0710` is emitted as a bare `RTS`). | correctness (fail-closed rule) | A4 |
| F3 | `site-control-flow` "patched" case: the host pokes an entry that no recording changed, and the generated code runs the old body. This has failed since I0. It is the same question as F2: whether a plain entry checks its bytes. | policy decision | A4 |
| F4 | `lib/a2io/a2io.c` (from `9cbccd9`, before these plans): handled reads of `$C058-$C05F`, `$C060`/`$C068`, `$C071-$C07F` and `$CFFF` fall through to "Unsupported IO location read". The warning is also printed to **stdout**, which corrupts the a2mcp JSON-RPC stream. All 20 a2mcp transcript failures, the `mem` probe diff, `kbd-latch` and the a2io "puts nothing on stderr" check come from this. | test noise, a2mcp protocol break | A2 |
| F5 | `run-tests.sh` line 533 deletes `tests/codeat.b33`, which is tracked by git, so every full run leaves the tree dirty. | hygiene | A3 |
| F6 | `s_io_owed` is set before each I/O-capable instruction and never cleared. An access that is not from an instrumented instruction (`JMP (ind)` through an I/O pointer, runtime helpers that call `peek()`) uses the last value. RMW instructions (`INC $C0xx`) stamp both accesses at one count, and page-crossing cycles are not in the count. | low (timing only) | B1 |
| F7 | The generated `BRK` prints `Warning: BRK at $XXXX` on every execution. EOS runs the real `BRK` at `$E241` 10,603 times (11.26). | noise | B2 |
| F8 | The 11.26 commit bundled an unrelated planner change (F1) and was co-authored without a test for it. | process | A6 |

The review found no other correctness problem in:
* the I/O timing change: `SetIoOwed` is `Void` and `Peek8` has side effects, so neither DCE nor tree printing moves them, and no pass folds `AddCycles`;
* the IR-C store guard, region dispatch and select printing (parity with Simple C, counters included);
* run-data parsing of the card fields;
* the a2io switch decode.

### 1.3 Test suite state at review time (debug build, working tree)

`tests/run-tests.sh` stops at `generation-local-multi-test.sh` (F2). A
continue-past-failure run showed these other failures, all already known:
`site-control-flow` (F3, in all four back-end runs), the a2mcp transcripts, the
`mem` probe, `kbd-latch` and the a2io soft-switch check (all F4). Everything
else passes: unit tests, region and card fixtures in Simple C and IR-C,
fail-closed tests and the workflow matrix.

## 2. Rules for the implementer

1. One task per commit. Name the task id in the commit subject, e.g.
   `A2: game-port reads do not warn`.
2. Build with `ninja -C cmake-build-debug`. Run `cd tests && ./run-tests.sh
   ../cmake-build-debug` before every commit. After A1-A5 it must pass
   completely. Before that, run the tests the task names directly.
3. Output changes: run `tests/generation-output-digest.sh <build>` (with and
   without `--no-replacement-regions`) and `tests/ir-output-digest.sh <build>`
   before and after the change. There is no stored baseline: build the parent
   commit in a second build directory to get the "before" values. Explain every
   changed digest in the commit message. A task that says "no output change"
   must leave every digest identical.
4. Never weaken an assertion to make a test pass. If a test's expectation is
   wrong, say why in the commit message and in the task's result note.
5. Do not touch `decoded/*/CMakeLists.txt` or the untracked files in `decoded/`.
   They are the user's work in progress.
6. A task marked **[user]** needs a decision or an input (a disk image, a key
   script, listening to audio) from the user. Stop and ask; do not guess.
7. When a task is done, add a short "Result" paragraph under it in this file
   (date, commit, what changed, digests).

## 3. Dependencies

```
A1 ─┬─ A6
    └─ (everything)
A2, A3                      independent
A4 [user decision] ── A5
B1..B6                      after A1-A5 (green suite)
C1 ── C2
C3 [user] ── D3, D4, G1
C4 [user] ── F2, D5 evidence
D1 (G2 fix) ── F2
E1 [user] ── E2 ── E3, E4
G1 ── G2 ── G3              last
```

Order of work: Track A, then B, then C1/C2, then D, E, F as inputs allow, then
G. Tasks inside a track are in a sensible order but, except where the graph
says so, independent.

## 4. Track A: repair (make the suite pass)

### A1. Commit the `VariantPlan.h` declaration (F1) — S, **[user]**

**Result (2026-12-13):** done. The user amended the header into the I/O-timing
commit (now `dc1dbf4`).

The header change is already in the working tree
(`collectVirtualBlocks(..., isSplitEntry = {})` and its comment). It belongs to
`b73afda`.

Steps:
1. `git diff tools/apple2tc/VariantPlan.h` shows only the new parameter and
   comment.
2. Build `git stash`-free: `ninja -C cmake-build-debug`.
3. Ask the user whether to commit it alone ("Fix build: VariantPlan.h for
   b73afda") or amend. Do not rewrite published history without asking.

Done when: a clean checkout of the new commit builds.

### A2. Stop false "Unsupported IO location read" warnings (F4) — S

Files: `lib/a2io/a2io.c` (`io_peek_impl`, around lines 560-670).

Steps:
1. Remove the `fprintf(stdout, ...)` copy of the warning. stdout is a protocol
   channel for a2mcp and the probe output.
2. Make handled addresses return instead of `break` into the warning:
   * annunciators `$C058-$C05F` (the `default:` of the `A2_TXTCLR` group): return 0;
   * cassette input `$C060`/`$C068` (`case 0` of `A2_TAPEIN`): return 0. Not
     emulated; reading 0 is the "permissive" reading;
   * PTRIG mirrors `$C071-$C07F`: fire the one-shots like `$C070` (the comment
     there already says any access in the range triggers), return 0.
   * Leave `$CFFF` and truly unknown addresses warning on stderr only.
3. Keep `inspect` reads silent as now.

Test: `tests/run-tests.sh` a2io block ("a2io soft switches ... puts nothing on
stderr"), the a2mcp transcripts, the `mem` probe and `kbd-latch` pass. Check
first that the transcript `.expected` files contain no warning lines. If they
do, they were recorded with the bug: ask before re-baselining.

Output change: none in apple2tc digests (runtime library only).

**Result (2026-12-13):** done, commit `69eb7e6`. Annunciators `$C058-$C05F` and cassette input `$C060/$C068` read 0; PTRIG mirrors `$C071-$C07F` fire the one-shots; the stdout copy of the warning is gone (stderr only). `tests/run-tests.sh` passes the a2mcp transcripts, the `mem` probe, `kbd-latch` and the a2io stderr check. No apple2tc digest changes.

### A3. `run-tests.sh` must not delete a tracked file (F5) — S

Either drop `codeat.b33` from the `rm -f` on `tests/run-tests.sh:533`, or
`git rm --cached tests/codeat.b33` and add it to `.gitignore`. It is rebuilt
from `codeat.s` on line 109. Prefer the second (it is a build product). User
confirms to do the second.

Done when: `git status` is unchanged after a full `run-tests.sh` run.

**Result (2026-12-13):** done, commit `02fda4d`. `tests/codeat.b33` is untracked and ignored. A full run leaves `git status` clean for it.

### A4. Plain-entry guard policy (F2, F3) — M, **[user decision]**

Question for the user: when the planner *drops* a state's evidence for an entry
(an unexecuted known opcode, a seeded fragment, or an invalid block), should the
entry check its bytes at run time?

* **Option 1 (recommended): guard only entries whose evidence was dropped.**
  Selected by the user, do this one.
  Record such entries in a new `UnitPlan::guardedPlainEntries` set
  (`GenerationPlan.cpp`: in `introducedBlockIsStable()` when `holdsBlock()`
  returns false for a state whose byte differs; `VariantPlan.cpp`
  `buildSiteTables()`: entries in `filteredUnexecutedEntries`). Emit the
  existing fixed-entry opcode check for them even when the table is `Plain`:
  `PrintSimpleC.cpp` `emitUnitCases()` (the `Plain` branch, around line 309) and
  `GenIRPlan.cpp` `genPlanEntry()` (the `Plain` branch, around line 238).
  If the dropped state differs only beyond the entry opcode, guard all the
  body's bytes that differ, not just the opcode (one compare per byte;
  reuse the `fixedEntryOpcodes` printing shape). Cost: only the affected
  entries; EOS and Bolo outputs change.
* **Option 2: guard every plain entry's opcode.** This also makes F3 pass. It
  costs one compare per block entry everywhere and changes every digest.
* **Option 3: accept.** Rewrite both tests to expect the current behaviour and
  document the gap in Section 4.11 of the regions plan. This contradicts the
  standing "fail-closed for unseen opcode/site tuples" rule.

With option 1, F3 stays a recording-coverage limit (no recording shows the
poke): change `site-control-flow`'s "patched" expectation to "runs the recorded
body" and say so in the test. Get the user's agreement for that change.

Tests:
* `bash tests/generation-local-multi-test.sh cmake-build-debug` passes. The
  `$0710` check either finds "introduced block is not stable" or finds the new
  guard; update the grep to whichever message the guard prints, which must be
  `Unsupported local generation at $0710`.
* New unit test in `tests/apple2tc/variant-plan-test.cpp`: a filtered
  observation produces a guarded plain entry.
* The behaviour tests in both back ends, and an EOS replay
  (`decoded/eos/README.md` commands): it must still reach 13,000 frames.
  Report any new stop as a finding, not a failure to hide.

**Result (2026-12-13):** done, commit `69e1036`, option 1 as selected. A dropped state that conflicts with a plain entry's body adds the bytes where it differs from the kept body to a guard (`SiteTableInventory::guardedPlainEntries`); Simple C and IR-C check them before the body. `tests/generation-local-multi-test.sh` passes (the `$0710` case now expects the guard), and the new `plainEntryAddresses`/`addDroppedDifferences` unit test passes. Digests changed: `bolo-patched-3-first1024` (both forms) and `bolo_base` (`--no-replacement-regions`), only by added guard blocks (with the guard blocks stripped the output is identical). IR digests unchanged. EOS: the "Unsupported local generation" checks go from 10 to 170 (the new ones are guards), replay of `eos.keys` to 13,000 frames has identical per-frame hashes to the parent build and no guard fires. **Open:** `site-control-flow` `patched` still fails (F3). Its expectation change needs your agreement (see the decisions below).

**Decision (2026-12-14, user): keep the current guard set.** The size cost
(about 3,400 new guard blocks in `bolo_base`) appears only in the
`--no-replacement-regions` output. That flag is likely to be removed, because
its output is not byte-compatible with old generated code anyway. So the
guards stay as they are, with no single-`if` re-encoding. **Closed.** The
greedy hitting-set guard (c6127e4) is good enough for now. Reopen this only if
a later issue shows the cost matters, for example if the flag is kept after G3.

### A5. Rebuild the seed-conflict checks — S

I11 removed two seed-conflict checks with the legacy language-card fixture
family (IR plan, "Stage I11, revised"). Rebuild them on a generation-capable
recording: assemble a small fixture, collect it with `a2run --collect`, edit
`FirstInstructions` in Python like `generation-local-multi-test.sh` does, and
check both the "covered" (accepted, `tests/seed-conflict-covered.json`) and the
"uncovered" (refused) cases.

Done when: both checks run in `run-tests.sh` and pass.

**Result (2026-12-13):** done, commit `d184b04`. `tests/seed-conflict-test.sh` (run from `run-tests.sh`) rebuilds both checks on an `a2run --collect` recording: uncovered is refused with `conflicting first-observed bytes at $5001 (instruction PCs $5000 and $5001)`; covered is accepted and reports `Unseeded 1 conflicting`. Both for `--simple-c` and `--irc1 -O1`. The tracked `tests/seed-conflict-covered.json` from the I11 era had no references left and was removed (decision 10).

### A6. Test and document the region split-entry rule (F1, F8) — S

`b73afda` lets a common-unit block that falls through into a region entry end
there (`collectVirtualBlocks(..., spec.inReplacementRegion)` and
`regionSplitEntries` in `GenerationPlan.cpp` `planUnit()`) instead of marking it
"block crosses replacement region boundary".

Steps:
1. Fixture `tests/generation-region-fallin.s`: main code at `$0300` whose last
   instruction before a region falls straight into the region's first entry;
   the region is relocated or overlaid as in `generation-region-relocate.s`.
   Add it to the case list in `generation-local-behavior-test.py` with
   `REGION_ARGS`.
2. Check that the generated output has no "block crosses replacement region
   boundary" for that entry, and that the replay matches the interpreter in
   Simple C and IR-C (-O0, -O3).
3. Check that a fall-in at an address that is *not* a region entry still fails
   closed.
4. Add a paragraph to the regions plan Section 12 (or 4.7) describing the rule.

**Result (2026-12-13):** done, commit `7b4378c`. The split rule needed no change. The new `tests/generation-region-fallin.s` has the common block at `$5FF8` falling into the region entry `$6000`. `$6000` also needs a JSR: without it, `$6000` is never a block start, and the generator refuses `$5FF8` with `block crosses replacement region boundary` (the fail-closed case). `tests/generation-region-fallin-test.sh` checks both. The behaviour table has `region-fallin`, which passes in Simple C and IR-C at -O0, -O1 and -O3. **Open:** the paragraph in the regions plan section 12 is not written (that file has your uncommitted edits).

## 5. Track B: small correctness and cleanup (after Track A)
**Decision (user, 2026-12-14): change the F3 expectation.** Done in the
`site-control-flow` driver and behaviour test: the "patched" run must now run the
recorded body (stores `0x44`/`0x11`), not fail closed. The Python check no longer
requires the "Unsupported local generation at $0400" abort. Suite: all pass
except the pre-existing `probe/mem.expected` line (see decision 2).


### B1. `s_io_owed` hygiene (F6) — S

1. `include/apple2tc/system-inc.h` and `system2.h`: reset `s_io_owed = 0` in
   `CYCLES()` (Simple C) and at `AddCycles` in IR-C
   (`IRC1::printAddCycles`). Then an access from a non-instrumented instruction
   uses the block-end count, as before 11.26.
2. Add a test fixture: `LDA $C030` / `STA $C030` 4 and 14 cycles apart, and an
   `INC $C030`, compared to the interpreter's speaker callback stamps (the a2io
   test in `run-tests.sh` already counts edges; reuse its driver).
3. Write down in plan 11.26 that page-crossing cycles and the RMW double write
   are not modelled (or model them: the interpreter's per-access cycle for RMW
   is `cycles - 1` for the first write).

Output change: one statement per block. Explain the digest changes.

**Result (2026-12-14, partly done, uncommitted):** item 1 and the layout change.
`CYCLES()` in `system-inc.h` and `system2.h` now sets `s_io_owed = 0`, so the
block no longer needs a zero statement after it. `printSimpleCInst` tracks the
value the generated code holds (`Disas::beginSimpleCBlock()`, `scIoOwed_`) and
emits `s_io_owed = N;` only when an I/O-capable access needs a different value,
placed after the `/* $XXXX OP */` comment so the comments stay in one column.
Simple C only. Checked by normalising the output of 26 generation fixtures and
`robotron`/`bolo` (HEAD build against the working build): 25 outputs changed,
and with the `s_io_owed` statements removed none differ. Zero statements right
after `CYCLES` went from 366 to 0. The remaining 145 zeros are in-block resets
after a non-zero value. IR-C (`GenIR`, `IRC1`) still emits `SetIoOwed` as
before, so its output is unchanged. Test expectations moved to the new layout
(`run-tests.sh` selfmod-overlap and language-card checks), and the multi-source
digest was re-pinned after checking that the only difference is the moved
statement. **Not done:** item 2 (the `LDA`/`STA $C030` timing fixture) and
item 3 (the note in plan 11.26).

### B2. Warn once per `BRK` address (F7) — S

`PrintSimpleC.cpp` (BRK case around line 1007) and the IR-C equivalent: wrap
the `fprintf` in a per-site `static bool warned` check, so each `BRK` address
warns once. Test: a fixture that executes one `BRK` twice prints the warning
once.

**Result (2026-12-13):** done, commit `f57242a`. Simple C wraps each BRK site in a per-site static flag, so it warns once. IR-C prints no BRK warning, so nothing changed there. Digests: `bolo-patched-3-first1024` and `bolo_base` change, only by the wrappers (618 sites in `bolo_base`). **Test gap:** a fixture that runs one BRK twice cannot reach the second BRK here. The BRK goes through the ROM vector, which the recording does not cover, so the generated program stops at `Unrecorded code`. The guard is checked in the generated source, not by a run.

**Decision (user, 2026-12-14): closed.** The test gap stays as it is.

### B3. Per-field startup diagnostics (follow-up 1.1) — S

`apple2tc.cpp` `sameMachineMapping()` returns one bool. Replace it with a
function that returns the name of the first differing field
(`Disk2Mounted`, `LanguageCardStart.bank1`, ..., `prewrite`) and print it in the
"Incompatible run-data machine mapping" message. Also document
`BaseStats.decimalSet` as "derived: any source" (only IR reads it,
`GenIRPlan.cpp` `runPlan()`; Simple C always emits decimal code), and decide
whether `LanguageCardTracking` must be equal across sources. Add one negative test per field to the
Python block of `generation-local-multi-test.sh` (the `check()` helper is
there). Then mark follow-up 1.1 done.

**Result (2026-12-13):** done, commit `3f6b1da`. `firstMachineMappingDifference()` names the first differing field, and the refusal prints it. Decisions in the code: `LanguageCardTracking` is not compared (a statistic, not the mapping); `BaseStats.decimalSet` is documented as derived from any source. `tests/generation-local-multi-test.sh` has one negative test per startup-mapping field in the recording.

### B4. Region-unit counters (regions plan 12.3 item 4) — S

`A2TC_TIMING phase=planning counters` covers only the common unit. Add totals
for region units and store units (bodies, keyed entries, unsupported entries,
dynamic operands inside regions). No output change. Test: run with
`A2TC_TIMING=1` on `generation-region-overlay.s` and check the new fields.

**Result (2026-12-13):** done, commit `8dd2ceb`. A second `A2TC_TIMING phase=planning units` line totals the region units and the store units (units, bodies, keyed entries, unsupported entries, dynamic operands). `tests/generation-unit-counters-test.sh` runs the overlay fixture and checks two region units and non-zero bodies. No digest change.

### B5. Fail-closed fixture for a region without a signature (regions 12.3 item 3) — S

Fix 3 of regions-plan 12.2 (`dropRegionsWithoutSignature` in `apple2tc.cpp`)
has no test. Add a unit test in `tests/apple2tc/replacement-regions-test.cpp`
with a synthetic plan where one installed version survives the uninstalled-row
retry. It must be dropped before folding. Check also that the emitter's backstop
is never reached.

### B6. Local variant inside a region version (regions 12.3 item 1) — S

Extend `generation-region-overlay.s` so overlay B patches one of its own
opcodes between two calls (the collector needs an opcode change, regions 11.2).
Expect an `s_sites_r6000v<B>_*` table, none for A's entries, and interpreter
parity in both back ends.

## 6. Track C: tooling and evidence

### C1. `--run-data-generations` (follow-up 1.3) — M

Add `--run-data-generations=N[,M,...]` to `apple2tc`. Contract:
* N > 0 counts generation 0; omitted means all.
* N larger than the recording's count is allowed - this way multiple
  run-data files can be limited by one number and multiple numbers
  don't require knowing the exact generation count per run-data file
* One value applies to every `--run-data`; a list maps to the files in
  command-line order and must have one value per file.
* Generation-indexed data (`generations[]`, `InstructionVariants` with a
  generation, region provenance) is cut. The recording-wide fields
  (`FirstInstructions`, `Branches`, `BranchTargets`) are kept, as
  `tools/runtrim.py --generations` does.
* Apply it in `RuntimeData` loading, before region inference and state
  building.

Tests: for N=1, an intermediate N and the full count, the generated C equals
the output for the matching `runtrim.py --generations N` file. Add error-path
tests (0, too large, wrong list length). Document the difference between a
prefix of a long recording and a recording collected with a limit.

The follow-up plan asks whether `--run-data=a.json,b.json` should replace
repeated options. **[user]** decided : support both options, including
combinations of the two syntax options.  run-data files are added in order
and paired with the corresponding `--run-data-generations=N[,M,...]` options.

### C2. Decoded-example workflow script (follow-up 1.4) — M

`tools/decode-example.sh` (or `.py`): arguments for build directory, input
image or disk, key file, frames, ROM/disk options, `--code-at`, output
directory. It runs `a2run --collect`, then `apple2tc --simple-c` and `--irc1`,
and writes a `provenance.json` with hashes and paths of tools, inputs and
recordings, the exact commands, requested and actual generation counts (C1),
exit codes. It refuses to write into a non-empty directory unless
`--overwrite` is given. Test: two runs into fresh directories give identical
`provenance.json` apart from timestamps. Document it in `decoded/eos/README.md`.

### C3. Parity harness (regions G3, language-card G3) — L, **[user]**

The generated programs start at cycle 0 without a ROM boot; key files are
stamped in absolute cycles. Comparisons with `a2run` therefore differ from
frame 0 for reasons that are not the generator's (regions 11.1, card 11.19).
Design first, in a short section added to this plan:
* a start-state option for generated programs (start from a recording's frame-0
  RAM and cycle), or
* a key-offset option for the front end.
Then implement the chosen one in `lib/a2host` and add a script that compares
per-frame hashes, RAM and registers at a frame. Done when Bolo base and
pinball 1 compare equal for their recorded windows, or the first difference
is explained.

### C4. Key-driven recordings (regions G4) — M, **[user]**

Collect recordings that exercise more code: EOS mission load (`eos_menu_*.keys`
exist), pinball play, Bolo play. These are inputs for D3, D4, F2 and D5. Record
the commands in `decoded/<game>/README.md`. Do not commit disk images.

## 7. Track D: coverage and fidelity of generated programs

### D1. Mid-routine re-dispatch (regions G2, waived) — M

The fix is written down in regions plan 11.6 ("Expected fix") and the untracked
fixture `tests/generation-region-mid-routine.s` exists. Steps:
1. Write the acceptance fixture described there: a version whose block rewrites
   its own signature byte to another version's content, followed by an
   instruction whose old and new opcodes give different RAM. Check that it
   fails at HEAD.
2. Give the region unit's virtual-block splitter the signature sites as extra
   suffix sites (`splitVirtualBlock()` in `VariantPlan.h`, through
   `UnitSpec`).
3. The fixture passes in Simple C and IR-C. Store units use the same splitter:
   check `language-card-behavior-test.py` still passes.
Delete or adopt the untracked `generation-region-mid-routine.s`.

### D2. EOS region `$092A`/`$0986` "base block mismatch" — M

The two remaining unsupported entries in the EOS region (card plan 11.20).
Explain them with `A2TC_VERBOSE=1` and the state dumps. Fix or document as a
recording-coverage limit. Depends on A4 (the fix may interact with the guard).

### D3. EOS menu-0 `BRK` placeholders — M, after C3/C4

The headless menu-0 run hits generated `BRK` placeholders at `$AA22`, `$AA02`,
`$93F7` (card plan 11.26, not examined). Decide for each: code the recordings
never reached (needs C4), or a planner error.

### D4. Cycle difference of one between IR-C and Simple C — S

IR-C is one cycle lower than Simple C at some frames (Bolo frame 1: 17052 vs
17053; IR plan I9). Single-state shows the same. Find the instruction (compare
`--trace` of both at frame 1) and fix the back end that is wrong.

### D5. Dynamic control-flow targets (follow-up 1.2) — L

As written in the follow-up plan, item 1.2. Start with the inventory step only
(fixtures for self-modified JMP, `JMP (ind)`, table-selected JSR/JMP; report
what the recordings give). Implementation needs a design review.

### D6. Robotron frame-396 back-end divergence — M

Simple C and IR-C of the same recording diverge at frame 396 in both
single-state and generation output (IR plan I9). Not a generation problem, but
it blocks a clean back-end parity claim. Bisect with `--trace`.

## 8. Track E: retire the old recording format (IR plan D1 (c), D2)

### E1. Re-record the committed decoded examples — M, **[user]**

`robotron.json`, `snake-byte.json`, `decoded/rom/run.json` and
`tests/dclear.json` lack `FirstInstructions` or `Disk2Mounted`. Re-record them
with the current `a2run`, regenerate, and compare frame hashes with the old
outputs. Snake-byte's golden frame files change: the user approves.

### E2. Refuse old-format recordings — S, after E1

`apple2tc.cpp`: an old-format recording becomes an error ("re-record with a
current a2run, or normalise with `runtrim.py --compact`") instead of a note
and the single-state path. Update the workflow matrix rows "old recording" and
"old plus new".

### E3. `--inline-str` in generation output (IR plan D2 (b)) — M, after E1

Only snake-byte's extern builds use it. Add the inline-string continuation to
the generation `Disas` and the planner, then drop the `--inline-str` fallback
in `apple2tc.cpp`.

### E4. Shrink the single-state path — M, after E2, E3

With no old recordings and no `--inline-str` fallback, the single-state path is
used only for no-`--run-data` input, `--no-gen`, `--coverage` and `--asm`.
Remove code that only old recordings reached. List each removal in the commit.

## 9. Track F: research, gated on evidence

### F1. Keyboard-path exploration (follow-up 1.6) — L, **[user]**

Unchanged from the follow-up plan. Needs a design review before any code.

### F2. Regions inside card RAM (card plan L10) — L

Only if a C4 recording shows a replacement of at least T executed bytes inside
one card store. Design review first (card plan Stage L10).

### F3. Revisit end-of-block mapping reads (card plan T9, option 2)

Only if a workload shows a measurable cost (card plan 11.23 gives the trigger
and the method).

**Status (2026-12-14): closed, no change.** Card plan 11.23 measured the inlined
mapping check on EOS (mapping-related cycles 4.8% of the total) and decided to
keep the end-of-block read. This is not the same question as the
`site-control-flow` "patched" expectation, which is still open (decision 1).

### F4. IR-C run time — M

IR-C programs run about twice as long as Simple C (IR plan I9: EOS 0.68 s vs
0.36 s). Profile one (EOS, `perf`) and report where the time goes before any
change.

## 10. Track G: final validation (follow-up Phase 5)

### G1. Compatibility and replay matrix (follow-up 5.1)

Run the full suite and the workflow matrix. Replay bounded Bolo, EOS and pinball
1-3 in both back ends and record frame, PC, RAM/register oracle, output hash and
unsupported count in a table here.

### G2. Performance review (follow-up 5.2)

Repeat the generation-performance benchmark matrix
([performance plan](2026-12-11-generation-performance-plan.md)) and compare.

### G3. Documentation and cleanup (follow-up 5.3)

Update CLI help (`apple2tc.cpp` `printHelp()`; `--no-gen` is not listed),
`CLAUDE.md`, `decoded/*/README.md`, and remove temporary compatibility code
whose consumers are gone. Mark the follow-up plan done.

## 11. Items closed without a task

| Item | Where | Why closed |
| --- | --- | --- |
| Everything in the 2026-11-17 to 2026-12-11 generation plans (switching, block dispatch, local validity, simplification, performance) | those plans | superseded: `--generation-local-validity` became the default generation output; the plans are closed historical records |
| Follow-up 1.5, 1.7, Phases 2-4 | follow-up plan | done |
| Regions 12.3 item 5 (`--rom`) | regions plan | decided in card plan LD8, fixture in L0 |
| Regions D8 | regions plan | closed by card plan L0 |
| Card LD6, LD7, T1-T10, `--language-card` | card plan | decided and done (11.10, 11.24, 11.25) |
| Card 11.22 (I/O timing) | card plan | done in 11.26 |
| IR plan L8, L9, I10 | IR plan | done |
| IR-C store recheck counters approximate | IR plan I8 | accepted, diagnostic only |
| `--ret-addr` needed for DOS programs at IR-C -O2/-O3 | IR plan I9 | documented limit |

## 12. Fixes made outside the task list

**Probe `io` line, decision 2 (2026-12-14): closed.** `probe/mem.expected`
expects `io FF FF`, which was right all along. The host `ram_peek` routed
`$C0xx` through `peek()`, so a probe read ran the soft-switch side effects.
Fixed by the `ram_peek` change below. The expectation is unchanged.

**`ram_peek` (commit `a9c5032`, 2026-12-14).** Master's `ram_peek` was a raw
buffer read with no I/O decoding. The language-card branch (`7a0069e`) routed it
through `peek()`, so host reads of `$C0xx` could trip soft switches. Now: below
`$D000` it reads the buffer (matching the generated runtime's `s_ram[addr]`);
from `$D000` up it uses `inspect()`, the CPU's language-card view with no side
effects (matching `io_peek_upper`). Checks: full suite passes, generation digests
unchanged.

**`ram_poke` (commit `a3afc46`, 2026-12-14).** Below `$D000` it writes the buffer
directly, so `$C0xx` writes do not trip soft switches. From `$D000` up it goes
through `poke()` to the language card, which stores the byte in the bank the CPU
would write, or drops it when that bank is write-protected. The boot fill in
`a2host.c` writes `$0000`-`$FFFF` through `ram_poke`, so it no longer triggers
`$C0xx` switches. Checks: full suite passes; an EOS replay from ROM (20,000
frames, `eos_menu_1` keys) gives identical per-frame hashes before and after.

**Probe comment (same commit).** `lib/a2host/probe_vm.c` `OP_PEEK8` now describes
the `ram_peek` split above.
