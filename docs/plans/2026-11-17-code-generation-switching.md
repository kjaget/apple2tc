# Code generations in generated C

**Next implementation direction:** The proposed
[local-validity revamp](2026-11-26-code-generation-local-validity-implementation.md)
replaces whole-state-scaled runtime selection with shared semantic bodies and
write-driven local validity, while retaining fail-closed handling for writable
entries with evidenced alternatives. It covers Simple C, collector/decompiler costs and eventual
IR-C, and includes cleanup of unnecessary Simple C changes and isolation or
removal of optional instrumentation. The long-term goal is one unified
generator, generation-aware by default, with one-body cases specialized
without unnecessary choice dispatch. The plan compares resolving validity on
writes versus the first entry after a write; either way, unchanged subsequent
entries use cached validity rather than revalidating a signature. The older
iteration notes below document implemented behavior and historical proposals;
the revamp is not yet complete.

**Current priorities:** The local-validity implementation is in progress.
After bounded performance triage, finish replacing the older
generation-aware emitter before integrating another code-view representation;
keep ordinary Simple C until its separate compatibility/default gate.
Subsequent local-option and large-replacement work should evolve the remaining
path rather than maintain another parallel production emitter. The old
generation-aware output was an incomplete learning exercise, not a practical
source-shape or behavior oracle: favor the newer local-validity path and
interpreter comparisons. Retire comparison-only and legacy-only machinery,
and audit whether any collector JSON fields and corresponding reader code
exist solely for that old implementation. Preserve independently needed
evidence and old-recording compatibility under a documented policy. See Phase
7r and the revised sequence in the
[implementation plan](2026-11-26-code-generation-local-validity-implementation.md).
Its completion gate includes a repository-wide code and data-structure review
from `0a0040adf40c8b149d0e766f4a770d7f704e43f0`, including run-data JSON
additions, to remove legacy-only machinery and justify retained shared code.

The primary objective is useful execution of real programs in `decoded/`,
ultimately through IR-C. Use small extractions for iteration and synthetic
tests for demonstrated failures or necessary invariants, not speculative
universal-6502 coverage. This is not permission for program-specific or
opcode-pair special cases: generalize the instruction and control-flow
patterns observed in real programs so similar future code can benefit. For
example, RTS/STA alternatives call for general changed-length and changed-flow
handling, not an RTS/STA-specific rule. Compare supported execution with the
interpreter and report missing evidence and limitations. As IR-C integration identifies
common processing, factor generation analysis out of `PrintSimpleC.cpp` for
both backends while leaving C-specific formatting and emission there; do this
as part of IR-C design, not as a separate prerequisite.

Add a simple repeatable workflow for collecting and naming decoded-example
recordings and matching generated C, starting with Bolo. Investigate an
`apple2tc` option to process a leading generation count directly from one full
recording, avoiding multiple dependent trimmed JSON files and enabling quick
comparisons of which local options each prefix exposes. Current `runtrim.py`
retains whole-recording global observations, so its prefixes are not
equivalent to separately collected short runs; a direct option needs an
explicit evidence contract. The loader currently parses the entire JSON
first, so a downstream limit alone does not eliminate parsing costs. Preserve
input provenance and avoid overwriting canonical or user-owned files. Phases
7t and 7s of the implementation plan contain the detailed tasks.

**Updated recording-coverage assumption:** The user has revised the earlier
requirement to guard all writable code. The new path should omit generation
guards for entries with no evidence of changing opcodes, even in RAM; missing
modifications are a run-data collection coverage problem. This is an
assumption, not proof of immutability: an unrecorded mutation may cause stale
generated code to execute without a diagnostic. Preserve full local
validation for tracked alternatives, dynamic-operand and overlap semantics,
and explicit unsupported-mapping checks. Revisit the rules when generated
Simple C or IR-C fails to match `a2run` or `a2emu`: investigate recording
coverage and iteratively make the smallest changes needed for observed Apple
II software behavior. Synthetic fixtures can reproduce demonstrated failures,
but hypothetical cases alone should not drive unnecessary complexity. The
earlier discussion below and completed phase
results are historical where they contradict this direction. See the current
contract and ordered tasks in the local-validity plan.

**Disk II ROM:** Match the emulator's optional Disk II ROM: record whether a
disk is mounted at collection start as one run-wide flag, and initialize the
same ROM image when present. Older recordings without the flag require an
explicit presence choice or a new recording. The flag does not supply disk
media or describe changes of disk presence during a run. As with RAM,
untracked entries rely on recording coverage, not host-wide enforcement of
an immutable mapping. Handle observed mapping divergences iteratively.

Cycle equivalence for the revamp is among `a2emu`, `a2run`, generated
Simple C and IR-C under the project's shared simplified model: indexed
page-crossing penalties are intentionally omitted. The external Bolo CSV
comes from a different emulator and is not a cycle-count oracle for these
engines.

Status: living design document. The first low-memory iteration and its
test-driven steps are described in the [implementation plan](2026-11-20-code-generation-switching-implementation.md).
Later questions and optimizations remain open. Record implementation findings
and changes of direction here as the work progresses.

**Next direction:** The first working emitter validates before every
instruction, which is not the desired generated-code shape. The proposed
replacement is block-oriented, write-driven invalidation, developed in small
human-reviewed iterations; see the
[block-oriented implementation plan](2026-11-25-code-generation-block-dispatch-implementation.md).
The initial emitter and its tests were a historical baseline, not the
preferred final structure or a required parity target. A newer Bolo recording also shows hundreds of
independently changing opcode sites, so the longer-term direction is to share
code by block/site variants rather than require a separate whole-program body
for every combination. The first local-site implementation is followed by a
single shared PC dispatcher: common PC bodies are emitted inline and only
distinct per-PC bodies dispatch on generation. The 96-checkpoint Bolo sample
is 17.4% smaller after this change, but remains 88.4 MB and has not been
replayed; see the staged measurements below and the block-oriented plan.
The current Bolo evaluation separates startup from steady state: `bolo-1.json`
comes from `bolo-relocated.b33`, while the longer `bolo.csv` likely comes from
base `bolo.b33`. Their startup traces must not be aligned. In the steady-state
`$9D00`-`$A000` opcode comparison, all CSV-observed values occur in the JSON
post-overlay sets; 170/189 addresses match exactly, and at 19 the JSON includes
an additional RTS variant not seen in the CSV. The base trace independently
verifies relocation of 16,355 bytes from `$4000`-`$7FE2` to `$6000`-`$9FE2`:
`$1127` copies them in descending order, and the first fetch in the destination
range occurs 55 cycles after the final store, following a `JSR $9233`. This is
a separate startup transition; its final `$6000` write is data, not an observed
instruction site. The relocated JSON has no saved code segments in mapped
`$6000`-`$80FF`, where 2,469 observed instruction starts differ from the base
image; it cannot supply the post-copy candidate for base-Bolo execution.
A fresh 800-frame `a2run --collect` from `bolo.b33` reaches `$9233`, but its
first saved generation at `$961A` covers only 923 of 1,945 changed mapped
opcode sites. Collection is therefore feasible but incremental, not a coherent
relocation snapshot. Later cumulative states do contain the copied opcodes at
all 1,945 changed mapped sites. The exception is 189 PCs in `$9DAE`-`$9FE2`,
first fetched only as patched `$9D`/`$60`; their pre-patch copy bytes never
appear in generation data. The existing `--snapshot-at=9233 --snapshot-out=...`
capture verifies the full 16,355-byte copy, but is not needed for code bodies
that are never executed before patching. See the block-oriented plan.

A representative gameplay run from the unmodified base image,
[`bolo_unpatched.json`](../../decoded/bolo/bolo_unpatched.json), records 375
two-opcode sites (`$60`/`$9D`) with fixed per-site operands: 189 in
`$0CF4-$0F28` and 186 in `$9DB4-$9FE8`. All 375 occur in `BranchTargets` and
are recorded as `Branches` sources whose RTS edge returns to `$9618`. More
specifically, the recorded branch map
associates the operand-modified `JSR` at `$9615` with 380 destinations,
including 373 mutable sites; the other two are not in that target set and have
no recorded incoming `Branches` edge, so treat them as fall-through candidates.
Seven destinations have fixed opcodes. This points to one
dynamic call into contiguous screen-write sequences, not 375 independent
generation-selected bodies. Inventory each call target's fall-through suffix
and first RTS before counting distinct bodies or dispatches. The long CSV
identifies `$960F` as the RTS writer and `$961A` as the STA writer, with
`$9584`/`$9586` initializing the two ranges and `$1127` remaining the separate
relocation writer. The gameplay JSON also marks 21 PCs with changed operands
(six show operand-byte alternatives in saved segments); keep these dynamic
operands separate from opcode-body alternatives. Exact measurements and
trace-alignment cautions are in the block-oriented plan.

The same capture contains 5,361 distinct joint vectors across those 375
opcode bytes. The current snapshot canonicalizer compares full memory, and
the later Simple C candidate comparison still distinguishes instruction-size
changes at local sites (`RTS` is one byte; `STA abs,X` is three). Therefore the
local switches do not yet factor those combinations out of whole-state
candidate identity. Before full-source generation, measure candidate/body
counts without emitting the full file and preserve fail-closed handling for
unobserved joint combinations.

## Goal

Support programs that replace executable instructions at addresses they have
already used, while retaining static, optimizable basic blocks. A generated
program must select the appropriate previously generated code as a consequence
of the program's actual memory and control-flow behavior, not at a recorded
cycle count. Different user input can change both when and whether a replacement
occurs.

This must work in ordinary low memory. The design should also extend to code
whose visible bytes change when the language card selects ROM or a RAM bank,
without requiring a separate decompiler architecture for upper memory.
Language-card behavior need not be the first implementation step.

### Why static code matters

The desired output is not an interpreter that fetches and dynamically decodes
each opcode. Fixed-opcode basic blocks expose operations and control flow to
Apple2TC's IR and optimization passes. [Part 6 of the Apple2TC blog][blog-ir]
explains why decomposing 6502 instructions into explicit IR operations makes
their data flow and side effects analyzable. [Part 7][blog-opt] demonstrates
local SSA conversion, dead-code elimination, constant folding, and a
conditional branch becoming unconditional when its condition is proven.

The longer-term goal is readable, maintainable C as well as runnable C.
[The Snake Byte design](../superpowers/specs/2026-08-02-snake-byte-proper-c-design.md)
aims for real functions, structured control flow, and meaningful names rather
than an emulator expressed in C. Requiring opcode reads and dynamic decoding
at every PC would make both optimization and that transformation harder.

An instruction's **opcode** determines its static operation and instruction
size. Its **operand** may still need a runtime memory read if modified or if a
different mapping exposes a different value. Unchanged operands should remain
constants where sound. Operand changes alone should not automatically require
a new opcode generation. However a single isolated operand could be a candidate
for a new generation if hard-coding that value would lead to meaningful optimization
opportunities. That last bit would be a later goal rather than part of the 
initial implementaion.

### Proposed unit identity and compact keys

Investigate building each block or safe-continuation unit in three stages:

1. Inventory its full set of possible instruction starts and opcode values
   across evidenced bodies, including overlapping streams, changed lengths
   and control flow. Record static operand dependencies separately; an opcode
   in one stream may be an operand in another.
2. Identify which of those bytes can be modified by supported writes or
   mapping changes. Use evidence to find candidates, but do not infer
   immutability merely because no writer appeared in a recording. Include
   static operands where their value is part of a body.
3. Among the relevant PC/address values, seek a small key that distinguishes
   the distinct supported bodies for that entry, not generation numbers.
   One changing opcode may distinguish two bodies even if several opcode
   bytes differ. Use more addresses when no single address distinguishes the
   bodies; duplicate generations with the same body need no distinction.
   If necessary, consider static operand bytes as well. This is a minimization
   guideline, not a requirement for an expensive global optimum.

The key is for **selection**, not proof that the rest of the block matches.
For example, observed `(P,Q)=(A,B)` and `(C,D)` are distinguished by `P`,
but `(C,B)` selects the second key while retaining a stale `Q`. Treat such an
inconsistent block as unsupported when entered: report an error before
executing it, and suggest collecting more run-data or inspecting a missing
write if appropriate. This diagnosis does not assume the recording is
complete, nor does more data automatically make the state safe.

Compare ways to enforce that contract without paying for a full scan on every
entry: track all relevant static bytes on writes and cache validity, prove a
specific correlation for all supported paths, or conservatively retain the
complete signature when no proof or compact validation exists. Merely
tracking the key, assuming a final write, or relying on recorded write order
cannot detect the example above. Partial updates may exist between writes;
only execution of an invalid affected entry must fail. Preserve targeted
continuations and independent locally valid compositions, and evaluate the
same representation for Simple C and IR-C.

### Multiple run-data recordings

Several run-data JSON files for the same program can expose additional bodies
and control-flow edges. The implementation now accepts repeated `--run-data`
options and reconstructs histories independently; Phase 7a in the
[implementation plan](2026-11-26-code-generation-local-validity-implementation.md#phase-7a-multiple-run-data-files)
records the implemented merge, compatibility checks, limitations and review
status. Earlier notes about a single-file loader are historical.

Treat each recording as an independent ordered history from its own start:
do not concatenate partial generation segments or invent a transition from
the end of one run to the start of another. Preserve source/entry provenance,
and merge compatible evidence only after reconstructing it in its own context.
Conflicting first observations are possible alternatives, not an arbitrary
winner. Review initial registers, image and memory mapping compatibility,
branch/operand metadata and missing evidence explicitly; reject incompatible
inputs with useful diagnostics rather than silently combining them. Decide
any further CLI and startup changes before implementation, preserve single-file
behavior, and test order independence of merged evidence where semantics allow
it. The detailed staged work and review gate are in the
[local-validity plan](2026-11-26-code-generation-local-validity-implementation.md).

The working hypothesis for compatible recordings is a common initial state and
corresponding large replacements triggered by the same store/overwrite
conditions, possibly at different cycles, with divergent paths primarily
revealing additional small local options. Compare available real recordings
to test this. When evidence supports equivalence, align the corresponding
large views and combine their evidenced local options with provenance; do not
concatenate histories or infer a cross-run transition. A saved generation is
not a complete write log, so missing or conflicting evidence must not be
treated as proof of the hypothesis. Keep views separate or report unsupported
behavior where their correspondence cannot be established.

### Constraints

- Preserve the semantics of registers, flags, stack, memory, I/O, control flow,
  and timing. A transition is not just a change to the next PC.
- Keep unaffected code shared where possible, so a hand-improved function or
  basic block does not have to be maintained once per generation.
- Prefer large stable optimization regions, but never execute stale
  instructions merely to avoid a transition.
- Avoid switching generations on every store to an instruction. It may still
  be necessary to track writes cheaply; transition only when needed and at a
  correctness-preserving boundary. The goal here is to ideally have large
  blocks of code swapped out at each such boundary rather than uncountable
  numbers of single instruction changes.
- Do not assume that a recording covers every possible input, code version,
  bank mapping, or control-flow edge. State explicitly what is supported and
  report unsupported execution rather than silently running stale code.
- The runtime cost of detecting changes and dispatching versions matters.
  Measure it separately from the size, readability, and optimizability of the
  generated code.

## What exists today

[Part 4 of the blog][blog-dynamic] introduces the original memory-generation
collector using BASIC's dynamically installed zero-page `CHRGET` routine. It
describes recording written-then-executed code and closing a generation before
an executed address is overwritten. This is useful prior art, not a complete
runtime generation-switching design.

The current [collector](../../lib/cpuemu/DebugState6502.cpp) tracks:

- `written` (formerly `memWritten_`) for addresses observed written; saved
  executable ranges are cleared from it, while other written addresses can
  remain marked.
- `execStart` (formerly `memExecStart_`) for instruction starts executed after
  their opcode address was written; `execFull` (formerly `memExecFull_`)
  marks the corresponding instruction bytes.
- A later write to a marked instruction start triggers `saveGeneration()`
  before the write. It saves the marked bytes from the then-visible memory
  view; collection also saves a final generation at the end.
- The save trigger does not compare the old and new opcode byte, so a
  same-value write can cause a redundant save. The callback runs before the
  write; suppressing a save safely requires reliable write values and
  preservation of other executed-byte and operand evidence that would
  otherwise be captured by that snapshot. See task 7 in the
  [local-validity plan](2026-11-26-code-generation-local-validity-implementation.md#7-improve-collection-and-avoid-redundant-generation-saves).
- `firstInstructions_` separately records the first observed instruction bytes
  at each collected PC and whether its operand was observed to change. The
  bitsets do not store those values; `execStart` and `execFull` are
  reset during generation saves.

These are collection-time observations, not a runtime switch mechanism.
The existing trigger is specifically a write to an instruction **start** that
was previously written and then executed. It does not by itself prove that
every earlier opcode version, operand update, or physical bank is represented.
In particular, a snapshot taken later under a different mapping can differ
from the bytes seen when the instruction executed.

### Existing recorded generation bytes

The run-data JSON already contains useful byte contents for multiple
generations, not just bitfields. Its `generations` array has an object per
saved generation, each containing `regs` and a `code` array. Each code entry
is a segment with an `addr` and a `bytes` array. The registers are captured
when that generation is saved, not necessarily when its code first executed.
For example, the committed [Robotron recording](../../decoded/robotron/robotron.json)
contains these two segments at the same decimal address, 19566 (`$4C6E`):

```json
{"addr": 19566, "bytes": [96]}
{"addr": 19566, "bytes": [165, 202]}
```

They occur in generations 1 and 2, respectively: `$60` (`RTS`) and `$A5 $CA`
(`LDA $CA`). The recorded segments in the directed experiment likewise
contain both `$A9 $11 $60` and `$A2 $22` at `$0900`. These bytes should be
used as evidence and tested as input to generation-aware disassembly rather
than discarded or recollected by default.

The qualification is that each `code` array is a **partial saved segment
set**, not a full memory snapshot or a complete instruction-by-instruction
execution trace. Segment membership derives from the bitfields above, and
the bytes are copied from memory at save time. Thus absence from a segment
does not prove a byte was unchanged, unexecuted or inherited, and the segment
does not by itself identify all instruction starts, operand changes or
runtime transition conditions. Preloaded code and the original binary provide
additional initial-state evidence; `FirstInstructions`, when present, provides
the first observed bytes per PC, but not every later version. A generation-aware
consumer should reuse these sources where sufficient, detect ambiguities, and
require additional observations or recollection only when needed.

### Bolo's independently changing opcode sites

Analysis on 2026-11-26 of the newer
[`bolo-1.json`](../../decoded/bolo/bolo-1.json) recording found 10,676
generation entries, 3,625 exact cumulatively materialized snapshots, and
3,623 distinct low-memory opcode vectors. Among instruction starts with
saved code evidence, 378 sites toggle between `$60` (`RTS`) and `$9D`
(`STA abs,X`). They form two dense ranges of 189 three-byte slots each:
`$0CF4-$0F28` and `$9DB4-$9FE8`. The `$9D` operand pair is fixed at each site
in the saved segments. This recording continued through gameplay; the earlier
7,614-entry recording used for the Iteration 4 measurements ended earlier in
program execution, so their counts are not directly comparable.

The sites do not change in lockstep: their saved-segment transition schedules
are distinct, with 5,890 `$60 -> $9D` and 5,884 `$9D -> $60` transitions.
The recording contains 3,604 fully evidenced joint configurations of these
sites, while independently composing two choices at each site has a
theoretical `2^378` possibilities. This is evidence for local variant
tracking, not proof that all combinations are reachable or safe to compose.
The recorded `Branches` are aggregated across generations and cannot validate
per-generation paths.

Some early candidate images also expose original binary bytes at addresses
that are later observed as instruction starts. In 187 toggling sites, these
bytes add an unobserved third candidate value; `$9DAE` and `$9DB1` have
candidate-only initial-image changes with no saved alternate opcode. Keep
input-image contents separate from execution-backed variants instead of
counting them as observed code states.

The implementation implication is staged: first reuse identical block or
region bodies while retaining whole-state selection; only after review and
independent-site tests should the runtime compose local site variants. This
avoids enumerating whole-program combinations without prematurely treating
partial generation segments as complete snapshots. The measurements and
small implementation tasks are recorded in the
[block-oriented implementation plan](2026-11-25-code-generation-block-dispatch-implementation.md).

[Disas::run](../../tools/apple2tc/Disas.cpp) currently loads recorded segments
into one address space; in the non-language-card path, an overlapping segment is
skipped. The language-card path fills previously unmapped portions, but does
not create independently executable generations. Simple C emits fixed
instructions and uses runtime operand reads where modification is detected.
The [EOS README](../../decoded/eos/README.md#experimental-language-card-support)
documents the current first-opcode limitation and incomplete EOS validation.

An earlier experimental implementation in commit `4684ad6` recorded upper
memory opcode variants and generated a nested opcode switch at each recorded
PC. It rejected unrecorded variants and guarded changed low-memory opcodes
rather than supporting them. This is useful prior art for diagnostics and
variant collection, but it dispatched per instruction, made all upper operands
dynamic, and did not provide general generation-aware CFGs or shared basic
blocks. It was superseded by the current first-observed-opcode approach.

## Concrete cases

### Directed low-memory experiment

This is the small experiment run against `origin/master` at `e095c14`. The
loaded binary does not include `$0900`; it installs and executes two routines
at that address:

```asm
        org     $300
        lda     #$a9            ; LDA #$11
        sta     $0900
        lda     #$11
        sta     $0901
        lda     #$60            ; RTS
        sta     $0902
        jsr     $0900
        sta     $0200

        lda     #$a2            ; LDX #$22
        sta     $0900
        lda     #$22
        sta     $0901
        ldx     #$00
        jsr     $0900
        stx     $0201
        jmp     $0340

        org     $340
done:   jmp     done
```

The interpreter reaches `done` with `$0200 = $11` and `$0201 = $22`. Its
recording contains `$A9 $11 $60` in one generation and `$A2 $22` in a later
one. The Simple C generator loads the first segment and skips the overlapping
second segment. It emits `LDA` at `$0900` with a dynamic operand, so the
generated run instead leaves `$0201 = $00`. A future directed regression
should compare both results and fail on this mismatch; it should not encode the
current incorrect result as the desired behavior.

### Current-branch directed fixtures

The first implementation task adds two reproducible fixtures. From `tests/`,
run `bash generation-switch-test.sh ../build` after building the tools. It
assembles the programs, collects with `a2run --collect --limit=20`, checks
interpreter snapshots and inspects fresh run-data. Run the optional
`bash generation-switch-test.sh ../build --reproduce` to compare current
Simple C with the interpreter; this currently exits with an error:

```text
Interpreter: $0200=11 $0201=22 $0202=11
Generated:   $0200=11 $0201=00 $0202=11
```

In [`generation-switch.s`](../../tests/generation-switch.s), `$0900` executes
`LDA #$11`, then `LDX #$22`, then the restored `LDA #$11`. At `$0380` the
interpreter has A=`$11`, X=`$22`, Y=`$00`, SP=`$FF`, status=`$20`, and the
three result bytes above. The recording contains:

| Index | Saved PC | Segment at `$0900` | Reason |
|---|---:|---|---|
| 0 | `$0300` | none | Empty initial entry created when collection starts |
| 1 | `$031E` | `$A9 $11 $60` | Saved before the opcode is replaced |
| 2 | `$0330` | `$A2 $22` | Saved before the opcode is restored |
| 3 | `$0380` | `$A9 $11` | Final save when the bounded collection stops |

`$0902` remains the original `RTS`; it was executed each time but is absent
from the later partial segments. `FirstInstructions` has `$A9 $11 $60` and
`operandChanged=true` at `$0900`, and records the `RTS` at `$0902`. This
flag compares later operand bytes with the first instruction's operand bytes,
even when the opcode itself has changed; it is not a per-version operand
history. The saved PCs identify collector events, not sufficient conditions
for switching at runtime.

[`generation-preloaded.s`](../../tests/generation-preloaded.s) first executes
preloaded `$A9 $11 $60` at `$0400`, then replaces it with the longer
`$AE $10 $02 $60` (`LDX $0210; RTS`). At `$0380` the interpreter has
`$0200=$11`, `$0201=$22`, A=`$60`, X=`$22`, Y=`$00`, SP=`$FF`, and
status=`$20`. Its initial generation is empty; the final saved segment
contains only the replacement bytes. The original bytes are available in the
input binary and `FirstInstructions`, not a saved code segment. This
demonstrates both the usefulness and the incompleteness of the existing
segments without establishing that every recording needs new fields.

### Existing programs

- [Robotron's recording](../../decoded/robotron/robotron.json) contains `$60`
  (`RTS`) and later `$A5 $CA` (`LDA $CA`) at `$4C6E`. Its
  [generated Simple C](../../decoded/robotron/robotron.c) writes those opcode
  bytes but hard-codes the `LDA` at `$4C6E`. The recording demonstrates the
  versions occur; it does not establish that an existing automated replay
  checks the affected path.
- [Bolo's recording](../../decoded/bolo/bolo.json) contains many overlapping
  snapshots; for example, `$0D4E` appears as `RTS` and as the start of
  `STA abs,X`. [Bolo](../../decoded/bolo/README.md) remains a work in progress.
  These small, repeated changes characterize steady state. Separately, base
  `bolo.b33` relocates a broad code range during startup; keep that startup
  transition distinct from the local RTS/STA changes.
- [Snake Byte's README](../../decoded/snake-byte/README.md#regenerating-the-run-data)
  discusses its recorded generations; the
  [decompilation playbook](../decompiling/playbook.md#self-modification-is-rarer-than-the-warnings-suggest)
  explains why its warnings mostly describe startup relocation or false
  positives, not steady-state opcode replacement.
- EOS appears to load large code and data overlays from disk, potentially
  replacing intro code with gameplay code. This is a working hypothesis to
  verify, not an assumed property of every transition. Its README records a
  changed opcode at `$A806` and known interpreter/generated video differences.

## Question 1: detecting and selecting changed code

The desired event is **execution reaching code whose current visible
instruction version differs from the static version about to execute**. Stores
can prepare that change over many writes; a store itself need not switch the
active code. A transition must nevertheless occur before the first affected
instruction executes, including when a write changes an instruction later in
the *currently executing* basic block.

The existing collection bitsets are a starting point for investigating
written-then-executed code, but they are not currently present as a complete
runtime invalidation mechanism. Questions to resolve:

1. What runtime metadata identifies potentially affected instruction starts or
   blocks, including overlapping/misaligned instruction streams? A write to a
   byte can be an operand in one stream and an opcode in another.
2. How can writes mark a region dirty cheaply, without immediately switching on
   every store? Consider direct, indexed, indirect, read-modify-write, and
   other paths that actually change executable memory. Ensure host or probe
   memory modifications cannot silently bypass any required tracking.
3. Where are safe revalidation and dispatch boundaries? Existing block entries
   alone are insufficient if a store within a block can modify a later
   instruction in that same block. Possible approaches include splitting at
   relevant writes or adding a targeted exit/check; their costs and correctness
   need investigation.
4. How is the correct version selected after writes, partial writes, or
   restoration of an earlier version? The order in a recording is evidence,
   not a predetermined runtime sequence. Two independently modified regions
   may have combinations that never appeared together in one recording.
5. What happens when visible code matches no collected version, or control
   reaches an unrecorded instruction or target? Choose an explicit diagnostic
   or another deliberately designed fallback; do not silently select a
   plausible but incorrect version. Supporting completely unseen code would
   require additional discovery or translation beyond replaying known versions.

An observational check must not accidentally perform an emulated I/O access:
ordinary mapped `peek()` can change I/O state. On the other hand, the existing
a2io inspect function is probably overkill - there are very few accesses to
the soft-switch memory region which matter, mainly the language card range
$C080-$C08F which maps RAM or ROM into high memory and switches between
RAM banks at the low end of the upper range. The collector's inspection
path and the host's memory mapping should be considered when designing such
checks. A blanket runtime opcode fetch at every instruction is contrary to the
optimization goal even if it is functionally tempting.

### Block-oriented dispatch design

Retain the fixed instruction operations in generated C as the executable
definition of each version. At a block or safe continuation entry, consult
compact validity metadata; do not interleave a memory scan or selector with
every translated instruction. A write that can reach statically embedded code
updates the metadata using its actual address and value. Writes known not to
affect any candidate's static code should not invalidate it. An unchanged
write and a restoration must be represented correctly, not assumed to be a
new generation.

An illustrative representation is a generation-by-block validity table backed
by an address-to-constraint index and per-candidate mismatch counts. Each
constraint represents a byte embedded in a candidate's static code, including
non-dynamic operands and bytes that are opcodes in an overlapping stream.
Initialize against actual starting memory; on a tracked write, update only
constraints for that address using the old and new values. The emitter can
prove some direct stores irrelevant and omit tracking for them, but unknown
indexed/indirect destinations, stack writes, and public write helpers need a
conservative runtime path. This is a proposed first representation to review,
not a mandate for a literal dense two-dimensional array or a claim that the
recording describes every possible version.

Block entry alone is insufficient: a store at `$0302` can replace the next
opcode at `$0305` in the same original block. End a contiguous segment after a
store that may invalidate its unexecuted suffix, or use an equivalent targeted
continuation check there; no later affected instruction may execute before
reselection. Preserve the original block's cycle charge and debug/probe
boundary when resuming. Unrelated stores must not force a transition, and
partial overlays, unknown bytes and ambiguity must not silently run stale
code. Selection is based on actual validity, not `generation + 1`; restoration
and independent changes require explicit tests and fail-closed handling.

The `generation-same-block.s` fixture proves same-block modification is
possible, but it does not establish how often it occurs in real programs. The
working assumption—an educated guess, not a law or measured frequency—is that
it is exceptional. Bias the common path toward one decision at the original
block entry and contiguous fixed-code instructions. Handle potentially
hazardous same-block writes with targeted safe continuations, rather than
adding checks after every instruction or every store. Unknown runtime-computed
targets still require conservative treatment; revise this assumption if
broader evidence changes it.

Whole-state validity and validity at a current continuation are different:
partially written code elsewhere may coexist temporarily with executable code
that still matches. A block/suffix check must not promote a partial overlay to
a complete global state or clear unresolved invalidation. Handle changed
instruction sizes, CFG entries and overlapping streams explicitly, with
fallback or rejection if a safe boundary or identity cannot be established.
The [next implementation plan](2026-11-25-code-generation-block-dispatch-implementation.md)
spells out the staged proof obligations, generated-output review and
measurement criteria.

#### Iteration 2 status: contiguous blocks and targeted boundaries

The emitter now keeps ordinary fixed-code instructions contiguous. Every
original block retains an entry guard; interior guards are emitted only after
a write whose possible destination intersects static bytes in that block's
remaining suffix. Absolute and zero-page stores use exact targets, indexed
stores use their full range, and indirect/dynamic destinations are
conservative. Stack pushes trigger a possible boundary only when the suffix
intersects stack page `$0100-$01FF`. Candidate boundary PCs are combined for
safe resume-case emission when versions have different layouts.

On `generation-switch.s`, generated output is now 41,294 bytes / 1,159 lines,
with 12 dirty-guard and selector call sites and no interior resume cases,
compared with the Iteration 0 baseline of 282 guard sites and 343,264 bytes.
The same-block fixture has 8 guards and 2 resume cases across its candidate
states; the direct `$0302 STA $0305` and a new indirect store to `$030E` both
exercise a targeted post-write check. The delayed indirect fixture exercises
a computed write outside the current suffix. The focused replay suite
continues to match interpreter RAM, cycles, and probe/debug event sequences
for its covered cases.

At the end of Iteration 2, the write-maintained mismatch counters were not yet
the selector authority, and every emitted guard called the whole-state
matcher. The user approved that output direction at Review Gate 2 and
requested two follow-up optimizations, now recorded in the implementation
plan.

#### Iteration 3 status: metadata-driven selection

The whole-memory and per-instruction RAM matchers have been removed.
Complete-state selection reads whole-state mismatch counters, while the
dispatch-PC selector checks only block-validity units that contain that PC,
preferring the caller's active generation when its block remains valid.
Complete unique matches take precedence; partial states keep the dirty flag
set, and ambiguous or unknown matches fail closed. Writes set the dirty flag
only when their actual address and old/new value change an indexed static-code
constraint; writes to ordinary data and dynamic-only operands do not.
The generated `generation_validity_constraint_t` records an expected byte for
a validity-unit counter, while `generation_validity_address_t` indexes the
contiguous constraint range for one RAM address. Their field meanings and
counter invariant are documented in the
[implementation plan](2026-11-25-code-generation-block-dispatch-implementation.md).

The switch fixture now emits 29,833 bytes / 874 lines with 12 guards and
metadata-selector sites, down from 41,294 bytes / 1,159 lines in Iteration 2.
This is structural evidence, not the optimization target or a runtime
measurement. The directed tests verify no simulated-RAM reads in selector
helpers and retain the same-block, indirect-hit, delayed, preloaded, ambiguity,
reset, restore, cycle and probe checks. The user approved Iteration 2 and
Iteration 3 at their respective review gates. The two selector-specialization
TODOs remain open for a future refinement.

The unused generated `generation_validity_unit_t` descriptor table has been
removed; tests now validate the mismatch counters directly.

Two further refinements are explicitly deferred: narrow selector work to the
active generation and exact remaining block/suffix range, and specialize a
post-write continuation using the effective address and old/new values already
observed by the write hook. See the TODOs in the
[block-oriented implementation plan](2026-11-25-code-generation-block-dispatch-implementation.md).

### First iteration: tracking and transitions

Start with a few directed, low-memory tests and generation-indexed tracking.
An append-only list of bitfields is a reasonable baseline to measure: index 0
represents the initial state, and each later index represents a subsequent
observed code state. This is a proposed representation, not a claim that the
collector's existing snapshot number already has that meaning. Its snapshots
already contain byte segments and can provide versions of overwritten code,
but are closed by a particular write-after-execution heuristic, can omit
preloaded instructions, and carry neither a complete memory image nor
per-generation control flow. First test how much can be reconstructed from
these segments before adding new recorded data.

Separate the questions of **observed facts** and **inherited state**. A set bit
can mean written, executed, or present, but not the byte value or why it is
present. Generation 0 must preserve the existing no-generation behavior;
later states may copy the previous state or use explicit sparse overrides.
For sparse lookup, distinguish an absent override (inherit) from an explicitly
cleared bit or replaced byte. Compare correctness, construction time, lookup
cost, and peak memory before choosing a more elaborate representation. No
per-generation bitfield alone captures opcode bytes, instruction sizes, or
per-version operand observations.

Start with recorded low-memory transitions and investigate whether a
statically identifiable instruction or short sequence can delimit each
transition. A recorded PC is evidence of a possible boundary, not by itself
proof that the same write occurred or that a whole overlay is ready. Test
varying input and partial or repeated writes. If static evidence is
insufficient, extend collection and run-data with the minimum facts needed;
do not use collection time or the order of recorded generations as a runtime
clock. Runtime selection must occur before affected code executes and reject
unknown or ambiguous states, including changes within the current block.

The first functional milestone may deliberately support a documented subset:
known low-memory versions and transitions in directed fixtures. It must
explicitly reject unsupported situations instead of executing stale code; it
is not yet a general solution for independently changing regions or the
language card. See the [implementation plan](2026-11-20-code-generation-switching-implementation.md)
for the proposed tests, staged checks, and gates.

## Question 2: representing and sharing versions

Here, **generation** is a useful conceptual name for a code version, not yet
a decision that the entire 64 KB address space has one globally synchronized
generation number. A solution must account for both whole overlays and small
local patches, as well as previously generated code becoming visible again.

Alternatives to evaluate:

1. **Whole-program versions.** Each version has an independent complete
   switch; switching replaces the active dispatcher. This is straightforward
   to picture for a large overlay but duplicates retained code, increases
   generated size, and forces equivalent hand refinements to be repeated.
2. **Shared stable code plus versioned regions.** Keep unaffected blocks in one
   representation and dispatch only changed regions to version-specific blocks.
   A shared function with its own switch is one possible shape. This avoids
   copying unchanged code, but needs a clear contract for PC, registers,
   cycles, yielding, calls/returns, and transitions between shared and
   version-specific code.
3. **Another representation derived from evidence.** The relevant unit might
   be an instruction, basic block, routine, region, or an overlay composed of
   shared blocks. Select granularity based on correctness and measured
   optimization/readability trade-offs, not just snapshot boundaries.

For each approach, work through small patches, large overlays, a return to a
previous version, and independent changes in separate regions. Investigate how
IR and CFG identities distinguish versions of the same PC, while allowing
unchanged blocks to be reused. Edges, instruction sizes, branch targets,
overlapping entries, and block cycle totals can all differ between versions.
An IR optimization or idiomatic replacement must not move effects across a
transition or assume a version remains active beyond its validity.

For the first functional iteration, use alternative 1 deliberately: one
function and complete PC switch per materialized generation, with
`run_emulated()` dispatching the active function. Retained blocks may be
duplicated initially; measuring and removing this duplication is a later
iteration, not a prerequisite for the first correct directed replay. The
functions must preserve the existing PC, register, stack, cycle, debug, probe,
and yield contracts. Whole-program snapshots cannot automatically represent
unseen combinations of independently changing regions; diagnose those rather
than treating a chronological index as a universal code identity.

The record format may need more than the current byte segments and first
instruction map: it must preserve enough information to generate the
observed executable versions and distinguish operand variation from opcode
variation. Determine what must be captured at execution time versus at a later
snapshot; do not assume the existing snapshots encode a complete history.
Compatibility with existing recordings, and when recollection is necessary,
remain open.

## Language-card integration

The same logical PC can be backed by ROM, one of two `$D000-$DFFF` RAM banks,
or shared `$E000-$FFFF` RAM. Reads and writes have different mappings:
enabled writes target RAM even when ROM is visible, and write-protected writes
must not be treated as successful modifications. Switching the read mapping can
expose different code without a store.

The host/I/O layer should remain responsible for mapping and side effects;
the decompiler and generation representation should work in terms of a
consistent code/memory identity rather than duplicating soft-switch logic.
One possible investigation is extending address-indexed bitsets with unique
indexes for the physical backing regions. This distinguishes writes to
different banks but, by itself, does not retain instruction bytes or decide
which version should run. Also consider instructions spanning region or
address-space boundaries and changes in visibility while a block is executing.

Open question: should mapping changes select a version, invalidate affected
regions for later selection, or be represented in some other way? Keep this
compatible with the low-memory solution rather than treating bank switching as
a special substitute for general opcode replacement.

## A Note About ROM space

There are a few ranges of memory which are a special case due to the specifics
of Apple 2 hardware.  

The region from $C000-$C0FF is the so-called soft switch range. This soft switch
range is for memory mapped IO and is simply the source or destination of load and
store addresess.  The PC will never execute from there, so there's no concept of 
opcodes or operands being in this range. This also implies there's no way for
opcodes or operands in the range to be set from run-data .json or to be changes
via stores during program execution.

The region from $C100-$CFFF is reserved for peripheral ROMs.  For example,
the disk2 ROM loaded into $C600.  Code can be loaded here using special paths
outside the emulated function of the CPU - in real life ROMs are a fixed 
part of the hardware.  To emulate this there are special cases in the code
to initialize their values at startup. But normal code execution (from PCs 
either inside or outside the ROM range itself) can never modifiy opcodes
or operands in this memory range.

## Investigation and validation

Keep this section and the implementation plan updated after each experiment:
record the fixture, command or measurement, outcome, limitations, and the
decision or new question it prompted. A result from breaking a task down is
also a learning, even before code is written.

1. Turn the directed low-memory example into a reproducible repository test.
   Verify the collector's snapshots as well as interpreter versus generated
   registers and memory; cover both initial and replacement opcodes and
   operands.
2. Characterize existing Robotron and Bolo recordings and determine which
   transitions actual replays exercise. Use EOS as a larger overlay case, but
   do not claim correctness merely because execution gets farther.
3. Prototype and compare transition detection and code representations using
   the directed example first. Include a store changing a later instruction in
   the same block, a return to an earlier version, independent regions,
   changed instruction lengths, overlapping entries, and operand-only updates.
4. Exercise different inputs and transition orderings, including transitions
   at different emulated times. Test unknown versions explicitly. A trace
   demonstrates observed behavior, not completeness over all possible input.
5. Add ROM/RAM, both bank selections, shared upper RAM, write protection,
   writes while ROM is visible, mapping-only changes, and address-boundary
   cases. Check state and I/O side effects against the interpreter.
6. Verify existing Simple C behavior and language-card regressions, and assess
   the path to version-aware IR/optimized output. Demonstrate that stable
   blocks remain optimizable and shared code can be replaced once. This need
   not mean implementing every IR backend in the first step.
7. Compare generated and interpreted state at meaningful execution points;
   include PC, registers, flags, stack, relevant memory and device state.
   Preserve block timing and yielding. The
   [cycle-count design](2026-08-12-accurate-cycles-design.md) explains why
   timing differences can change program state and why per-instruction runtime
   work has a cost. Frame hashes are useful additional evidence, not a
   substitute for state comparisons.
8. Measure code size, shared versus duplicated blocks, dispatch/check frequency,
   and runtime overhead on a small patch and a larger overlay. Record the
   limitations of the recordings and any remaining EOS differences.

## Open decisions

- What is the smallest reliable event and metadata needed to mark changed
  executable code without paying for a generation switch on every store?
- Which execution boundaries guarantee correctness for self-modifying blocks
  without reducing all generated code to single-instruction blocks?
- What granularity shares retained code while preserving separate static CFGs
  and optimization opportunities for changed code?
- How should versions be matched when regions change independently, old code
  returns, operands vary, or language-card mappings change?
- What recording coverage is required, how should old recordings be handled,
  and what diagnostic is produced when runtime execution exceeds that coverage?
- Which parts can be introduced first in Simple C, and what must the shared
  representation expose for subsequent IR and readable-C work?

## Planning notes

- **2026-11-20, Task 2:** The collector now holds three bitsets per indexed
  entry. Appending copies the latest entry, including explicitly cleared
  bits, and later edits are independent. Production still uses only entry 0;
  saved JSON generations are not equated with these entries. Starting a new
  collection resets the container to one empty entry. `BitSet` previously
  owned a raw array with unsafe implicit copying; its storage now has deep
  copy semantics. The directed recordings' JSON was identical before and
  after this refactor.
- **2026-11-20, Task 2 measurement:** In a one-off optimized C++ experiment
  using the 596 generation segment ranges from
  [Bolo's recording](../../decoded/bolo/bolo.json), an artificial model copied
  the preceding three bitsets for every entry, marked each segment range as
  written and executable, and marked each segment start as an instruction
  start. Construction including reading those ranges took 5.2 ms; 39,059,456
  `execFull` lookups took 14.3 ms; peak process RSS was 17,132 KiB on this
  machine. The bit storage alone is about 13.97 MiB. Segment starts are only
  proxies, not observed instruction starts, and this is not a measurement
  of real collector or decompiler runtime. The current collector appends no
  copies. Retain the simple representation for now; measure real
  generation-aware workloads before choosing sparse storage.
- **2026-11-20:** Selected a test-driven, low-memory first iteration with
  generation-indexed tracking and deliberately duplicated whole-generation
  switches. Looking at the current collector showed that retaining its
  bitfields per snapshot is not sufficient to recover preloaded code or
  guarantee instruction bytes as actually executed. Existing saved segments
  do already contain multiple byte versions; tests must establish when those,
  initial-state information and existing observations suffice, and where
  additional per-version or transition evidence is needed.
- **2026-11-20, Task 3:** Tests combining input binaries, `FirstInstructions`,
  and ordered generation segments establish the directed low-memory versions,
  the preloaded-to-longer-instruction replacement, and Robotron's `$4C6E`
  opcode/size change. The directed trace's partial segments preserve the
  unchanged `$0902` RTS only when overlaid on bytes already known from
  `FirstInstructions`; the preloaded trace needs its input binary to establish
  the initial `$0400` instruction. Operand-only changes at `$0380` and `$03C0`
  set `operandChanged` but produce no executable segments at those PCs. These
  examples need no new recording field, but do not prove complete memory
  states or general inheritance: absence from a segment remains unknown.
  Accordingly, production collection still uses tracking entry 0; a
  chronological partial segment is not assigned to a complete indexed state.
  Entry creation for selectable states is deferred until Task 4 defines and
  tests materialization semantics.
- **2026-11-20, Task 3 validation:** `RuntimeData::load` now rejects missing
  generation/segment fields, invalid addresses or bytes, empty or
  address-space-crossing segments, and duplicate/overlapping ranges within a
  generation. Overlap across generations remains valid and is required by
  existing recordings. No run-data fields were added or versioned.
- **2026-11-20, Task 4:** `apple2tc --generation-state=N --asm` is an opt-in
  state inspector. It preserves input-binary bytes, fills only unmapped bytes
  from `FirstInstructions`, then applies segments cumulatively through index N.
  Executable observation bits and the byte's latest source state are kept
  separately from the memory contents. Each invocation constructs a fresh CFG;
  it does not import the recording's aggregate branch-target list or seed every
  `FirstInstructions` PC as a block, which avoids stale starts when a longer
  instruction covers an old entry. State 0 retains mapped input bytes.
  Conflicting first observations on unmapped bytes are rejected with state and
  PC diagnostics. The mode currently requires `FirstInstructions` and supports
  low-memory ordinary-binary assembly output. First-instruction observations
  at `$C000+` are ignored so normal ROM mapping can handle reachable code; a
  saved segment in that range is rejected. ROM input, language-card mapping,
  `--code-at`, `--inline-str`, `--no-gen`, and runtime dispatch are not
  supported.
- **2026-11-20, Task 4 fixture and measurement:** In
  [`generation-state.s`](../../tests/generation-state.s), state 0 decodes
  `$0400` as two-byte `LDA #$11` followed by `RTS` at `$0402`; state 1 overlays
  a three-byte `LDA $0210` and `RTS` at `$0403`, and changes the `$0303` JMP
  target from `$0402` to `$0403`. `$0402` is an aggregated recorded target but
  is inside the new operand, so the state-1 CFG must not retain it. Both states
  have four blocks; only the `$0300` JSR block has an identical body across
  states. State 0 also seeds `$0900` code absent from the directed fixture's
  input binary using `FirstInstructions`. Thirty process runs averaged 1.67 ms
  and 1.63 ms for states 0 and 1; GNU `time` measured peak RSS of 4,572 KiB and
  4,584 KiB. These process measurements include startup and are only a
  small-fixture baseline.
  Materialization is a cumulative patch view, not a complete snapshot: absence
  from a segment still cannot establish that a byte was unchanged, and runtime
  transition selection remains unresolved.
- **2026-11-20, Task 5 transition evidence:** In
  [`generation-switch.s`](../../tests/generation-switch.s), the initial stores
  are `$0309 STA $0900 = $A9`, `$030E STA $0901 = $11`, and
  `$0313 STA $0902 = $60`; `$0316 JSR $0900` then enters `$0900`, executes the
  installed `LDA #$11`, and returns through `$0902`. Replacement stores are
  `$031E STA $0900 = $A2` and `$0323 STA $0901 = $22`; the next
  `$0328 JSR $0900` enters the replacement `LDX #$22`. Restoration stores
  `$0330 STA $0900 = $A9` and `$0335 STA $0901 = $11`; `$033A JSR $0900`
  enters the restored version. The collector saves before the two opcode
  stores, with saved PCs `$031E` and `$0330`, and records later call targets,
  but does not serialize individual write events or their values.
- **2026-11-20, Task 5 timing/addressing fixtures:** The delayed variant waits
  in `$0500` before replacing code, writes the opcode with `STA $08FF,X` at
  `$0323` (`X=$01`, so the destination is `$0900`), and writes the operand
  with `STA ($10),Y` at `$0332` (`$0010/$0011=$0900`, `Y=$01`, destination
  `$0901`). Calls at `$0316`, `$0336`, and `$0348` enter `$0900`; saved PCs
  `$0323` and `$033E` occur before the replacement and restoration opcode
  writes. This demonstrates that actual address calculation and current bytes,
  not elapsed time or the recorded generation index, identify the code used.
  The no-transition fixture executes the unchanged `$A9 $11 $60` routine
  twice, with no writes to it between executions.
- **2026-11-20, Task 5 same-block and write-path findings:** In
  [`generation-same-block.s`](../../tests/generation-same-block.s), the
  `$0302 STA $0305` changes the next instruction from `LDA #$11` to
  `LDX #$11`; both instructions remain in the `$0300-$030C` basic block.
  Therefore a check only at the next block entry would execute the wrong
  instruction. The initial emitter keeps the original block's cycle/probe
  boundary and adds a resume case before `$0305`; if a transition is detected,
  it re-credits the unexecuted suffix and resumes in the selected switch. The
  collector's effective-address helper resolves direct, indexed, and indirect
  writes using runtime registers/pointers, so a static guess about the stored
  value is unnecessary for these observations. It does not record every write
  event.
- **2026-11-20, Task 5 stack-write gap:** The stack fixture uses `PHA` to write
  `$A9 $11 $4C $80 $03` at `$013C`, then executes that routine. The bytes appear
  in `FirstInstructions` but not in `generations[].code`: the collector handles
  explicit stores and read-modify-write instructions through
  `instWritesMemNormal`, which intentionally excludes implicit stack writes.
  Generated Simple C routes CPU stack writes through `ram_poke_impl`, but that
  runtime write visibility cannot repair missing recorded candidate code.
  Until collection covers stack-written code, such code is outside the first
  supported subset and must fail closed if encountered. Generated
  initialization uses `memcpy` before execution; ordinary generated CPU
  stores, read-modify-write, indexed/indirect stores, and `push8` converge on
  `ram_poke_impl`. `get_ram()` is const; host/I/O writes outside the shared
  low-memory helper and upper-memory mapping changes remain unsupported.
- **2026-11-20, Task 5 provisional selection contract (historical;
  per-instruction placement superseded by the proposed block-oriented
  direction above):** For low-memory Simple C, mark a candidate code
  signature dirty on any write to a byte used as a
  compile-time instruction or operand. Revalidate before executing each
  versioned instruction, not merely at a later basic-block entry; a changed
  instruction inside a block requires a boundary at its PC. Match the complete
  bytes needed to distinguish the generated bodies, including all relevant
  instruction bytes, using direct low-memory storage reads rather than
  side-effecting `peek()`. A store's value and timing are not transition
  evidence. Zero matches, including partial/unknown code, must error; multiple
  matches with different bodies must error; equivalent candidates can be
  coalesced. Task 6 now implements an on-demand low-memory selector and
  unknown-instruction failure. During a partial write, if the current
  instruction still matches the active state, the dirty flag remains set and
  selection is retried before later instructions. Runtime ambiguity and
  independent-region tests were open at that point. Focused state-level and
  instruction-level ambiguity tests were subsequently added; broader
  independent-region combinations remain open.
- **2026-11-20:** `CYCLES` currently charges a whole block and dispatches
  debug/probe events at its entry. Splitting blocks or exiting mid-block for
  a transition needs explicit cycle and event tests, not just equivalent final
  RAM. Moving dispatch into helper functions also needs to preserve
  `branchTarget` and remaining-cycle state across calls.
- **2026-11-20, Task 6 initial implementation:** `apple2tc --generation-aware
  --run-data=recording.json input.b33` emits one static PC switch per distinct
  materialized low-memory code state. It requires `FirstInstructions` and at
  least one `generations[]` entry; the recording's partial segments are
  materialized cumulatively as in `--generation-state=N`. This is an opt-in
  Simple C mode, not a change to ordinary `--simple-c`. It rejects ROM,
  language-card, `--code-at`, `--inline-str`, and `--no-gen` combinations.
  A shared low-memory write helper sets a dirty flag. Generated checks compare
  candidate instruction bytes through direct `s_ram` reads, excluding operands
  known to be dynamic. The dirty fast path checks before each instruction but
  fetches no opcode when memory is clean. Unmatched whole-state signatures are
  tolerated only while the current instruction still matches the active
  static code; otherwise a unique candidate at that PC is required, and
  unknown/ambiguous code fails before execution.
- **2026-11-20, Task 6 block/cycle handling:** To support a change within an
  original basic block without repeating its `CYCLES` debug/probe dispatch,
  otherwise non-entry instructions can be emitted as resume switch cases. The
  original block's cycles are charged once; a transition returns after
  restoring the not-yet-executed cycle suffix, and the selected state's resume
  case charges its own suffix without a second block-entry event. The directed
  same-block fixture passes. Dedicated assertions were subsequently added for
  selected transition cycles and debug/probe events, not general timing.
- **2026-11-20, Task 6 replay validation:** `bash
  tests/generation-switch-test.sh build` compiles and runs generation-aware
  Simple C for installed/replaced/restored, delayed, preloaded
  length-changing, and same-block fixtures. Their result RAM matches `a2run`;
  the generated path also dynamically reads a modified immediate operand and
  rejects an injected unknown opcode at `$0900`. The default Simple C
  reproduction still yields `$0201=$00` instead of `$22`, confirming the
  original mismatch remains isolated to the opt-in implementation. These tests
  do not yet compare all registers, cycles, probes, repeated calls, or
  ambiguous independent code regions.
- **2026-11-25, direction after generated-code review:** The initial output
  for the directed switch places dirty checks and possible whole-signature
  scans between instructions, and duplicates suffix resume cases. This passes
  directed tests but conflicts with the goal of large, readable, optimizable
  fixed-opcode blocks. Prioritize write-driven validity and safe block/suffix
  boundaries next; require human review of emitted C after each iteration.
  Existing timing, yield and ambiguity tests supply evidence for their tested
  cases only; do not interpret this direction as having been implemented.
- **2026-11-25, Iteration 0 baseline:** A fresh `generation-switch.s`
  generation-aware capture emitted 343,264 bytes (7,368 lines), with 2
  distinct state functions from 4 run-data generations, 144 embedded
  whole-state RAM-byte comparisons, 282 dirty-guard/whole-state matcher
  sites, 282 current-PC fallback call sites, and 50 resume cases. The
  `$0300-$0318` block and `$0900-$0902` block both have checks between
  consecutive instructions; `$0901` remains a dynamic immediate operand.
  `bash tests/generation-switch-test.sh build` passed using the existing
  `build/` binaries. These are source-shape and directed-test observations,
  not runtime-performance or general-equivalence claims. See the detailed
  state/block map and overlap example in the
  [block-oriented implementation plan](2026-11-25-code-generation-block-dispatch-implementation.md).
- **2026-11-25, Review gate 0:** The user approved Iteration 1 as drafted and
  clarified that the same-block fixture is evidence of possibility, not
  prevalence. The design now treats same-block modification as an exceptional
  path based on an explicitly unproven educated guess, while retaining
  conservative handling for potentially affected suffixes and computed
  destinations.
- **2026-11-25, Iteration 1 validity metadata:** The opt-in emitter now emits a
  sparse address-to-constraint index and mismatch counters for each distinct
  whole state and each candidate block. Initialization uses direct RAM bytes;
  supported low-memory writes update affected counts from old/new values in
  `ram_poke_impl`. This bookkeeping is validated alongside, but does not yet
  replace or alter, the original dirty-flag dispatch. Focused replay and
  direct-count tests pass; Review Gate 1 was approved before Iteration 2.
- **2026-11-25, Iteration 2 block dispatch:** The generator replaces
  instruction-by-instruction guard emission with block-entry guards and
  targeted post-write continuations. For the switch fixture, emitted output
  fell from 351,582 bytes / 7,813 lines after Iteration 1 to 41,294 bytes /
  1,159 lines, and guard/selector sites fell from 282 to 12. The
  same-block and new indirect-hit fixtures pass; the delayed indirect fixture
  exercises a computed write outside the current suffix. Selector calls still
  scan simulated bytes, so this is not the final metadata-driven dispatch.
  The generated block excerpt, test evidence and remaining limits are in the
  [Iteration 2 implementation report](2026-11-25-code-generation-block-dispatch-implementation.md).
  Review Gate 2 was approved; the user said counts are useful evidence but not
  the optimization goal, and requested TODOs for generation/range-directed
  selection and effective-address/value-directed continuation selection.
- **2026-11-25, Iteration 3 metadata selection:** The emitted selector now
  reads per-candidate whole-state and block mismatch counters rather than
  simulated RAM. A dispatch PC maps only to block units containing that PC;
  the active generation is preferred if valid, otherwise a unique local
  candidate is required. The write tracker reports whether a changed byte
  affected a static-code constraint, so ordinary-data and dynamic-only operand
  writes do not set the dirty flag. Focused replay and selector-output checks
  pass; the unused emitted unit descriptor table was removed. Broader
  partial/independent-region behavior and the Gate 2 directed selector
  refinements remain open. Review Gate 3 was approved by the user; later
  local-site and dispatcher refinements are recorded in the block-oriented
  implementation plan.
- **2026-11-26, Iteration 7 shared PC dispatcher:** Review feedback identified
  the repeated per-generation PC switches. The emitter now uses one
  `run_generation()` switch, inlines each PC's body when it is identical
  across supported candidates, and emits generation-specific block helpers
  only for PCs with distinct bodies. On the same 96-checkpoint Bolo sample,
  helpers/calls fell from 3,928 / 290,047 to 677 / 677 and generation
  dispatchers fell from 83 to one. Generated C decreased from 107,075,094 to
  88,440,862 bytes (17.4%); generation and syntax-only compilation still
  peaked at 472 MB and 1,326 MB respectively. The focused replay suite and
  syntax check pass, but Bolo replay and full-trace generation remain open.
  Follow-up size analysis attributes 44.7% of the sample to the validity
  constraint table and 48.6% to `generation_match_at_pc`, which expands
  2,564 PCs into 202,812 preferred and 202,812 non-strict candidate branches.
  A shared table-driven candidate selector is the recommended next target;
  that representation has not yet been changed.
- **2026-11-26, Bolo/EOS evaluation scope:** The next evaluation should test,
  not assume, that most Bolo code has one body across generations and roughly
  200 changed blocks have two RTS/STA alternatives selected by one opcode-byte
  write. Existing opcode-site and generation-specific-PC counts are not block
  counts; classify basic-block entries separately from resume/continuation
  PCs. Treat base Bolo's startup relocation as a separate broad code transition
  from its steady-state RTS/STA sites. Keep EOS-style disk-loaded overlays as
  a future distinct generality case. Group
  coherent block alternatives without treating a multi-byte write sequence as
  atomic. Also determine whether a single sentinel/last write can safely
  trigger a block alternative or whether every mutable opcode byte must be
  validated. A sentinel is only evidence of completion if write ordering and
  control flow support that invariant; otherwise validate the complete
  discriminator tuple at the next affected block dispatch and fail closed on
  partial or unknown values.
- **2026-11-26, Bolo source-shape and steady-state comparison:** The 96-sample
  output has 288 generation-specific block-entry PCs (none are resume PCs),
  with 187 two-body and 101 three-body cases. All 204 evidenced local opcode
  sites are included. A source scan finds 80 PCs with multiple instruction
  sequences after ignoring cycle placement: 70 distinguish candidate 0 from
  later candidates, while ten distinguish candidate 1 from candidates 2-82.
  Once candidates 0 and 1 are excluded for analysis only, all 288 PCs have
  one instruction sequence across candidates 2-82. This is not permission to
  remove startup candidates; `bolo.b33` performs relocation, but the JSON
  trace begins from manually relocated `bolo-relocated.b33`.
  For the 189 changed instruction addresses in `$9D00`-`$A000`, post-overlay
  JSON opcode sets contain every opcode fetched in the longer CSV: 170 sites
  match exactly (168 with both `$9D`/`$60`, two with `$9D` only); 19 JSON sets
  additionally contain `$60` not seen in CSV. This is steady-state evidence
  only, not startup equivalence. The CSV's base startup has all 189 addresses
  written before its first fetch in the range, but that chronology must not be
  applied to the relocated JSON run. `CYCLES` placement still requires
  separate probe-timing validation. Details and next questions are in the
  block-oriented implementation plan.

[blog-dynamic]: https://tmikov.blogspot.com/2021/12/apple2tc-apple-ii-binary-to-c_24.html
[blog-ir]: https://tmikov.blogspot.com/2022/01/apple2tc-apple-ii-binary-to-c_23.html
[blog-opt]: https://tmikov.blogspot.com/2022/01/apple2tc-apple-ii-binary-to-c_62.html
