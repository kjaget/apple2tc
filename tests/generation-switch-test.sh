#!/bin/bash
set -euo pipefail

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ] || { [ "$#" -eq 2 ] && [ "$2" != "--reproduce" ]; }; then
  echo "Usage: $0 <build-dir> [--reproduce]" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
cd "$(dirname "$0")"
"$build/tests/apple2tc/generation-state-canonicalization-test"
"$build/tests/apple2tc/disassembly-reuse-test"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/switch.b33" "$tmp/preloaded.b33" "$tmp/delayed.b33" \
  "$tmp/code-at.b33" "$tmp/code-at.json" "$tmp/code-at.txt" \
  "$tmp/code-at-generated.c" "$tmp/code-at.log" "$tmp/code-at-generate.log" \
  "$tmp/code-at-second.json" "$tmp/code-at-merge.json" "$tmp/code-at-merge.c" \
  "$tmp/parse-single.trace" "$tmp/parse-multi.trace" "$tmp/parse-repeat.trace" \
  "$tmp/multi-a.json" "$tmp/multi-b.json" "$tmp/multi-register-mismatch.json" \
  "$tmp/multi-mapping-mismatch.json" "$tmp/multi-malformed.json" \
  "$tmp/multi-duplicate.json" "$tmp/multi-branch.json" \
  "$tmp/multi-branch-report.json" "$tmp/multi-branch.c" \
  "$tmp/multi-merged.c" "$tmp/multi-merged-reversed.c" \
  "$tmp/multi-merged.json" "$tmp/multi-merged-reversed.json" \
  "$tmp/multi-single.json" "$tmp/multi-duplicate-report.json" \
  "$tmp/multi-duplicate.c" "$tmp/multi-single.c" \
  "$tmp/multi-merged-driver.o" "$tmp/multi-merged-run" "$tmp/multi-merged.out" \
  "$tmp/multi-merged-unknown-driver.o" "$tmp/multi-merged-unknown-run" \
  "$tmp/multi-merged-unknown.log" \
  "$tmp/multi-partial.json" "$tmp/multi-a-state0.asm" "$tmp/multi-a-state1.asm" \
  "$tmp/multi-b-state0.asm" "$tmp/multi-b-state1.asm" "$tmp/multi-partial-state0.asm" \
  "$tmp/multi-select-a.asm" "$tmp/multi-select-b.asm" "$tmp/multi-select-b0.asm" \
  "$tmp/multi-select-partial.asm" \
  "$tmp/multi-warning.log" "$tmp/multi-invalid.log" \
  "$tmp/multi-register-error.log" "$tmp/multi-mapping-error.log" \
  "$tmp/multi-malformed-error.log" \
  "$tmp/dynamic-jmp.b33" "$tmp/dynamic-jmp.json" "$tmp/dynamic-jmp.log" \
  "$tmp/dynamic-jmp-generated.c" \
  "$tmp/dynamic-jsr.b33" "$tmp/dynamic-jsr.json" "$tmp/dynamic-jsr.log" \
  "$tmp/dynamic-jsr-generated.c" \
  "$tmp/no-transition.b33" "$tmp/same-block.b33" "$tmp/states.b33" "$tmp/switch.ram" \
  "$tmp/partial-instruction.b33" "$tmp/partial-instruction.json" \
  "$tmp/rom-call.b33" "$tmp/rom-call.json" "$tmp/rom-call-generated.c" \
  "$tmp/indirect-branch.b33" "$tmp/indirect-branch.json" \
  "$tmp/dynamic-operand.b33" "$tmp/dynamic-operand.json" \
  "$tmp/dynamic-operand-generated.c" "$tmp/dynamic-operand-driver.o" \
  "$tmp/dynamic-operand-run" \
  "$tmp/disk2-rom.b33" "$tmp/disk2-rom.json" \
  "$tmp/peripheral-rom.b33" "$tmp/peripheral-rom.json" "$tmp/io-code.b33" \
  "$tmp/io-code.json" "$tmp/upper-write-driver.o" "$tmp/upper-write-run" \
  "$tmp/upper-write-c100.log" "$tmp/upper-write-d000.log" "$tmp/disk-conflict.log" \
  "$tmp/validity-rmw.b33" "$tmp/validity-rmw.ram" "$tmp/validity-rmw.ram.regs" \
  "$tmp/validity-rmw.json" "$tmp/validity-rmw.log" \
  "$tmp/validity-indirect-hit.b33" "$tmp/validity-indirect-hit.ram" \
  "$tmp/validity-indirect-hit.ram.regs" "$tmp/validity-indirect-hit.json" \
  "$tmp/validity-indirect-hit.log" "$tmp/validity-indirect-hit-generation-aware.log" \
  "$tmp/validity-indirect-hit-aware.out" \
  "$tmp/stack-written-code.b33" "$tmp/stack-written-code.ram" \
  "$tmp/stack-written-code.ram.regs" "$tmp/stack-written-code.json" \
  "$tmp/ambiguous.b33" "$tmp/ambiguous.json" \
  "$tmp/switch.ram.regs" "$tmp/preloaded.ram" "$tmp/preloaded.ram.regs" \
  "$tmp/delayed.ram" "$tmp/delayed.ram.regs" "$tmp/no-transition.ram" \
  "$tmp/no-transition.ram.regs" "$tmp/same-block.ram" "$tmp/same-block.ram.regs" \
  "$tmp/switch.json" "$tmp/preloaded.json" "$tmp/delayed.json" \
  "$tmp/no-transition.json" "$tmp/same-block.json" "$tmp/states.json" \
  "$tmp/switch-state0.asm" "$tmp/state0.asm" "$tmp/state1.asm" "$tmp/state2.asm" \
  "$tmp/same-block-state0.asm" "$tmp/same-block-state1.asm" \
  "$tmp/stack-written-code.log" \
  "$tmp/state-error.json" \
  "$tmp/switch.log" "$tmp/preloaded.log" "$tmp/delayed.log" \
  "$tmp/no-transition.log" "$tmp/same-block.log" \
  "$tmp/generation-switch-generated.c" "$tmp/generate.log" "$tmp/driver.o" \
  "$tmp/shadow-generated.c" "$tmp/shadow-generate.log" "$tmp/shadow-driver.o" \
  "$tmp/shadow-run" "$tmp/shadow-writes.b33" "$tmp/shadow-writes.json" \
  "$tmp/shadow-writes.log" \
  "$tmp/switch-duplicate.json" "$tmp/switch-duplicate-generated.c" \
  "$tmp/generated-run" "$tmp/generated.out" "$tmp/generation-aware-generate.log" \
  "$tmp/validity-rmw-generation-aware.log" "$tmp/validity-rmw-aware.out" \
  "$tmp/validity-driver.o" "$tmp/validity-run" "$tmp/validity.out" \
  "$tmp/overlap-validity-driver.o" "$tmp/overlap-validity-run" \
  "$tmp/overlap-validity.out" \
  "$tmp/generation-switch.probe" "$tmp/interpreter.trace" "$tmp/interpreter.log" \
  "$tmp/interpreter.probes" "$tmp/interpreter-snapshot.ram" \
  "$tmp/interpreter-snapshot.ram.regs" "$tmp/yield-one.trace" \
  "$tmp/yield-one.probes" "$tmp/yield-one.ram" "$tmp/yield-one.ram.regs" \
  "$tmp/yield-bulk.trace" "$tmp/yield-bulk.probes" "$tmp/yield-bulk.ram" \
  "$tmp/yield-bulk.ram.regs" "$tmp/yield-driver.o" "$tmp/yield-one-run" \
  "$tmp/yield-bulk-run" "$tmp/no-option.out" \
  "$tmp/same-block-timing.probe" "$tmp/same-block-interpreter.trace" \
  "$tmp/same-block-interpreter.log" "$tmp/same-block-interpreter.probes" \
  "$tmp/same-block-interpreter-snapshot.ram" \
  "$tmp/same-block-interpreter-snapshot.ram.regs" \
  "$tmp/same-block-yield-one.trace" "$tmp/same-block-yield-one.probes" \
  "$tmp/same-block-yield-one.ram" "$tmp/same-block-yield-one.ram.regs" \
  "$tmp/same-block-yield-bulk.trace" "$tmp/same-block-yield-bulk.probes" \
  "$tmp/same-block-yield-bulk.ram" "$tmp/same-block-yield-bulk.ram.regs" \
  "$tmp/same-block-shadow.trace" "$tmp/same-block-shadow.probes" \
  "$tmp/same-block-shadow.ram" "$tmp/same-block-shadow.ram.regs" \
  "$tmp/generated-aware.out" "$tmp/same-block-aware.out" \
  "$tmp/same-block-generation-aware.log" "$tmp/unknown-generation-aware.log" \
  "$tmp/unknown-driver.o" "$tmp/unknown-run" "$tmp/delayed-aware.out" \
  "$tmp/preloaded-aware.out" "$tmp/delayed-generation-aware.log" \
  "$tmp/preloaded-generation-aware.log" "$tmp/operand-driver.o" \
  "$tmp/operand-run" "$tmp/operand-aware.out" \
  "$tmp/ambiguous-driver.o" "$tmp/ambiguous-pc-driver.o" \
  "$tmp/ambiguous-run" "$tmp/ambiguous-pc-run" \
  "$tmp/ambiguous-generation-aware.log" "$tmp/ambiguous-pc-generation-aware.log" \
  "$tmp/independent.b33" "$tmp/independent.json" \
  "$tmp/generation-switch-independent-generated.c" \
  "$tmp/independent-driver.o" "$tmp/independent-run" \
  "$tmp/site-composition.b33" "$tmp/site-composition.json" \
  "$tmp/generation-site-composition-generated.c" \
  "$tmp/site-composition-driver.o" "$tmp/site-composition-run" "$tmp/site-composition.out" \
  "$tmp/site-composition-invalid.out" \
  "$tmp/site-control-flow.b33" "$tmp/site-control-flow.json" \
  "$tmp/generation-site-control-flow-generated.c" \
  "$tmp/site-control-flow-driver.o" "$tmp/site-control-flow-run" \
  "$tmp/partial-affected.log" "$tmp/suffix-driver.o" "$tmp/suffix-run"; \
  rmdir "$tmp"' EXIT

"$build/tools/a6502/a6502" generation-switch.s "$tmp/switch.b33"
"$build/tools/a6502/a6502" generation-preloaded.s "$tmp/preloaded.b33"
"$build/tools/a6502/a6502" generation-switch-delayed.s "$tmp/delayed.b33"
"$build/tools/a6502/a6502" generation-switch-no-transition.s "$tmp/no-transition.b33"
"$build/tools/a6502/a6502" generation-same-block.s "$tmp/same-block.b33"
"$build/tools/a6502/a6502" generation-shadow-writes.s "$tmp/shadow-writes.b33"
"$build/tools/a6502/a6502" generation-validity-rmw.s "$tmp/validity-rmw.b33"
"$build/tools/a6502/a6502" generation-validity-indirect-hit.s \
  "$tmp/validity-indirect-hit.b33"
"$build/tools/a6502/a6502" generation-stack-written-code.s "$tmp/stack-written-code.b33"
"$build/tools/a6502/a6502" generation-state.s "$tmp/states.b33"
"$build/tools/a6502/a6502" generation-switch-ambiguous.s "$tmp/ambiguous.b33"
"$build/tools/a6502/a6502" generation-switch-independent.s "$tmp/independent.b33"
"$build/tools/a6502/a6502" generation-site-composition.s "$tmp/site-composition.b33"
"$build/tools/a6502/a6502" generation-site-control-flow.s "$tmp/site-control-flow.b33"
"$build/tools/a6502/a6502" generation-dynamic-jmp.s "$tmp/dynamic-jmp.b33"
"$build/tools/a6502/a6502" generation-dynamic-jsr.s "$tmp/dynamic-jsr.b33"
"$build/tools/a6502/a6502" generation-code-at.s "$tmp/code-at.b33"
if ! "$build/tools/a2run/a2run" "$tmp/code-at.b33" --collect --limit=20 --frames=150 \
    --out="$tmp/code-at.json" >"$tmp/code-at.log" 2>&1; then
  cat "$tmp/code-at.log" >&2
  exit 1
fi
printf '$0400 $0500\n' >"$tmp/code-at.txt"
"$build/tools/apple2tc/apple2tc" "$tmp/code-at.b33" --generation-aware \
  --run-data="$tmp/code-at.json" --code-at="$tmp/code-at.txt" \
  >"$tmp/code-at-generated.c" 2>"$tmp/code-at-generate.log"
grep -q 'case 0x0500:' "$tmp/code-at-generated.c"
python3 - "$tmp/code-at.json" "$tmp/code-at-second.json" <<'PY'
import json
import pathlib
import sys

source, destination = map(pathlib.Path, sys.argv[1:])
recording = json.loads(source.read_text())
recording["Branches"].setdefault(str(0x0400), []).append(0x0300)
destination.write_text(json.dumps(recording))
PY
"$build/tools/apple2tc/apple2tc" "$tmp/code-at.b33" --generation-aware \
  --run-data="$tmp/code-at.json" --run-data="$tmp/code-at-second.json" \
  --code-at="$tmp/code-at.txt" --semantic-inventory="$tmp/code-at-merge.json" \
  >"$tmp/code-at-merge.c" 2>"$tmp/code-at-generate.log"
python3 - "$tmp" <<'PY'
import json
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
report = json.loads((tmp / "code-at-merge.json").read_text())
edges = {(item["origin"], item["target"]): set(item["sources"])
         for item in report["observedBranchEdges"]}
assert edges[(0x0400, 0x0500)] == {
    str(tmp / "code-at.json"), str(tmp / "code-at-second.json")}
assert edges[(0x0400, 0x0300)] == {str(tmp / "code-at-second.json")}
PY
if command -v strace >/dev/null && strace -e trace=openat -o /dev/null true 2>/dev/null; then
  for mode in single multi repeat; do
    inputs=(--run-data="$tmp/code-at.json")
    if [ "$mode" = multi ]; then
      inputs+=(--run-data="$tmp/code-at-second.json")
    elif [ "$mode" = repeat ]; then
      inputs+=(--run-data="$tmp/code-at.json")
    fi
    strace -e trace=openat -o "$tmp/parse-$mode.trace" \
      "$build/tools/apple2tc/apple2tc" "$tmp/code-at.b33" --generation-aware \
      "${inputs[@]}" --code-at="$tmp/code-at.txt" >/dev/null 2>/dev/null
    [ "$(grep -c "\"$tmp/code-at.json\"" "$tmp/parse-$mode.trace")" -eq 1 ]
    if [ "$mode" = multi ]; then
      [ "$(grep -c "\"$tmp/code-at-second.json\"" "$tmp/parse-$mode.trace")" -eq 1 ]
    fi
  done
fi
if ! "$build/tools/a2run/a2run" "$tmp/dynamic-jmp.b33" --collect --limit=20 --frames=150 \
    --out="$tmp/dynamic-jmp.json" >"$tmp/dynamic-jmp.log" 2>&1; then
  cat "$tmp/dynamic-jmp.log" >&2
  exit 1
fi
"$build/tools/apple2tc/apple2tc" "$tmp/dynamic-jmp.b33" --generation-aware \
  --run-data="$tmp/dynamic-jmp.json" >"$tmp/dynamic-jmp-generated.c"
grep -q 'case 0x0500:' "$tmp/dynamic-jmp-generated.c"
if ! "$build/tools/a2run/a2run" "$tmp/dynamic-jsr.b33" --collect --limit=20 --frames=150 \
    --out="$tmp/dynamic-jsr.json" >"$tmp/dynamic-jsr.log" 2>&1; then
  cat "$tmp/dynamic-jsr.log" >&2
  exit 1
fi
"$build/tools/apple2tc/apple2tc" "$tmp/dynamic-jsr.b33" --generation-aware \
  --run-data="$tmp/dynamic-jsr.json" >"$tmp/dynamic-jsr-generated.c"
grep -q 'case 0x0500:' "$tmp/dynamic-jsr-generated.c"
for name in switch preloaded delayed no-transition same-block validity-rmw validity-indirect-hit; do
  if ! "$build/tools/a2run/a2run" "$tmp/$name.b33" --collect --limit=20 --frames=150 \
      --snapshot-at=0380 --snapshot-out="$tmp/$name.ram" --out="$tmp/$name.json" \
      >"$tmp/$name.log" 2>&1; then
    cat "$tmp/$name.log" >&2
    exit 1
  fi
done
python3 - "$tmp" <<'PY'
import copy
import json
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
recording = json.loads((tmp / "switch.json").read_text())
(tmp / "multi-a.json").write_text(json.dumps(recording))
second = copy.deepcopy(recording)
segment = next(segment for segment in second["generations"][1]["code"]
               if segment["addr"] == 0x0900)
assert segment["bytes"][0] == 0xa9
segment["bytes"][0] = 0xa0
first_observation = next(item for item in second["FirstInstructions"] if item[0] == 0x0900)
first_observation[1] = 0xa0
second.pop("GenerationInstructionEvidence", None)
second.pop("ExecutedInstructionVariants", None)
(tmp / "multi-b.json").write_text(json.dumps(second))
duplicate = copy.deepcopy(recording)
(tmp / "multi-duplicate.json").write_text(json.dumps(duplicate))
branch_recording = copy.deepcopy(recording)
branch_recording["Branches"].setdefault(str(0x0300), []).append(0x0380)
(tmp / "multi-branch.json").write_text(json.dumps(branch_recording))

partial = copy.deepcopy(recording)
partial["FirstInstructions"] = [
    instruction for instruction in partial["FirstInstructions"]
    if instruction[0] != 0x0900
]
for generation in partial["generations"]:
    generation["code"] = [
        segment for segment in generation["code"]
        if not (segment["addr"] <= 0x0900 < segment["addr"] + len(segment["bytes"]))
    ]
partial.pop("ExecutedInstructionVariants", None)
partial.pop("GenerationInstructionEvidence", None)
(tmp / "multi-partial.json").write_text(json.dumps(partial))

register_mismatch = copy.deepcopy(recording)
register_mismatch["BaseStats"]["startRegs"]["a"] ^= 0x01
(tmp / "multi-register-mismatch.json").write_text(json.dumps(register_mismatch))
mapping_mismatch = copy.deepcopy(recording)
mapping_mismatch["Disk2Mounted"] = not mapping_mismatch["Disk2Mounted"]
(tmp / "multi-mapping-mismatch.json").write_text(json.dumps(mapping_mismatch))
malformed = copy.deepcopy(recording)
malformed["ExecutedInstructionVariants"]["version"] = 2
(tmp / "multi-malformed.json").write_text(json.dumps(malformed))
PY
apple2tc="$build/tools/apple2tc/apple2tc"
"$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-a.json" \
  --generation-state=0 >"$tmp/multi-a-state0.asm"
"$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-a.json" \
  --generation-state=1 >"$tmp/multi-a-state1.asm"
"$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-b.json" \
  --generation-state=0 >"$tmp/multi-b-state0.asm"
"$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-b.json" \
  --generation-state=1 >"$tmp/multi-b-state1.asm"
"$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-partial.json" \
  --generation-state=0 >"$tmp/multi-partial-state0.asm"
"$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-a.json" \
  --run-data="$tmp/multi-b.json" --generation-state=0:1 \
  >"$tmp/multi-select-a.asm" 2>"$tmp/multi-warning.log"
"$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-a.json" \
  --run-data="$tmp/multi-b.json" --generation-state=1:1 \
  >"$tmp/multi-select-b.asm" 2>>"$tmp/multi-warning.log"
"$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-a.json" \
  --run-data="$tmp/multi-b.json" --generation-state=1:0 \
  >"$tmp/multi-select-b0.asm" 2>>"$tmp/multi-warning.log"
"$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-a.json" \
  --run-data="$tmp/multi-partial.json" --generation-state=1:0 \
  >"$tmp/multi-select-partial.asm" 2>>"$tmp/multi-warning.log"
cmp "$tmp/multi-a-state1.asm" "$tmp/multi-select-a.asm"
cmp "$tmp/multi-b-state1.asm" "$tmp/multi-select-b.asm"
cmp "$tmp/multi-b-state0.asm" "$tmp/multi-select-b0.asm"
cmp "$tmp/multi-partial-state0.asm" "$tmp/multi-select-partial.asm"
if cmp -s "$tmp/multi-a-state0.asm" "$tmp/multi-partial-state0.asm"; then
  echo "Expected the partial recording to omit the other run's code overlay" >&2
  exit 1
fi
"$apple2tc" "$tmp/switch.b33" --simple-c --generation-aware \
  --run-data="$tmp/multi-a.json" --run-data="$tmp/multi-b.json" \
  --semantic-inventory="$tmp/multi-merged.json" >"$tmp/multi-merged.c" \
  2>"$tmp/multi-warning.log" || { cat "$tmp/multi-warning.log" >&2; exit 1; }
"$apple2tc" "$tmp/switch.b33" --simple-c --generation-aware \
  --run-data="$tmp/multi-b.json" --run-data="$tmp/multi-a.json" \
  --semantic-inventory="$tmp/multi-merged-reversed.json" >"$tmp/multi-merged-reversed.c" \
  2>>"$tmp/multi-warning.log"
cmp "$tmp/multi-merged.c" "$tmp/multi-merged-reversed.c"
cmp "$tmp/multi-merged.json" "$tmp/multi-merged-reversed.json"
cp "$tmp/multi-merged.c" "$tmp/generation-switch-generated.c"
cc -std=c11 -I../include -I"$tmp" -c generation-switch-driver.c \
  -o "$tmp/multi-merged-driver.o"
c++ "$tmp/multi-merged-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/multi-merged-run"
"$tmp/multi-merged-run" >"$tmp/multi-merged.out"
python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
ram = (tmp / "switch.ram").read_bytes()
expected = " ".join(f"${addr:04x}={ram[addr]:02x}" for addr in range(0x200, 0x203))
assert (tmp / "multi-merged.out").read_text().strip() == expected
PY
cc -std=c11 -I../include -I"$tmp" -c generation-switch-unknown-driver.c \
  -o "$tmp/multi-merged-unknown-driver.o"
c++ "$tmp/multi-merged-unknown-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/multi-merged-unknown-run"
if "$tmp/multi-merged-unknown-run" >"$tmp/multi-merged-unknown.log" 2>&1; then
  echo "Expected unknown merged opcode to fail closed" >&2
  exit 1
fi
grep -q 'Unknown generation instruction at \$0900' "$tmp/multi-merged-unknown.log"
"$apple2tc" "$tmp/switch.b33" --simple-c --generation-aware \
  --run-data="$tmp/multi-a.json" --semantic-inventory="$tmp/multi-single.json" \
  >"$tmp/multi-single.c" 2>>"$tmp/multi-warning.log"
"$apple2tc" "$tmp/switch.b33" --simple-c --generation-aware \
  --run-data="$tmp/multi-a.json" --run-data="$tmp/multi-duplicate.json" \
  --semantic-inventory="$tmp/multi-duplicate-report.json" >"$tmp/multi-duplicate.c" \
  2>>"$tmp/multi-warning.log"
"$apple2tc" "$tmp/switch.b33" --simple-c --generation-aware \
  --run-data="$tmp/multi-a.json" --run-data="$tmp/multi-branch.json" \
  --semantic-inventory="$tmp/multi-branch-report.json" >"$tmp/multi-branch.c" \
  2>>"$tmp/multi-warning.log"
python3 - "$tmp" <<'PY'
import json
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
merged = json.loads((tmp / "multi-merged.json").read_text())
first_observations = [
    item for item in merged["firstObservationAlternatives"] if item["pc"] == 0x0900
]
assert {tuple(item["bytes"]) for item in first_observations} >= {(0xa9, 0x11, 0x60), (0xa0, 0x11, 0x60)}
assert any(str(tmp / "multi-a.json") in item["sources"] for item in first_observations)
assert any(str(tmp / "multi-b.json") in item["sources"] for item in first_observations)
branch_report = json.loads((tmp / "multi-branch-report.json").read_text())
edge = next(item for item in branch_report["observedBranchEdges"]
            if item["origin"] == 0x0300 and item["target"] == 0x0380)
assert str(tmp / "multi-branch.json") in edge["sources"]

single = json.loads((tmp / "multi-single.json").read_text())
duplicate = json.loads((tmp / "multi-duplicate-report.json").read_text())
assert single["bodyCount"] == duplicate["bodyCount"]
assert single["templateCount"] == duplicate["templateCount"]
expected_sources = {str(tmp / "multi-a.json"), str(tmp / "multi-duplicate.json")}
assert duplicate["candidates"]
assert all(expected_sources <= set(candidate["sourceFiles"])
           for candidate in duplicate["candidates"])
duplicate_sources = {
    source for item in duplicate["firstObservationAlternatives"] if item["pc"] == 0x0900
    for source in item["sources"]
}
assert expected_sources <= duplicate_sources
PY
grep -q 'do not record source-image identity' "$tmp/multi-warning.log"
if "$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-a.json" \
    --run-data="$tmp/multi-b.json" >"$tmp/multi-invalid.log" 2>&1; then
  echo "Expected multiple run-data files to require file-local state selection" >&2
  exit 1
fi
grep -q 'generation-state=FILE_INDEX:GENERATION' "$tmp/multi-invalid.log"
if "$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-a.json" \
    --run-data="$tmp/multi-register-mismatch.json" --generation-state=0:0 \
    >"$tmp/multi-register-error.log" 2>&1; then
  echo "Expected mismatched startup registers to reject multiple run-data files" >&2
  exit 1
fi
grep -q 'Incompatible run-data startup registers' "$tmp/multi-register-error.log"
if "$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-a.json" \
    --run-data="$tmp/multi-mapping-mismatch.json" --generation-state=0:0 \
    >"$tmp/multi-mapping-error.log" 2>&1; then
  echo "Expected mismatched machine mappings to reject multiple run-data files" >&2
  exit 1
fi
grep -q 'Incompatible run-data machine mapping' "$tmp/multi-mapping-error.log"
if "$apple2tc" "$tmp/switch.b33" --asm --run-data="$tmp/multi-a.json" \
    --run-data="$tmp/multi-malformed.json" --generation-state=0:0 \
    >"$tmp/multi-malformed-error.log" 2>&1; then
  echo "Expected malformed per-generation evidence to be rejected" >&2
  exit 1
fi
grep -q 'Invalid ExecutedInstructionVariants' "$tmp/multi-malformed-error.log"
if ! "$build/tools/a2run/a2run" "$tmp/shadow-writes.b33" --collect --limit=20 --frames=150 \
    --out="$tmp/shadow-writes.json" >"$tmp/shadow-writes.log" 2>&1; then
  cat "$tmp/shadow-writes.log" >&2
  exit 1
fi
if ! "$build/tools/a2run/a2run" "$tmp/stack-written-code.b33" --collect --limit=20 \
    --frames=150 --snapshot-at=0380 --snapshot-out="$tmp/stack-written-code.ram" \
    --out="$tmp/stack-written-code.json" >"$tmp/stack-written-code.log" 2>&1; then
  cat "$tmp/stack-written-code.log" >&2
  exit 1
fi

python3 - "$tmp" "$build/tools/apple2tc/apple2tc" <<'PY'
import json
import pathlib
import re
import subprocess
import sys
import tempfile

tmp = pathlib.Path(sys.argv[1])
apple2tc = pathlib.Path(sys.argv[2])

def read_case(name, expected_ram, expected_a, expected_x=0x22, expected_y=0,
              expected_sp=0xff):
    ram = (tmp / f"{name}.ram").read_bytes()
    assert len(ram) == 0x10000
    assert ram[0x200:0x200 + len(expected_ram)] == bytes(expected_ram), name
    fields = dict(line.split(maxsplit=1) for line in
                  (tmp / f"{name}.ram.regs").read_text().splitlines())
    for key, value in {"pc": 0x380, "a": expected_a, "x": expected_x, "y": expected_y,
                       "sp": expected_sp, "status": 0x20}.items():
        if value is not None:
            assert int(fields[key], 16) == value, (name, key, fields[key])
    return json.loads((tmp / f"{name}.json").read_text())

def segments_at(recording, addr):
    return [(index, segment["bytes"][addr - segment["addr"]:])
            for index, generation in enumerate(recording["generations"])
            for segment in generation["code"]
            if segment["addr"] <= addr < segment["addr"] + len(segment["bytes"])]

def has_instruction(listing, addr, mnemonic, operand=None):
    for line in listing.splitlines():
        if not line.startswith(f"/*{addr:04X}*/"):
            continue
        if not re.search(rf"\s{mnemonic}\b", line):
            continue
        if operand is None or operand in line:
            return True
    return False

def expect_instruction(listing, addr, mnemonic, operand=None):
    if not has_instruction(listing, addr, mnemonic, operand):
        matching = [line for line in listing.splitlines()
                    if line.startswith(f"/*{addr:04X}*/")]
        raise AssertionError(
            f"missing ${addr:04X} {mnemonic} {operand or ''}; lines={matching}")

switch = read_case("switch", [0x11, 0x22, 0x11], 0x11)
assert switch["Disk2Mounted"] is False
with tempfile.TemporaryDirectory(dir=tmp) as frontend_dir:
    frontend_dir = pathlib.Path(frontend_dir)
    a2emu = apple2tc.parent.parent / "a2emu" / "a2emu"
    emu_recording = frontend_dir / "switch-emu.json"
    emu_snapshot = frontend_dir / "switch-emu.ram"
    emu_result = subprocess.run(
        [str(a2emu), "--headless", str(tmp / "switch.b33"), "--collect", "--limit=20",
         "--frames=150", "--snapshot-at=0380", f"--snapshot-out={emu_snapshot}",
         f"--out={emu_recording}"], capture_output=True)
    assert emu_result.returncode == 0, emu_result.stderr
    assert emu_recording.read_bytes() == (tmp / "switch.json").read_bytes()
    assert emu_snapshot.read_bytes() == (tmp / "switch.ram").read_bytes()
    assert pathlib.Path(str(emu_snapshot) + ".regs").read_bytes() == \
        pathlib.Path(str(tmp / "switch.ram") + ".regs").read_bytes()
with tempfile.TemporaryDirectory(dir=tmp) as disk_dir:
    disk_dir = pathlib.Path(disk_dir)
    disk_path = disk_dir / "empty.dsk"
    disk_path.write_bytes(bytes(143360))
    recording_path = disk_dir / "mounted.json"
    a2run = apple2tc.parent.parent / "a2run" / "a2run"
    mounted = subprocess.run(
        [str(a2run), "--from-rom", "--collect", "--limit=20", "--frames=150",
         f"--disk1={disk_path}", f"--out={recording_path}"], capture_output=True)
    assert mounted.returncode == 0, mounted.stderr
    assert json.loads(recording_path.read_text())["Disk2Mounted"] is True
    invalid_recording = dict(switch, Disk2Mounted="yes")
    invalid_path = disk_dir / "invalid.json"
    invalid_path.write_text(json.dumps(invalid_recording))
    invalid = subprocess.run(
        [str(apple2tc), str(tmp / "switch.b33"), "--generation-aware",
         f"--run-data={invalid_path}"], capture_output=True)
    assert invalid.returncode != 0 and b"Invalid Disk2Mounted" in invalid.stderr
switch_saved_pcs = [generation["regs"]["pc"] for generation in switch["generations"]]
assert switch_saved_pcs == [0x0300, 0x031e, 0x0330, 0x0380], switch_saved_pcs
assert switch["Branches"]["790"] == [0x900]
assert switch["Branches"]["808"] == [0x900]
assert switch["Branches"]["826"] == [0x900]
delayed = read_case("delayed", [0x11, 0x22, 0x11], 0x11, expected_y=1)
no_transition = read_case("no-transition", [0x11, 0x11], 0x11, 0xff)
same_block = read_case(
    "same-block", [0xa2], 0xa2, 0x11, expected_y=None, expected_sp=None)
stack_written_code = json.loads((tmp / "stack-written-code.json").read_text())
stack_ram = (tmp / "stack-written-code.ram").read_bytes()
assert stack_ram[0x13c:0x141] == bytes([0xa9, 0x11, 0x4c, 0x80, 0x03])
stack_regs = dict(line.split(maxsplit=1) for line in
                  (tmp / "stack-written-code.ram.regs").read_text().splitlines())
assert int(stack_regs["pc"], 16) == 0x380 and int(stack_regs["a"], 16) == 0x11
assert stack_written_code["Branches"]["789"] == [0x13c]
stack_first = {
    entry[0]: entry[1:] for entry in stack_written_code["FirstInstructions"]
}
assert stack_first[0x13c][:3] == [0xa9, 0x11, 0x4c]
assert not any(
    segment["addr"] <= 0x13c < segment["addr"] + len(segment["bytes"])
    for generation in stack_written_code["generations"]
    for segment in generation["code"]
), "implicit stack writes are not included in recorded generation segments"
versions = segments_at(switch, 0x900)
assert [entry[1][:2] for entry in versions] == [[0xa9, 0x11], [0xa2, 0x22], [0xa9, 0x11]]
assert versions[0][1][:3] == [0xa9, 0x11, 0x60]
first = {entry[0]: entry[1:] for entry in switch["FirstInstructions"]}
assert first[0x900] == [0xa9, 0x11, 0x60, True]
assert first[0x902][0] == 0x60

memory = bytearray(0x10000)
memory[0x900:0x903] = bytes(first[0x900][:3])
switch_states = []
for generation in switch["generations"]:
    for segment in generation["code"]:
        addr = segment["addr"]
        memory[addr:addr + len(segment["bytes"])] = bytes(segment["bytes"])
    switch_states.append(bytes(memory[0x900:0x903]))
assert switch_states == [
    bytes([0xa9, 0x11, 0x60]),
    bytes([0xa9, 0x11, 0x60]),
    bytes([0xa2, 0x22, 0x60]),
    bytes([0xa9, 0x11, 0x60]),
], "partial segments must retain unchanged instruction bytes"

delayed_versions = segments_at(delayed, 0x900)
assert [entry[1][:2] for entry in delayed_versions] == [
    [0xa9, 0x11], [0xa2, 0x22], [0xa9, 0x11]
]
delayed_saved_pcs = [generation["regs"]["pc"] for generation in delayed["generations"]]
assert delayed_saved_pcs[1] == 0x0323, delayed_saved_pcs
assert delayed_saved_pcs[2] == 0x033e, delayed_saved_pcs
delayed_branches = delayed["Branches"]
assert delayed_branches["790"] == [0x900]  # Initial JSR at $0316.
assert delayed_branches["822"] == [0x900]  # Replacement call at $0336.
assert delayed_branches["840"] == [0x900]  # Restoration call at $0348.

no_transition_versions = segments_at(no_transition, 0x900)
assert [entry[1][:3] for entry in no_transition_versions] == [[0xa9, 0x11, 0x60]]
assert no_transition["Branches"]["790"] == [0x900]
assert no_transition["Branches"]["796"] == [0x900]
no_transition_first = {
    entry[0]: entry[1:] for entry in no_transition["FirstInstructions"]
}
assert no_transition_first[0x900][:3] == [0xa9, 0x11, 0x60]

same_block_versions = segments_at(same_block, 0x305)
assert [entry[1][:2] for entry in same_block_versions] == [[0xa2, 0x11]]
same_block_state_paths = []
for index in range(2):
    output = tmp / f"same-block-state{index}.asm"
    with output.open("w") as stream:
        result = subprocess.run(
            [str(apple2tc), str(tmp / "same-block.b33"), "--asm",
             f"--run-data={tmp / 'same-block.json'}", f"--generation-state={index}"],
            stdout=stream, stderr=subprocess.PIPE, text=True)
    assert result.returncode == 0, result.stderr
    same_block_state_paths.append(output.read_text())
expect_instruction(same_block_state_paths[0], 0x302, "STA")
expect_instruction(same_block_state_paths[0], 0x305, "LDA", "#$11")
expect_instruction(same_block_state_paths[1], 0x305, "LDX", "#$11")
block_lines = [
    line for line in same_block_state_paths[0].splitlines()
    if line == "; Code range [$0300-$030C]"
]
assert len(block_lines) == 1, block_lines

with tempfile.TemporaryDirectory(dir=tmp) as report_dir:
    report_path = pathlib.Path(report_dir) / "inventory.json"
    command = [str(apple2tc), str(tmp / "same-block.b33"), "--generation-aware",
               f"--run-data={tmp / 'same-block.json'}"]
    baseline = subprocess.run(command, capture_output=True)
    with_report = subprocess.run(command + [f"--semantic-inventory={report_path}"],
                                 capture_output=True)
    assert baseline.returncode == with_report.returncode == 0, with_report.stderr
    assert baseline.stdout == with_report.stdout, "inventory changed generated C"
    report = json.loads(report_path.read_text())
    changed = {item["pc"]: set(item["values"]) for item in report["changedOpcodes"]}
    assert changed[0x305] == {0xa9, 0xa2}
    assert 0x300 not in changed and 0x380 not in changed
    assert report["scope"] == "reference-candidates"
    restored_recording = json.loads(json.dumps(same_block))
    start_regs = restored_recording["generations"][0]["regs"]
    restored_recording.pop("ExecutedInstructionVariants", None)
    restored_recording["generations"] = [
        {"regs": start_regs, "code": []},
        {"regs": start_regs, "code": [{"addr": 0x305, "bytes": [0xa2]}]},
        {"regs": start_regs, "code": [{"addr": 0x305, "bytes": [0xa9]}]},
        {"regs": start_regs, "code": []},
    ]
    restored_path = pathlib.Path(report_dir) / "restored-states.json"
    restored_path.write_text(json.dumps(restored_recording))
    restored_report = subprocess.run(
        [str(apple2tc), str(tmp / "same-block.b33"), "--generation-aware",
         f"--run-data={restored_path}", f"--semantic-inventory={report_path}"],
        capture_output=True)
    assert restored_report.returncode == 0, restored_report.stderr
    restored_inventory = json.loads(report_path.read_text())
    source_generations = {
        state["generation"]: state["sourceGenerations"]
        for state in restored_inventory["materializedStates"]
    }
    assert source_generations == {0: [0, 2, 3], 1: [1]}, source_generations
    candidates = report["candidates"]
    assert len(candidates) >= 2 and candidates[0]["generation"] == 0
    entries = candidates[0]["entries"]
    block = next(e for e in entries if e["pc"] == 0x300 and e["kind"] == "block")
    resume = next(e for e in entries
                  if e["pc"] == 0x305 and e["kind"] == "continuation")
    assert [(i["pc"], i["opcode"]) for i in block["instructions"]] == [
        (0x300, 0xa9), (0x302, 0x8d), (0x305, 0xa9), (0x307, 0x8d), (0x30a, 0x4c)
    ]
    assert [i["pc"] for i in resume["instructions"]] == [0x305, 0x307, 0x30a]
    assert block["baseCycles"] == 15 and block["chargesBlockEntry"]
    assert resume["baseCycles"] == 9 and not resume["chargesBlockEntry"]
    assert any(b["address"] == 0x305 and b["source"] == "initial-image"
               for b in resume["bytes"])
    continuations = [e for c in candidates for e in c["entries"]
                     if e["pc"] == 0x305 and e["kind"] == "continuation"]
    assert {e["instructions"][0]["opcode"] for e in continuations} == {0xa9, 0xa2}
    assert len({e["template"] for e in continuations}) == 2
    reference_inst = next(i for i in resume["referenceInstructions"] if i["pc"] == 0x305)
    assert reference_inst["dynamicOperand"]
    unchanged = [e for c in candidates for e in c["entries"] if e["pc"] == 0x380]
    assert len(unchanged) >= 2
    assert len({e["body"] for e in unchanged}) == 1
    assert len({e["referenceBody"] for e in unchanged}) == 1
    all_entries = [e for c in candidates for e in c["entries"]]
    for field, count in (("template", "templateCount"), ("body", "bodyCount"),
                         ("referenceBody", "referenceBodyCount")):
        assert {e[field] for e in all_entries} == set(range(report[count]))
    for e in all_entries:
        assert f'case 0x{e["pc"]:04x}:'.encode() in with_report.stdout
    alternatives = next(e for e in report["entryOpcodes"] if e["pc"] == 0x305)
    assert alternatives["selectionKey"]["status"] == "incomplete"
    assert alternatives["selectionKey"]["addresses"] == []
    starts = {s["pc"]: s["alternatives"] for s in alternatives["opcodeStarts"]}
    assert {v["value"] for v in starts[0x305]} == {0xa9, 0xa2}
    assert any(v["firstExecutedValue"] for v in starts[0x305])
    assert all(v["source"] in ("initial-image", "saved-segment", "first-execution")
               for v in starts[0x305])
    bad = subprocess.run([str(apple2tc), str(tmp / "same-block.b33"),
                          f"--semantic-inventory={report_path}"], capture_output=True)
    assert bad.returncode != 0 and b"requires --generation-aware" in bad.stderr
    bad = subprocess.run([str(apple2tc), str(tmp / "same-block.b33"),
                          "--local-validity-shadow"], capture_output=True)
    assert bad.returncode != 0 and b"requires --generation-aware" in bad.stderr
    assert b"APPLE2TC_LOCAL_VALIDITY_SHADOW" not in baseline.stdout
    local_command = [str(apple2tc), str(tmp / "same-block.b33"),
                     "--generation-local-validity", f"--run-data={tmp / 'same-block.json'}"]
    local = subprocess.run(local_command, capture_output=True)
    assert local.returncode == 0, local.stderr
    assert b"io_set_disk2_rom_present(0)" in local.stdout
    assert b"generation_match" not in local.stdout and b"generation_dirty" not in local.stdout
    local_report = subprocess.run(local_command + [f"--semantic-inventory={report_path}"],
                                  capture_output=True)
    assert local_report.returncode == 0, local_report.stderr
    assert local_report.stdout == local.stdout
    local_inventory = json.loads(report_path.read_text())
    assert local_inventory["scope"] == "local-continuations"
    unit = next(u for u in local_inventory["units"]
                if u["pc"] == 0x305 and u["blockPC"] == 0x300)
    assert unit["complete"] and unit["lowRAM"] and unit["compatibleLayout"] and unit["emitted"]
    assert unit["distinguishable"] and unit["unmaterializedOpcodes"] == []
    assert len(unit["signatures"]) == 2
    assert {signature["instructions"][0]["opcode"] for signature in unit["signatures"]} == \
        {0xa9, 0xa2}
    for signature in unit["signatures"]:
        assert [inst["pc"] for inst in signature["instructions"]] == [0x305, 0x307, 0x30a]
        assert all(constraint["address"] >= 0x305 for constraint in signature["constraints"])
        assert {0x305, 0x307, 0x30a} <= \
            {constraint["address"] for constraint in signature["constraints"]}
    incomplete_data = json.loads(json.dumps(same_block))
    first = next(inst for inst in incomplete_data["FirstInstructions"] if inst[0] == 0x305)
    incomplete_data["GenerationInstructionEvidence"] = {
        "version": 1, "generations": [{"generation": 0, "sites": [{
            "pc": 0x305, "firstBytes": first[1:4],
            "differentOpcode": {"executions": 1, "bytes": [0x00, *first[2:4]]}
        }]}]
    }
    incomplete_path = pathlib.Path(report_dir) / "incomplete-continuation.json"
    incomplete_path.write_text(json.dumps(incomplete_data))
    incomplete = subprocess.run(
        [str(apple2tc), str(tmp / "same-block.b33"), "--generation-local-validity",
         f"--run-data={incomplete_path}", f"--semantic-inventory={report_path}"],
        capture_output=True)
    assert incomplete.returncode == 0, incomplete.stderr
    incomplete_inventory = json.loads(report_path.read_text())
    incomplete_unit = next(u for u in incomplete_inventory["units"]
                           if u["pc"] == 0x305 and u["blockPC"] == 0x300)
    assert not incomplete_unit["complete"] and not incomplete_unit["emitted"]
    assert incomplete_unit["unmaterializedOpcodes"] == [0x00]
    assert b"Unsupported local generation" in incomplete.stdout
    overlap_code_at = pathlib.Path(report_dir) / "overlap-code-at.txt"
    overlap_code_at.write_text("$0380 $0301\n$0380 $0305\n")
    overlap_entry = subprocess.run(
        local_command + [f"--code-at={overlap_code_at}", f"--semantic-inventory={report_path}"],
        capture_output=True)
    assert overlap_entry.returncode == 0, overlap_entry.stderr
    assert b"case 0x0305:" in overlap_entry.stdout
    assert any(u["pc"] == 0x305 and u["blockPC"] == 0x300
               for u in json.loads(report_path.read_text())["units"])
    no_change = subprocess.run(
        [str(apple2tc), str(tmp / "no-transition.b33"), "--generation-local-validity",
         f"--run-data={tmp / 'no-transition.json'}", f"--semantic-inventory={report_path}"],
        capture_output=True)
    assert no_change.returncode == 0, no_change.stderr
    assert json.loads(report_path.read_text())["units"] == []

    terminal_data = json.loads(json.dumps(same_block))
    for generation in terminal_data["generations"]:
        for segment in generation["code"]:
            if segment["addr"] == 0x305:
                segment["bytes"] = [0x60]
    terminal_path = pathlib.Path(report_dir) / "terminal.json"
    terminal_path.write_text(json.dumps(terminal_data))
    terminal = subprocess.run(
        [str(apple2tc), str(tmp / "same-block.b33"), "--generation-local-validity",
         f"--run-data={terminal_path}", f"--semantic-inventory={report_path}"],
        capture_output=True)
    assert terminal.returncode == 0, terminal.stderr
    terminal_inventory = json.loads(report_path.read_text())
    terminal_unit = next(u for u in terminal_inventory["units"]
                         if u["pc"] == 0x305 and u["blockPC"] == 0x300)
    assert not terminal_unit["emitted"] and not terminal_unit["compatibleLayout"]
    assert b"Unsupported local generation" in terminal.stdout
    for option in ("--generation-aware", "--local-validity-shadow", "--no-gen",
                   "--language-card", "--generation-state=0", "--ir"):
        invalid = subprocess.run(local_command + [option], capture_output=True)
        assert invalid.returncode != 0 and b"--generation-local-validity" in invalid.stderr
        assert not invalid.stdout
    missing = subprocess.run([str(apple2tc), str(tmp / "same-block.b33"),
                              "--generation-local-validity"], capture_output=True)
    assert missing.returncode != 0 and b"requires --run-data" in missing.stderr
    legacy = json.loads((tmp / "same-block.json").read_text())
    del legacy["Disk2Mounted"]
    legacy_path = pathlib.Path(report_dir) / "legacy.json"
    legacy_path.write_text(json.dumps(legacy))
    legacy_command = [str(apple2tc), str(tmp / "same-block.b33"),
                      "--generation-local-validity", f"--run-data={legacy_path}"]
    missing = subprocess.run(legacy_command, capture_output=True)
    assert missing.returncode != 0 and b"Recording lacks Disk2Mounted" in missing.stderr
    for choice in ("present", "absent"):
        accepted = subprocess.run(legacy_command + [f"--disk2-rom={choice}"], capture_output=True)
        assert accepted.returncode == 0, accepted.stderr
        expected = 1 if choice == "present" else 0
        assert f"io_set_disk2_rom_present({expected})".encode() in accepted.stdout
    conflict = subprocess.run(local_command + ["--disk2-rom=present"], capture_output=True)
    assert conflict.returncode != 0 and b"conflicts with recorded" in conflict.stderr
    invalid = subprocess.run(local_command + ["--disk2-rom=maybe"], capture_output=True)
    assert invalid.returncode != 0 and b"--disk2-rom" in invalid.stderr
    duplicate = subprocess.run(legacy_command + ["--disk2-rom=present", "--disk2-rom=absent"],
                               capture_output=True)
    assert duplicate.returncode != 0 and b"specified once" in duplicate.stderr
    reference = subprocess.run(command + ["--disk2-rom=absent"], capture_output=True)
    assert reference.returncode != 0 and b"requires --generation-local-validity" in reference.stderr
    no_change_command = [str(apple2tc), str(tmp / "no-transition.b33"),
                         "--generation-local-validity", f"--run-data={tmp / 'no-transition.json'}"]
    generated = subprocess.run(no_change_command, capture_output=True)
    assert generated.returncode == 0, generated.stderr
    source = generated.stdout.decode()
    entry = source.split("case 0x0300:", 1)[1].split("case 0x", 1)[0]
    assert "CYCLES(0x0300" in entry and "Unsupported local generation" not in entry
    generated_path = pathlib.Path(report_dir) / "generation-switch-generated.c"
    generated_path.write_bytes(generated.stdout)
    obj = pathlib.Path(report_dir) / "driver.o"
    exe = pathlib.Path(report_dir) / "run"
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                    "generation-switch-driver.c", "-o", str(obj)], check=True)
    build = apple2tc.parent.parent.parent
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    execution = subprocess.run([str(exe)], capture_output=True)
    assert execution.returncode == 0, execution.stderr
    ram = (tmp / "no-transition.ram").read_bytes()
    expected = " ".join(f"${addr:04x}={ram[addr]:02x}" for addr in range(0x200, 0x203))
    assert execution.stdout.decode().strip() == expected

    costs = {int(pc, 16): int(cycles) for pc, cycles in
             re.findall(r"CYCLES\(0x([0-9a-fA-F]+),\s*(\d+)\)", source)}
    assert 0x300 in costs and 0x380 in costs
    work = pathlib.Path(report_dir)
    probe = work / "timing.probe"
    sites = ", ".join(f"${pc:04X}" for pc in sorted(costs) if pc != 0x380)
    probe.write_text('probe visit(site = pc) { printf("%04X\\n", site) }\n'
                     'probe finish() { stop }\n'
                     f"install visit at {sites}\ninstall finish at $0380\n")
    interpreter_ram = work / "interpreter.ram"
    interpreter_probes = work / "interpreter.probes"
    interpreter = subprocess.run(
        [str(build / "tools/a2run/a2run"), str(tmp / "no-transition.b33"),
         "--from-rom", "--frames=150", "--trace", f"--probe={probe}",
         f"--probe-out={interpreter_probes}", "--snapshot-at=0380",
         f"--snapshot-out={interpreter_ram}"], capture_output=True, text=True)
    assert interpreter.returncode == 0, interpreter.stderr
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                    "generation-switch-yield-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)

    def events(trace, start_pc=0x300):
        found = []
        for line in trace.splitlines():
            match = re.match(r"\s*(\d+)\s+([0-9A-F]{4}):", line)
            if match:
                cycles, pc = int(match.group(1)), int(match.group(2), 16)
                if pc in costs:
                    found.append((cycles, pc))
                if pc == 0x380:
                    break
        assert found and found[0][1] == start_pc and found[-1][1] == 0x380, (found, trace[:3000])
        return found

    def fields(path):
        return dict(line.split(maxsplit=1) for line in path.read_text().splitlines())

    interp_events = events(interpreter.stdout)
    expected_events = [(cycles - interp_events[0][0], pc) for cycles, pc in interp_events]
    interp_regs = fields(pathlib.Path(str(interpreter_ram) + ".regs"))
    for budget in (1, 1000):
        gen_ram = work / f"generated-{budget}.ram"
        gen_probes = work / f"generated-{budget}.probes"
        generated_run = subprocess.run(
            [str(exe), str(probe), str(gen_probes), str(gen_ram), str(budget)],
            capture_output=True, text=True)
        assert generated_run.returncode == 0, generated_run.stderr
        gen_events = [(cycles - costs[pc], pc) for cycles, pc in events(generated_run.stdout)]
        assert [(cycles - gen_events[0][0], pc) for cycles, pc in gen_events] == expected_events
        assert gen_probes.read_text() == interpreter_probes.read_text()
        for start, end in ((0x200, 0x202), (0x900, 0x903)):
            actual_ram = gen_ram.read_bytes()[start:end]
            expected_ram = interpreter_ram.read_bytes()[start:end]
            assert actual_ram == expected_ram, (budget, hex(start), actual_ram, expected_ram)
        gen_regs = fields(pathlib.Path(str(gen_ram) + ".regs"))
        for key in ("pc", "a", "x", "y", "sp", "status"):
            assert gen_regs[key] == interp_regs[key], (budget, key, gen_regs[key], interp_regs[key])
        offset = interp_events[0][0] - gen_events[0][0]
        assert int(gen_regs["cycles"]) - costs[0x380] + offset == int(interp_regs["cycles"])
    generated_path.write_bytes(local.stdout)
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                    "generation-switch-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    execution = subprocess.run([str(exe)], capture_output=True, text=True)
    assert execution.returncode == 0, execution.stderr
    same_block_ram = (tmp / "same-block.ram").read_bytes()
    expected = " ".join(f"${addr:04x}={same_block_ram[addr]:02x}"
                        for addr in range(0x200, 0x203))
    assert execution.stdout.strip() == expected

    same_source = local.stdout.decode()
    same_case = re.search(r"case 0x0300:.*?(?=\n    case 0x|\n    default:)",
                          same_source, re.DOTALL).group()
    assert same_case.count("CYCLES(") == 1 and same_case.count("a2_local_resolve(") == 1
    assert same_case.index("$0302 STA") < same_case.index("a2_local_resolve(") < \
        same_case.index("$0305 LDA")
    assert "$0305 LDX" in same_case and "CYCLES(0x0305" not in same_case
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                    "generation-local-continuation-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    subprocess.run([str(exe)], check=True)
    invalid_continuation = subprocess.run([str(exe), "invalid"], capture_output=True, text=True)
    assert invalid_continuation.returncode != 0
    assert "Invalid local code at $0305" in invalid_continuation.stderr
    assert "pc=0305 result=55 cycles=6" in invalid_continuation.stdout
    external_code_at = work / "external-code-at.txt"
    external_code_at.write_text("$0380 $0305\n")
    external = subprocess.run(local_command + [f"--code-at={external_code_at}"],
                              capture_output=True)
    assert external.returncode == 0, external.stderr
    generated_path.write_bytes(external.stdout)
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                    "generation-local-continuation-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    subprocess.run([str(exe), "external"], check=True)
    external_invalid = subprocess.run([str(exe), "external-invalid"],
                                      capture_output=True, text=True)
    assert external_invalid.returncode != 0
    assert "Invalid local code at $0305" in external_invalid.stderr
    generated_path.write_bytes(local.stdout)

    same_probe = work / "same-local.probe"
    same_probe.write_text('probe visit(site = pc) { printf("%04X\\n", site) }\n'
                          'probe finish() { stop }\n'
                          'install visit at $0300\ninstall finish at $0380\n')
    same_interpreter_ram = work / "same-local-interpreter.ram"
    same_interpreter_probes = work / "same-local-interpreter.probes"
    same_interpreter = subprocess.run(
        [str(build / "tools/a2run/a2run"), str(tmp / "same-block.b33"), "--from-rom",
         "--frames=150", "--trace", f"--probe={same_probe}",
         f"--probe-out={same_interpreter_probes}", "--snapshot-at=0380",
         f"--snapshot-out={same_interpreter_ram}"], capture_output=True, text=True)
    assert same_interpreter.returncode == 0, same_interpreter.stderr
    costs = {int(pc, 16): int(cycles) for pc, cycles in
             re.findall(r"CYCLES\(0x([0-9a-fA-F]+),\s*(\d+)\)", same_source)}
    same_events = events(same_interpreter.stdout)
    same_expected = [(cycles - same_events[0][0], pc) for cycles, pc in same_events]
    same_regs = fields(pathlib.Path(str(same_interpreter_ram) + ".regs"))
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                    "generation-switch-yield-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    for budget in (1, 1000):
        gen_ram = work / f"same-local-{budget}.ram"
        gen_probes = work / f"same-local-{budget}.probes"
        generated_run = subprocess.run(
            [str(exe), str(same_probe), str(gen_probes), str(gen_ram), str(budget),
             same_regs["y"], same_regs["sp"]],
            capture_output=True, text=True)
        assert generated_run.returncode == 0, generated_run.stderr
        gen_events = [(cycles - costs[pc], pc) for cycles, pc in events(generated_run.stdout)]
        assert [(cycles - gen_events[0][0], pc) for cycles, pc in gen_events] == same_expected
        assert gen_probes.read_text() == same_interpreter_probes.read_text()
        for start, end in ((0x200, 0x201), (0x300, 0x30d)):
            actual = gen_ram.read_bytes()[start:end]
            expected = same_interpreter_ram.read_bytes()[start:end]
            assert actual == expected, (budget, hex(start), actual, expected)
        gen_regs = fields(pathlib.Path(str(gen_ram) + ".regs"))
        for key in ("pc", "a", "x", "y", "sp", "status"):
            assert gen_regs[key] == same_regs[key], (budget, key, gen_regs[key], same_regs[key])
        offset = same_events[0][0] - gen_events[0][0]
        assert int(gen_regs["cycles"]) - costs[0x380] + offset == int(same_regs["cycles"])

    unrelated_binary = work / "unrelated.b33"
    unrelated_data = work / "unrelated.json"
    unrelated_ram = work / "unrelated.ram"
    subprocess.run([str(build / "tools/a6502/a6502"), "generation-local-unrelated-store.s",
                    str(unrelated_binary)], check=True, capture_output=True)
    unrelated_interpreter = subprocess.run(
        [str(build / "tools/a2run/a2run"), str(unrelated_binary), "--collect", "--limit=20",
         "--frames=150", "--snapshot-at=0380", f"--snapshot-out={unrelated_ram}",
         f"--out={unrelated_data}"], capture_output=True)
    assert unrelated_interpreter.returncode == 0, unrelated_interpreter.stderr
    unrelated = subprocess.run(
        [str(apple2tc), str(unrelated_binary), "--generation-local-validity",
         f"--run-data={unrelated_data}"], capture_output=True)
    assert unrelated.returncode == 0, unrelated.stderr
    unrelated_case = re.search(r"case 0x0300:.*?(?=\n    case 0x|\n    default:)",
                               unrelated.stdout.decode(), re.DOTALL).group()
    assert unrelated_case.count("a2_local_resolve(") == 1
    assert unrelated_case.index("$0302 STA") < unrelated_case.index("$0307 STA") < \
        unrelated_case.index("a2_local_resolve(") < unrelated_case.index("$030A LDA")
    generated_path.write_bytes(unrelated.stdout)
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                    "generation-switch-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    execution = subprocess.run([str(exe)], capture_output=True, text=True)
    assert execution.returncode == 0, execution.stderr
    unrelated_bytes = unrelated_ram.read_bytes()
    expected = " ".join(f"${addr:04x}={unrelated_bytes[addr]:02x}"
                        for addr in range(0x200, 0x203))
    assert execution.stdout.strip() == expected

    for name, assembly, entry, split, code_start, code_end, probe_sites in (
        ("indirect", "generation-validity-indirect-hit.s", 0x300, 0x30e,
         0x300, 0x316, [0x300]),
        ("indexed", "generation-local-indexed-store.s", 0x320, 0x325,
         0x320, 0x32b, [0x300, 0x320]),
        ("terminal-suffix", "generation-local-terminal-continuation.s", 0x320, 0x326,
         0x320, 0x32f, [0x300, 0x30a, 0x312, 0x320]),
        ("timing", "generation-local-timing.s", 0x320, 0x325,
         0x320, 0x331, [0x300, 0x320]),
    ):
        binary = work / f"{name}.b33"
        recording = work / f"{name}.json"
        subprocess.run([str(build / "tools/a6502/a6502"), assembly, str(binary)],
                       check=True, capture_output=True)
        collected = subprocess.run(
            [str(build / "tools/a2run/a2run"), str(binary), "--collect", "--limit=20",
             "--frames=150", f"--out={recording}"], capture_output=True)
        assert collected.returncode == 0, collected.stderr
        emitted = subprocess.run(
            [str(apple2tc), str(binary), "--generation-local-validity",
             f"--run-data={recording}", f"--semantic-inventory={report_path}"],
            capture_output=True)
        assert emitted.returncode == 0, emitted.stderr
        unit = next(u for u in json.loads(report_path.read_text())["units"]
                    if u["pc"] == split and u["blockPC"] == entry)
        assert unit["emitted"], (name, unit)
        source = emitted.stdout.decode()
        block = re.search(rf"case 0x{entry:04x}:.*?(?=\n    case 0x|\n    default:)",
                          source, re.DOTALL).group()
        assert block.count("CYCLES(") == 1 and block.count("a2_local_resolve(") == 1
        if name == "terminal-suffix":
            assert "$0326 RTS" in block and "$0326 STA" in block
            assert re.search(r"s_cycles [+-]= \d+; s_remaining_cycles [-+]= \d+;", block)
            assert not unit["compatibleLayout"]
            assert len({signature["baseCycles"] for signature in unit["signatures"]}) == 2
        generated_path.write_bytes(emitted.stdout)
        if name == "indexed":
            subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                            "generation-local-indexed-driver.c", "-o", str(obj)], check=True)
            subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                            str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm",
                            "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)
            invalid = subprocess.run([str(exe), "operand"], capture_output=True, text=True)
            assert invalid.returncode != 0 and "Invalid local code at $0325" in invalid.stderr
            assert "pc=0325 result=55" in invalid.stdout
        if name == "terminal-suffix":
            subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                            "generation-local-terminal-driver.c", "-o", str(obj)], check=True)
            subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                            str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm",
                            "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True)
            invalid = subprocess.run([str(exe), "operand"], capture_output=True, text=True)
            assert invalid.returncode != 0 and "Invalid local code at $0326" in invalid.stderr
            assert "pc=0326 cycles=8 result=55" in invalid.stdout
        probe_path = work / f"{name}.probe"
        sites = ", ".join(f"${pc:04X}" for pc in probe_sites)
        probe_path.write_text('probe visit(site = pc) { printf("%04X\\n", site) }\n'
                              'probe finish() { stop }\n'
                              f"install visit at {sites}\ninstall finish at $0380\n")
        interp_ram = work / f"{name}-interpreter.ram"
        interp_probe = work / f"{name}-interpreter.probes"
        interp = subprocess.run(
            [str(build / "tools/a2run/a2run"), str(binary), "--from-rom", "--frames=150",
             "--trace", f"--probe={probe_path}", f"--probe-out={interp_probe}",
             "--snapshot-at=0380", f"--snapshot-out={interp_ram}"],
            capture_output=True, text=True)
        assert interp.returncode == 0, interp.stderr
        costs = {int(pc, 16): int(cycles) for pc, cycles in
                 re.findall(r"CYCLES\(0x([0-9a-fA-F]+),\s*(\d+)\)", source)}
        interp_events = events(interp.stdout)
        expected_events = [(cycles - interp_events[0][0], pc) for cycles, pc in interp_events]
        interp_regs = fields(pathlib.Path(str(interp_ram) + ".regs"))
        subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                        "generation-switch-yield-driver.c", "-o", str(obj)], check=True)
        subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                        str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                       check=True)
        for budget in (1, 1000):
            gen_ram = work / f"{name}-{budget}.ram"
            gen_probe = work / f"{name}-{budget}.probes"
            execution = subprocess.run(
                [str(exe), str(probe_path), str(gen_probe), str(gen_ram), str(budget),
                 interp_regs["y"], interp_regs["sp"]], capture_output=True, text=True)
            assert execution.returncode == 0, (name, execution.stderr)
            gen_events = [(cycles - costs[pc], pc) for cycles, pc in events(execution.stdout)]
            assert [(cycles - gen_events[0][0], pc) for cycles, pc in gen_events] == expected_events
            assert gen_probe.read_text() == interp_probe.read_text()
            for start, end in ((0x200, 0x201), (code_start, code_end)):
                assert gen_ram.read_bytes()[start:end] == interp_ram.read_bytes()[start:end]
            if name == "terminal-suffix":
                assert gen_ram.read_bytes()[0x201] == interp_ram.read_bytes()[0x201] == 0x11
            if name == "timing":
                assert gen_ram.read_bytes()[0x200:0x202] == \
                    interp_ram.read_bytes()[0x200:0x202] == bytes([0x33, 0x77])
                assert gen_ram.read_bytes()[0x220:0x222] == \
                    interp_ram.read_bytes()[0x220:0x222] == bytes([0x55, 0xa9])
            gen_regs = fields(pathlib.Path(str(gen_ram) + ".regs"))
            for key in ("pc", "a", "x", "y", "sp", "status"):
                assert gen_regs[key] == interp_regs[key], (name, budget, key)
            offset = interp_events[0][0] - gen_events[0][0]
            assert int(gen_regs["cycles"]) - costs[0x380] + offset == int(interp_regs["cycles"])

    overlay_binary = work / "overlay.b33"
    overlay_recording = work / "overlay.json"
    subprocess.run([str(build / "tools/a6502/a6502"), "generation-local-overlay.s",
                    str(overlay_binary)], check=True, capture_output=True)
    collected = subprocess.run(
        [str(build / "tools/a2run/a2run"), str(overlay_binary), "--collect", "--limit=20",
         "--frames=150", f"--out={overlay_recording}"], capture_output=True)
    assert collected.returncode == 0, collected.stderr
    overlay = subprocess.run(
        [str(apple2tc), str(overlay_binary), "--generation-local-validity",
         f"--run-data={overlay_recording}"], capture_output=True)
    assert overlay.returncode == 0, overlay.stderr
    overlay_source = overlay.stdout.decode()
    overlay_case = re.search(r"case 0x0400:.*?(?=\n    case 0x|\n    default:)",
                             overlay_source, re.DOTALL).group()
    assert "switch (match.body)" in overlay_case
    generated_path.write_bytes(overlay.stdout)
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                    "generation-local-overlay-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    subprocess.run([str(exe)], check=True)
    for mode in ("install", "restore"):
        incomplete = subprocess.run([str(exe), mode], capture_output=True, text=True)
        assert incomplete.returncode != 0 and "Invalid local code at $0400" in incomplete.stderr
        assert "a=66 result=55" in incomplete.stdout
    costs = {int(pc, 16): int(cycles) for pc, cycles in
             re.findall(r"CYCLES\(0x([0-9a-fA-F]+),\s*(\d+)\)", overlay_source)}
    overlay_probe = work / "overlay.probe"
    sites = ", ".join(f"${pc:04X}" for pc in sorted(costs) if pc != 0x380)
    overlay_probe.write_text('probe visit(site = pc) { printf("%04X\\n", site) }\n'
                             'probe finish() { stop }\n'
                             f"install visit at {sites}\ninstall finish at $0380\n")
    interp_ram = work / "overlay-interpreter.ram"
    interp_probe = work / "overlay-interpreter.probes"
    interp = subprocess.run(
        [str(build / "tools/a2run/a2run"), str(overlay_binary), "--from-rom", "--frames=150",
         "--trace", f"--probe={overlay_probe}", f"--probe-out={interp_probe}",
         "--snapshot-at=0380", f"--snapshot-out={interp_ram}"],
        capture_output=True, text=True)
    assert interp.returncode == 0, interp.stderr
    interp_events = events(interp.stdout)
    expected_events = [(cycles - interp_events[0][0], pc) for cycles, pc in interp_events]
    interp_regs = fields(pathlib.Path(str(interp_ram) + ".regs"))
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                    "generation-switch-yield-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    for budget in (1, 1000):
        gen_ram = work / f"overlay-{budget}.ram"
        gen_probe = work / f"overlay-{budget}.probes"
        run = subprocess.run(
            [str(exe), str(overlay_probe), str(gen_probe), str(gen_ram), str(budget),
             interp_regs["y"], interp_regs["sp"]], capture_output=True, text=True)
        assert run.returncode == 0, run.stderr
        gen_events = [(cycles - costs[pc], pc) for cycles, pc in events(run.stdout)]
        assert [(cycles - gen_events[0][0], pc) for cycles, pc in gen_events] == expected_events
        assert gen_probe.read_text() == interp_probe.read_text()
        for start, end in ((0x200, 0x203), (0x400, 0x40b)):
            assert gen_ram.read_bytes()[start:end] == interp_ram.read_bytes()[start:end]
        gen_regs = fields(pathlib.Path(str(gen_ram) + ".regs"))
        for key in ("pc", "a", "x", "y", "sp", "status"):
            assert gen_regs[key] == interp_regs[key], (budget, key, gen_regs[key], interp_regs[key])
        offset = interp_events[0][0] - gen_events[0][0]
        assert int(gen_regs["cycles"]) - costs[0x380] + offset == int(interp_regs["cycles"])
    disk_binary = pathlib.Path(report_dir) / "disk-read.b33"
    image = bytearray([0xea] * 0x83)
    image[:9] = bytes([0xad, 0x00, 0xc6, 0x8d, 0x00, 0x02, 0x4c, 0x80, 0x03])
    image[0x80:] = bytes([0x4c, 0x80, 0x03])
    disk_binary.write_bytes(bytes([0x00, 0x03, len(image), 0x00]) + image)
    disk_record_path = work / "disk-read.json"
    boot_rom = bytearray([0xea] * 0x3000)
    boot_rom[0x2ffc:0x2ffe] = bytes([0x3c, 0xd4])
    boot_rom_path = work / "boot.rom"
    boot_rom_path.write_bytes(boot_rom)
    disk_path = work / "empty.dsk"
    disk_path.write_bytes(bytes(143360))
    for present, expected in ((True, "a2"), (False, "00")):
        disk_args = [f"--disk1={disk_path}"] if present else []
        recorded = subprocess.run(
            [str(build / "tools/a2run/a2run"), str(disk_binary), f"--rom={boot_rom_path}",
             "--collect", "--limit=20", "--frames=150", "--snapshot-at=0380",
             f"--snapshot-out={interpreter_ram}", f"--out={disk_record_path}"] + disk_args,
            capture_output=True, text=True)
        assert recorded.returncode == 0, recorded.stderr
        assert json.loads(disk_record_path.read_text())["Disk2Mounted"] is present
        assert interpreter_ram.read_bytes()[0x200] == int(expected, 16)
        generated = subprocess.run(
            [str(apple2tc), str(disk_binary), "--generation-local-validity",
             f"--run-data={disk_record_path}"], capture_output=True)
        assert generated.returncode == 0, generated.stderr
        source = generated.stdout.decode()
        assert ("static const uint8_t s_mem_c600" in source) == present
        generated_path.write_bytes(generated.stdout)
        subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                        "generation-switch-driver.c", "-o", str(obj)], check=True)
        subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                        str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                       check=True)
        execution = subprocess.run([str(exe)], capture_output=True)
        assert execution.returncode == 0, execution.stderr
        assert f"$0200={expected}" in execution.stdout.decode(), execution.stdout
        costs = {int(pc, 16): int(cycles) for pc, cycles in
                 re.findall(r"CYCLES\(0x([0-9a-fA-F]+),\s*(\d+)\)", source)}
        probe.write_text('probe finish() { stop }\ninstall finish at $0380\n')
        interpreter = subprocess.run(
            [str(build / "tools/a2run/a2run"), str(disk_binary), f"--rom={boot_rom_path}",
             "--collect", "--limit=20", "--frames=150", "--trace", f"--probe={probe}",
             f"--probe-out={interpreter_probes}", "--snapshot-at=0380",
             f"--snapshot-out={interpreter_ram}", f"--out={work / 'disk-trace.json'}"] +
            disk_args, capture_output=True, text=True)
        assert interpreter.returncode == 0, interpreter.stderr
        subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                        "generation-switch-yield-driver.c", "-o", str(obj)], check=True)
        subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                        str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                       check=True)
        # The warm-restart breakpoint changes PC to $0300 after the trace
        # captured its old $D43C address, before executing the first instruction.
        trace = re.sub(r"(?m)^(\s*\d+\s+)D43C:", r"\g<1>0300:",
                       interpreter.stdout, count=1)
        interp_events = events(trace)
        expected_events = [(cycles - interp_events[0][0], pc) for cycles, pc in interp_events]
        interp_regs = fields(pathlib.Path(str(interpreter_ram) + ".regs"))
        for budget in (1, 1000):
            gen_ram = work / f"disk-generated-{budget}.ram"
            gen_probes = work / f"disk-generated-{budget}.probes"
            generated_run = subprocess.run(
                [str(exe), str(probe), str(gen_probes), str(gen_ram), str(budget)],
                capture_output=True, text=True)
            assert generated_run.returncode == 0, generated_run.stderr
            gen_events = [(cycles - costs[pc], pc) for cycles, pc in events(generated_run.stdout)]
            assert [(cycles - gen_events[0][0], pc) for cycles, pc in gen_events] == expected_events
            assert gen_probes.read_text() == interpreter_probes.read_text()
            assert gen_ram.read_bytes()[0x200] == interpreter_ram.read_bytes()[0x200]
            gen_regs = fields(pathlib.Path(str(gen_ram) + ".regs"))
            for key in ("pc", "a", "x", "y", "sp", "status"):
                assert gen_regs[key] == interp_regs[key], (present, budget, key)
            offset = interp_events[0][0] - gen_events[0][0]
            assert int(gen_regs["cycles"]) - costs[0x380] + offset == int(interp_regs["cycles"])

    rom = bytearray([0xea] * 0x1000)
    rom[:21] = bytes([0xa9, 0x4c, 0x8d, 0x80, 0x03,
                      0xa9, 0x80, 0x8d, 0x81, 0x03,
                      0xa9, 0x03, 0x8d, 0x82, 0x03,
                      0xad, 0x40, 0xf0, 0x8d, 0x00, 0x02])
    rom[21:30] = bytes([0xad, 0x00, 0xe0, 0x8d, 0x01, 0x02, 0x4c, 0x80, 0x03])
    rom[0x40] = 0x42
    rom[0xffc:0xffe] = bytes([0x00, 0xf0])
    rom_path = work / "input.rom"
    rom_path.write_bytes(rom)
    rom_record = work / "rom.json"
    rom_ram = work / "rom-interpreter.ram"
    recorded = subprocess.run(
        [str(build / "tools/a2run/a2run"), f"--rom={rom_path}", "--from-rom",
         "--collect", "--limit=20", "--frames=150", "--snapshot-at=0380",
         f"--snapshot-out={rom_ram}", f"--out={rom_record}"], capture_output=True, text=True)
    assert recorded.returncode == 0, recorded.stderr
    rom_command = [str(apple2tc), str(rom_path), "--rom", "--generation-local-validity",
                   f"--run-data={rom_record}"]
    generated = subprocess.run(rom_command, capture_output=True)
    assert generated.returncode == 0, generated.stderr
    rom_source = generated.stdout.decode()
    rom_case = re.search(r"case 0xf000:.*?(?=\n    case 0x|\n    default:)",
                         rom_source, re.DOTALL)
    assert rom_case and "Unsupported local generation" not in rom_case.group()
    generated_path.write_bytes(generated.stdout)
    subprocess.run(["cc", "-std=c11", "-DPRESERVE_START_PC", "-I../include",
                    f"-I{report_dir}", "-c", "generation-switch-driver.c", "-o", str(obj)],
                   check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    execution = subprocess.run([str(exe)], capture_output=True)
    assert execution.returncode == 0, execution.stderr
    assert "$0200=42" in execution.stdout.decode()
    assert "$0201=ff" in execution.stdout.decode()
    assert rom_ram.read_bytes()[0x200] == 0x42
    assert rom_ram.read_bytes()[0x201] == 0xff

    costs = {int(pc, 16): int(cycles) for pc, cycles in
             re.findall(r"CYCLES\(0x([0-9a-fA-F]+),\s*(\d+)\)", rom_source)}
    assert 0xf000 in costs and 0x380 in costs
    sites = ", ".join(f"${pc:04X}" for pc in sorted(costs) if pc != 0x380)
    probe.write_text('probe visit(site = pc) { printf("%04X\\n", site) }\n'
                     'probe finish() { stop }\n'
                     f"install visit at {sites}\ninstall finish at $0380\n")
    interpreter = subprocess.run(
        [str(build / "tools/a2run/a2run"), f"--rom={rom_path}", "--from-rom",
         "--collect", "--limit=20", "--frames=150", "--trace", f"--probe={probe}",
         f"--probe-out={interpreter_probes}", "--snapshot-at=0380",
         f"--snapshot-out={interpreter_ram}", f"--out={work / 'rom-trace.json'}"],
        capture_output=True, text=True)
    assert interpreter.returncode == 0, interpreter.stderr
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{report_dir}", "-c",
                    "generation-switch-yield-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    interp_events = events(interpreter.stdout, 0xf000)
    expected_events = [(cycles - interp_events[0][0], pc) for cycles, pc in interp_events]
    interp_regs = fields(pathlib.Path(str(interpreter_ram) + ".regs"))
    for budget in (1, 1000):
        gen_ram = work / f"rom-generated-{budget}.ram"
        gen_probes = work / f"rom-generated-{budget}.probes"
        generated_run = subprocess.run(
            [str(exe), str(probe), str(gen_probes), str(gen_ram), str(budget)],
            capture_output=True, text=True)
        assert generated_run.returncode == 0, generated_run.stderr
        gen_events = [(cycles - costs[pc], pc)
                      for cycles, pc in events(generated_run.stdout, 0xf000)]
        assert [(cycles - gen_events[0][0], pc) for cycles, pc in gen_events] == expected_events
        assert gen_probes.read_text() == interpreter_probes.read_text()
        assert gen_ram.read_bytes()[0x200:0x202] == interpreter_ram.read_bytes()[0x200:0x202]
        gen_regs = fields(pathlib.Path(str(gen_ram) + ".regs"))
        for key in ("pc", "a", "x", "y", "sp", "status"):
            assert gen_regs[key] == interp_regs[key], (budget, key, gen_regs[key], interp_regs[key])
        offset = interp_events[0][0] - gen_events[0][0]
        assert int(gen_regs["cycles"]) - costs[0x380] + offset == int(interp_regs["cycles"])

    conflicting = json.loads(rom_record.read_text())
    for instruction in conflicting["FirstInstructions"]:
        if instruction[0] == 0xf000:
            instruction[1] ^= 1
            break
    else:
        raise AssertionError("ROM entry missing from recording")
    conflict_path = work / "rom-conflict.json"
    conflict_path.write_text(json.dumps(conflicting))
    conflict = subprocess.run(rom_command[:-1] + [f"--run-data={conflict_path}"],
                              capture_output=True)
    assert conflict.returncode != 0 and b"conflicts with the input ROM" in conflict.stderr
    full_rom = work / "full.rom"
    full_rom.write_bytes(bytes([0xff]) * 0x2000 + rom)
    full = subprocess.run([str(apple2tc), str(full_rom), "--rom",
                           "--generation-local-validity", f"--run-data={rom_record}"],
                          capture_output=True)
    assert full.returncode == 0, full.stderr
    oversized = work / "oversized.rom"
    oversized.write_bytes(bytes(0x3001))
    rejected = subprocess.run([str(apple2tc), str(oversized), "--rom",
                               "--generation-local-validity", f"--run-data={rom_record}"],
                              capture_output=True)
    assert rejected.returncode != 0 and b"within $D000-$FFFF" in rejected.stderr
    for path in ("", str(pathlib.Path(report_dir) / "missing" / "report.json")):
        bad = subprocess.run(command + [f"--semantic-inventory={path}"], capture_output=True)
        assert bad.returncode != 0 and bad.stderr

with tempfile.TemporaryDirectory(dir=tmp) as fixture_dir:
    fixture = pathlib.Path(fixture_dir)
    binary, recording = fixture / "overlap.b33", fixture / "overlap.json"
    code_at, report_path = fixture / "code-at.txt", fixture / "report.json"
    subprocess.run([str(apple2tc.parent.parent / "a6502" / "a6502"),
                    "generation-semantic-overlap.s", str(binary)], check=True,
                   capture_output=True)
    subprocess.run([str(apple2tc.parent.parent / "a2run" / "a2run"), str(binary),
                    "--collect", "--limit=20", "--frames=10", f"--out={recording}"],
                   check=True, capture_output=True)
    observed_pcs = {i[0] for i in json.loads(recording.read_text())["FirstInstructions"]}
    assert 0x340 in observed_pcs and 0x341 not in observed_pcs and 0x30a not in observed_pcs
    code_at.write_text("$0304 $0341\n")
    subprocess.run([str(apple2tc), str(binary), "--generation-aware",
                    f"--run-data={recording}", f"--code-at={code_at}",
                    f"--semantic-inventory={report_path}"], check=True,
                   stdout=subprocess.DEVNULL)
    report = json.loads(report_path.read_text())
    entries = report["candidates"][0]["entries"]
    block = next(e for e in entries if e["pc"] == 0x340)
    overlap = next(e for e in entries if e["pc"] == 0x341)
    operand_byte = next(b for b in block["bytes"] if b["address"] == 0x341)
    opcode_byte = next(b for b in overlap["bytes"] if b["address"] == 0x341)
    assert operand_byte["offset"] == 1 and opcode_byte["offset"] == 0
    assert operand_byte["value"] == opcode_byte["value"] == 0x60
    assert operand_byte["mutability"] == opcode_byte["mutability"] == "writable"
    assert any(d["address"] == 0x341 and d["value"] == 0x60
               and d["mutability"] == "writable"
               for d in block["staticDependencies"])
    starts = next(e["opcodeStarts"] for e in report["entryOpcodes"] if e["pc"] == 0x341)
    assert starts[0]["pc"] == 0x341 and starts[0]["alternatives"][0]["value"] == 0x60
    assert not starts[0]["alternatives"][0]["firstExecutedValue"]
    block_key = next(e["selectionKey"] for e in report["entryOpcodes"] if e["pc"] == 0x340)
    assert block_key["status"] == "single-body" and block_key["addresses"] == []
    assert block_key["validationSizes"][0]["knownAndUnknownDependencies"] == 3
    data = json.loads(recording.read_text())
    overlap_recording = json.loads(json.dumps(data))
    overlap_recording["FirstInstructions"].append([0x341, 0x60, 0x03, 0x60, False])
    overlap_recording["GenerationInstructionEvidence"] = {
        "version": 1, "generations": [{"generation": 0, "sites": [{
            "pc": 0x341, "firstBytes": [0x60, 0x03, 0x60],
            "differentOpcode": {"executions": 1, "bytes": [0x61, 0x03, 0x60]}
        }]}]
    }
    overlap_path = fixture / "overlap-evidence.json"
    overlap_path.write_text(json.dumps(overlap_recording))
    result = subprocess.run(
        [str(apple2tc), str(binary), "--generation-aware", f"--run-data={overlap_path}",
         f"--code-at={code_at}", f"--semantic-inventory={report_path}"], capture_output=True)
    assert result.returncode == 0, result.stderr
    overlap_report = json.loads(report_path.read_text())
    changed = {item["pc"]: set(item["values"]) for item in overlap_report["changedOpcodes"]}
    assert changed[0x341] == {0x60, 0x61}
    local_overlap = subprocess.run(
        [str(apple2tc), str(binary), "--generation-local-validity",
         f"--run-data={overlap_path}", f"--code-at={code_at}",
         f"--semantic-inventory={report_path}"], capture_output=True)
    assert local_overlap.returncode == 0, local_overlap.stderr
    local_units = json.loads(report_path.read_text())["units"]
    assert not any(u["pc"] == 0x341 and u["blockPC"] == 0x340 for u in local_units)
    first = next(i for i in data["FirstInstructions"] if i[0] == 0x340)
    first[4] = True
    data["GenerationInstructionEvidence"] = {
        "version": 1, "generations": [{"generation": 0, "sites": [{
            "pc": 0x340, "firstBytes": first[1:4],
            "sameOpcodeDifferentOperands": {
                "executions": 1, "bytes": [first[1], 0x61, first[3]]}
        }]}]
    }
    recording.write_text(json.dumps(data))
    generated, obj, exe = fixture / "shadow-generated.c", fixture / "driver.o", fixture / "run"
    with generated.open("wb") as stream:
        subprocess.run([str(apple2tc), str(binary), "--generation-aware",
                        "--local-validity-shadow", f"--run-data={recording}",
                        f"--code-at={code_at}"], check=True, stdout=stream)
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{fixture}", "-c",
                    "local-validity-overlap-driver.c", "-o", str(obj)], check=True)
    build = apple2tc.parent.parent.parent
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    subprocess.run([str(exe)], check=True)

preloaded = read_case("preloaded", [0x11, 0x22], 0x60)
first = {entry[0]: entry[1:] for entry in preloaded["FirstInstructions"]}
assert first[0x400][:3] == [0xa9, 0x11, 0x60]
assert first[0x402][0] == 0x60
assert first[0x403][0] == 0x60
assert any(data[:4] == [0xae, 0x10, 0x02, 0x60]
           for _, data in segments_at(preloaded, 0x400))
binary = (tmp / "preloaded.b33").read_bytes()
start = int.from_bytes(binary[:2], "little")
initial_code = binary[4 + 0x400 - start:4 + 0x403 - start]
assert initial_code == bytes([0xa9, 0x11, 0x60])
assert initial_code == bytes(first[0x400][:3])
memory = bytearray(0x10000)
memory[start:start + len(binary[4:])] = binary[4:]
assert memory[0x400:0x403] == initial_code
for generation in preloaded["generations"]:
    for segment in generation["code"]:
        addr = segment["addr"]
        memory[addr:addr + len(segment["bytes"])] = bytes(segment["bytes"])
assert memory[0x400:0x404] == bytes([0xae, 0x10, 0x02, 0x60])

with open("../decoded/robotron/robotron.json") as f:
    robotron = json.load(f)
robotron_versions = segments_at(robotron, 0x4c6e)
assert [data for _, data in robotron_versions] == [[0x60], [0xa5, 0xca]]
valid = subprocess.run(
    [str(apple2tc), "../decoded/robotron/robotron2084.b33", "--simple-c",
     "--run-data=../decoded/robotron/robotron.json"],
    stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
assert valid.returncode == 0, valid.stderr

valid = subprocess.run(
    [str(apple2tc), str(tmp / "switch.b33"), "--simple-c",
     f"--run-data={tmp / 'switch.json'}"],
    stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
assert valid.returncode == 0, valid.stderr

regs = switch["generations"][0]["regs"]
bad_cases = {
    "missing-code": ([{"regs": regs}], "Invalid generation"),
    "missing-address": ([{"regs": regs, "code": [{"bytes": [0xea]}]}],
                        "Invalid generation code segment"),
    "missing-bytes": ([{"regs": regs, "code": [{"addr": 0x900}]}],
                      "Invalid generation code segment"),
    "address-out-of-range": (
        [{"regs": regs, "code": [{"addr": 0x10000, "bytes": [0xea]}]}],
        "Invalid generation segment address"),
    "segment-crosses-address-space": (
        [{"regs": regs, "code": [{"addr": 0xffff, "bytes": [0xea, 0x60]}]}],
        "Generation segment exceeds address space"),
    "overlapping-segments": (
        [{"regs": regs, "code": [{"addr": 0x900, "bytes": [0xea, 0xea]},
                                 {"addr": 0x901, "bytes": [0x60]}]}],
        "Overlapping generation code segments"),
    "duplicate-segment": (
        [{"regs": regs, "code": [{"addr": 0x900, "bytes": [0xea]},
                                 {"addr": 0x900, "bytes": [0xea]}]}],
        "Overlapping generation code segments"),
    "invalid-byte": (
        [{"regs": regs, "code": [{"addr": 0x900, "bytes": [256]}]}],
        "Invalid generation segment byte"),
}
with tempfile.TemporaryDirectory(dir=tmp) as invalid_dir:
    invalid_dir = pathlib.Path(invalid_dir)
    for name, (generations, message) in bad_cases.items():
        recording = dict(switch)
        recording["generations"] = generations
        path = invalid_dir / f"{name}.json"
        path.write_text(json.dumps(recording))
        result = subprocess.run(
            [str(apple2tc), str(tmp / "switch.b33"), "--simple-c",
             f"--run-data={path}"],
            stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
        assert result.returncode != 0 and message in result.stderr, (name, result.stderr)

regs = dict(pc=0x300, a=0, x=0, y=0, status=0x20, sp=0xff)
states = {
    "BranchTargets": [0x402],
    "Branches": {"771": [0x402]},
    "FirstInstructions": [
        [0x300, 0x20, 0x00, 0x04, False],
        [0x303, 0x4c, 0x02, 0x04, False],
        [0x400, 0xa9, 0x11, 0x60, False],
        [0x402, 0x60, 0x00, 0x00, False],
    ],
    "generations": [
        {"regs": regs, "code": []},
        {"regs": regs, "code": [
            {"addr": 0x303, "bytes": [0x4c, 0x03, 0x04]},
            {"addr": 0x400, "bytes": [0xad, 0x10, 0x02, 0x60]},
        ]},
    ],
}
states_path = tmp / "states.json"
states_path.write_text(json.dumps(states))

ambiguous_regs = dict(pc=0x300, a=0, x=0, y=0, status=0x20, sp=0xff)
ambiguous_recording = {
    "BranchTargets": [],
    "Branches": {},
    "FirstInstructions": [
        [0x300, 0xa9, 0x00, 0x00, True],
        [0x302, 0x60, 0x00, 0x00, False],
        [0x400, 0x60, 0x00, 0x00, False],
        [0x500, 0x60, 0x00, 0x00, False],
    ],
    "generations": [
        {"regs": ambiguous_regs, "code": []},
        {"regs": ambiguous_regs, "code": [
            {"addr": 0x300, "bytes": [0x4c, 0x00, 0x04]},
        ]},
        {"regs": ambiguous_regs, "code": [
            {"addr": 0x300, "bytes": [0x4c, 0x00, 0x05]},
        ]},
    ],
}
(tmp / "ambiguous.json").write_text(json.dumps(ambiguous_recording))

independent_regs = dict(pc=0x300, a=0, x=0, y=0, status=0x20, sp=0xff)
independent_recording = {
    "BranchTargets": [0x380, 0x400, 0x500],
    "Branches": {},
    "FirstInstructions": [
        [0x300, 0x20, 0x00, 0x04, False],
        [0x303, 0x20, 0x00, 0x05, False],
        [0x306, 0x4c, 0x80, 0x03, False],
        [0x380, 0x4c, 0x80, 0x03, False],
        [0x400, 0x4c, 0x00, 0x04, False],
        [0x500, 0x4c, 0x00, 0x05, False],
    ],
    "generations": [
        {"regs": independent_regs, "code": []},
        {"regs": independent_regs, "code": [
            {"addr": 0x400, "bytes": [0xa9, 0x11, 0x4c, 0x80, 0x03]},
        ]},
        {"regs": independent_regs, "code": [
            {"addr": 0x400, "bytes": [0x4c, 0x00, 0x04]},
            {"addr": 0x500, "bytes": [0xa9, 0x22, 0x4c, 0x80, 0x03]},
        ]},
    ],
}
independent_path = tmp / "independent.json"
independent_path.write_text(json.dumps(independent_recording))
independent_generated_path = tmp / "generation-switch-independent-generated.c"
with independent_generated_path.open("w") as stream:
    independent_result = subprocess.run(
        [str(apple2tc), str(tmp / "independent.b33"), "--generation-aware",
         f"--run-data={independent_path}"],
        stdout=stream, stderr=subprocess.PIPE, text=True)
assert independent_result.returncode == 0, independent_result.stderr
site_composition_regs = dict(pc=0x300, a=0, x=0, y=0, status=0x20, sp=0xff)
site_composition_recording = {
    "BranchTargets": [0x380, 0x400],
    "Branches": {},
    "FirstInstructions": [
        [0x300, 0x20, 0x00, 0x04, False],
        [0x303, 0x4c, 0x80, 0x03, False],
        [0x380, 0x4c, 0x80, 0x03, False],
        [0x400, 0xa9, 0x11, 0x00, False],
        [0x402, 0x8d, 0x00, 0x02, False],
        [0x405, 0xa9, 0x22, 0x00, False],
        [0x407, 0x8d, 0x01, 0x02, False],
        [0x40a, 0x60, 0x00, 0x00, False],
    ],
    "generations": [
        {"regs": site_composition_regs, "code": []},
        {"regs": site_composition_regs, "code": [
            {"addr": 0x400, "bytes": [0xa2]},
        ]},
        {"regs": site_composition_regs, "code": [
            {"addr": 0x405, "bytes": [0xa2]},
        ]},
    ],
}
site_composition_path = tmp / "site-composition.json"
site_composition_path.write_text(json.dumps(site_composition_recording))
site_composition_generated_path = tmp / "generation-site-composition-generated.c"
with site_composition_generated_path.open("w") as stream:
    site_composition_result = subprocess.run(
        [str(apple2tc), str(tmp / "site-composition.b33"), "--generation-aware",
         f"--run-data={site_composition_path}"],
        stdout=stream, stderr=subprocess.PIPE, text=True)
assert site_composition_result.returncode == 0, site_composition_result.stderr
with tempfile.TemporaryDirectory(dir=tmp) as report_dir:
    report_path = pathlib.Path(report_dir) / "inventory.json"
    result = subprocess.run(
        [str(apple2tc), str(tmp / "site-composition.b33"), "--generation-aware",
         f"--run-data={site_composition_path}", f"--semantic-inventory={report_path}"],
        capture_output=True)
    assert result.returncode == 0, result.stderr
    assert result.stdout == site_composition_generated_path.read_bytes()
    report = json.loads(report_path.read_text())
    changed = {item["pc"]: set(item["values"]) for item in report["changedOpcodes"]}
    assert changed[0x400] == changed[0x405] == {0xa9, 0xa2}
    entry = next(e for e in report["candidates"][0]["entries"] if e["pc"] == 0x400)
    reference_insts = {i["pc"]: i for i in entry["referenceInstructions"]}
    for pc in (0x400, 0x405):
        assert reference_insts[pc]["dynamicOperand"]
        assert {v["opcode"] for v in reference_insts[pc]["siteVariants"]} == {0xa9, 0xa2}
    same_value_recording = json.loads(json.dumps(site_composition_recording))
    for generation in same_value_recording["generations"][1:]:
        generation["code"][0]["bytes"] = [0xa9]
    same_value_path = pathlib.Path(report_dir) / "same-value.json"
    same_value_path.write_text(json.dumps(same_value_recording))
    result = subprocess.run(
        [str(apple2tc), str(tmp / "site-composition.b33"), "--generation-aware",
         f"--run-data={same_value_path}", f"--semantic-inventory={report_path}"],
        capture_output=True)
    assert result.returncode == 0, result.stderr
    changed = {item["pc"]: set(item["values"])
               for item in json.loads(report_path.read_text())["changedOpcodes"]}
    assert 0x400 not in changed and 0x405 not in changed
    initial_recording = json.loads(json.dumps(site_composition_recording))
    next(i for i in initial_recording["FirstInstructions"] if i[0] == 0x400)[1] = 0xa2
    initial_recording["generations"] = [{
        "regs": site_composition_regs, "code": [{"addr": 0x400, "bytes": [0xa2]}]
    }]
    initial_path = pathlib.Path(report_dir) / "initial.json"
    initial_path.write_text(json.dumps(initial_recording))
    result = subprocess.run(
        [str(apple2tc), str(tmp / "site-composition.b33"), "--generation-aware",
         f"--run-data={initial_path}", f"--semantic-inventory={report_path}"],
        capture_output=True)
    assert result.returncode == 0, result.stderr
    changed = {item["pc"]: set(item["values"])
               for item in json.loads(report_path.read_text())["changedOpcodes"]}
    assert changed[0x400] == {0xa9, 0xa2}
    dynamic_recording = json.loads(json.dumps(site_composition_recording))
    next(i for i in dynamic_recording["FirstInstructions"] if i[0] == 0x400)[4] = True
    dynamic_recording["GenerationInstructionEvidence"] = {
        "version": 1, "generations": [{"generation": 0, "sites": [{
            "pc": 0x400, "firstBytes": [0xa9, 0x11, 0],
            "sameOpcodeDifferentOperands": {"executions": 1, "bytes": [0xa9, 0x33, 0]},
            "differentOpcode": {"executions": 1, "bytes": [0xa0, 0x11, 0]}
        }]}]
    }
    dynamic_path = pathlib.Path(report_dir) / "dynamic.json"
    dynamic_path.write_text(json.dumps(dynamic_recording))
    command = [str(apple2tc), str(tmp / "site-composition.b33"), "--generation-aware",
               f"--run-data={dynamic_path}"]
    baseline = subprocess.run(command, capture_output=True)
    result = subprocess.run(command + [f"--semantic-inventory={report_path}"],
                            capture_output=True)
    assert baseline.returncode == result.returncode == 0, result.stderr
    assert baseline.stdout == result.stdout
    variant_recording = json.loads(json.dumps(dynamic_recording))
    variant_recording["ExecutedInstructionVariants"] = {
        "version": 1,
        "generations": [
            {"generation": 0, "sites": [{
                "pc": 0x400, "mapping": "main-ram", "variants": [{
                    "bytes": [0xa9, 0x33], "executions": 2, "instructionIndex": 3,
                    "cycles": 14,
                    "regs": {"pc": 0x400, "a": 0, "x": 0, "y": 0,
                             "status": 0x20, "sp": 0xff},
                    "branchTargets": []
                }]
            }]},
            {"generation": 1, "sites": []},
            {"generation": 2, "sites": []}
        ]
    }
    variant_path = pathlib.Path(report_dir) / "executed-variants.json"
    variant_path.write_text(json.dumps(variant_recording))
    variant_command = [str(apple2tc), str(tmp / "site-composition.b33"),
                       "--generation-aware", f"--run-data={variant_path}"]
    variant_result = subprocess.run(variant_command, capture_output=True)
    assert variant_result.returncode == 0, variant_result.stderr
    assert variant_result.stdout == baseline.stdout
    for malformed in (("version", 2), ("bytes", [0xa9]), ("duplicate", None)):
        bad_variant_recording = json.loads(json.dumps(variant_recording))
        if malformed[0] == "version":
            bad_variant_recording["ExecutedInstructionVariants"]["version"] = malformed[1]
        elif malformed[0] == "bytes":
            bad_variant_recording["ExecutedInstructionVariants"]["generations"][0][
                "sites"][0]["variants"][0]["bytes"] = malformed[1]
        else:
            variants = bad_variant_recording["ExecutedInstructionVariants"]["generations"][0][
                "sites"][0]["variants"]
            variants.append(json.loads(json.dumps(variants[0])))
        variant_path.write_text(json.dumps(bad_variant_recording))
        bad_variant_result = subprocess.run(variant_command, capture_output=True)
        assert bad_variant_result.returncode != 0
        assert b"Invalid ExecutedInstructionVariants" in bad_variant_result.stderr
    report = json.loads(report_path.read_text())
    changed = {item["pc"]: set(item["values"]) for item in report["changedOpcodes"]}
    assert changed[0x400] == {0xa0, 0xa2, 0xa9}
    entry = next(e for e in report["candidates"][0]["entries"] if e["pc"] == 0x400)
    operand = next(o for o in entry["operands"] if o["pc"] == 0x400)
    assert operand["kind"] == "dynamic"
    assert not any(d["address"] == 0x401 for d in entry["staticDependencies"])
    dynamic_recording["GenerationInstructionEvidence"]["generations"][0]["sites"][0][
        "sameOpcodeDifferentOperands"]["bytes"][0] = 0xa2
    dynamic_path.write_text(json.dumps(dynamic_recording))
    bad = subprocess.run(command + [f"--semantic-inventory={report_path}"],
                         capture_output=True)
    assert bad.returncode != 0 and b"Invalid GenerationInstructionEvidence" in bad.stderr
site_control_flow_recording = {
    "BranchTargets": [0x303, 0x380, 0x400],
    "Branches": {},
    "FirstInstructions": [
        [0x300, 0xa9, 0x44, 0x00, False],
        [0x302, 0x20, 0x00, 0x04, False],
        [0x305, 0x4c, 0x80, 0x03, False],
        [0x380, 0x4c, 0x80, 0x03, False],
        [0x400, 0x9d, 0x00, 0x02, False],
        [0x403, 0xa9, 0x11, 0x00, False],
        [0x405, 0x8d, 0x01, 0x02, False],
        [0x408, 0x60, 0x00, 0x00, False],
    ],
    "generations": [
        {"regs": site_composition_regs, "code": []},
        {"regs": site_composition_regs, "code": [
            {"addr": 0x400, "bytes": [0x60]},
        ]},
    ],
}
site_control_flow_path = tmp / "site-control-flow.json"
site_control_flow_path.write_text(json.dumps(site_control_flow_recording))
site_control_flow_generated_path = tmp / "generation-site-control-flow-generated.c"
with site_control_flow_generated_path.open("w") as stream:
    site_control_flow_result = subprocess.run(
        [str(apple2tc), str(tmp / "site-control-flow.b33"), "--generation-aware",
         f"--run-data={site_control_flow_path}"],
        stdout=stream, stderr=subprocess.PIPE, text=True)
assert site_control_flow_result.returncode == 0, site_control_flow_result.stderr
with tempfile.TemporaryDirectory(dir=tmp) as report_dir:
    report_path = pathlib.Path(report_dir) / "inventory.json"
    result = subprocess.run(
        [str(apple2tc), str(tmp / "site-control-flow.b33"), "--generation-aware",
         f"--run-data={site_control_flow_path}", f"--semantic-inventory={report_path}"],
        capture_output=True)
    assert result.returncode == 0, result.stderr
    assert result.stdout == site_control_flow_generated_path.read_bytes()
    report = json.loads(report_path.read_text())
    selection = next(e["selectionKey"] for e in report["entryOpcodes"] if e["pc"] == 0x400)
    assert selection["status"] == "found" and selection["addresses"] == [0x400]
    assert all(v["knownAndUnknownDependencies"] >= 1 for v in selection["validationSizes"])

def disassemble_state(index, data_path=states_path):
    output = tmp / f"state{index}.asm"
    with output.open("w") as stream:
        result = subprocess.run(
            [str(apple2tc), str(tmp / "states.b33"), "--asm",
             f"--run-data={data_path}", f"--generation-state={index}"],
            stdout=stream, stderr=subprocess.PIPE, text=True)
    return result, output.read_text()

state0_result, state0 = disassemble_state(0)
state1_result, state1 = disassemble_state(1)
assert state0_result.returncode == 0, state0_result.stderr
assert state1_result.returncode == 0, state1_result.stderr

switch_state0_path = tmp / "switch-state0.asm"
with switch_state0_path.open("w") as stream:
    switch_state0_result = subprocess.run(
        [str(apple2tc), str(tmp / "switch.b33"), "--asm",
         f"--run-data={tmp / 'switch.json'}", "--generation-state=0"],
        stdout=stream, stderr=subprocess.PIPE, text=True)
switch_state0 = switch_state0_path.read_text()
assert switch_state0_result.returncode == 0, switch_state0_result.stderr
expect_instruction(switch_state0, 0x900, "LDA", "#$11")

expect_instruction(state0, 0x300, "JSR", "L_0400")
expect_instruction(state0, 0x303, "JMP", "L_0402")
expect_instruction(state0, 0x400, "LDA", "#$11")
expect_instruction(state0, 0x402, "RTS")
expect_instruction(state1, 0x300, "JSR", "L_0400")
expect_instruction(state1, 0x303, "JMP", "L_0403")
expect_instruction(state1, 0x400, "LDA", "M_0210")
expect_instruction(state1, 0x403, "RTS")
assert not has_instruction(state1, 0x402, "RTS"), [
    line for line in state1.splitlines() if line.startswith("/*0402*/")]

boundary_binary = tmp / "partial-instruction.b33"
boundary_binary.write_bytes(bytes([0x00, 0x03, 0x01, 0x00, 0x00]))
boundary_recording = {
    "BranchTargets": [],
    "Branches": {},
    "FirstInstructions": [[0x300, 0xa9, 0x11, 0x00, False]],
    "generations": [
        {"regs": regs, "code": []},
        {"regs": regs, "code": [{"addr": 0x300, "bytes": [0xa9, 0x11]}]},
    ],
}
boundary_recording_path = tmp / "partial-instruction.json"
boundary_recording_path.write_text(json.dumps(boundary_recording))

def disassemble_boundary_state(index):
    return subprocess.run(
        [str(apple2tc), str(boundary_binary), "--asm",
         f"--run-data={boundary_recording_path}", f"--generation-state={index}"],
        stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

boundary_state0 = disassemble_boundary_state(0)
boundary_state1 = disassemble_boundary_state(1)
assert boundary_state0.returncode == 0, boundary_state0.stderr
assert boundary_state1.returncode == 0, boundary_state1.stderr
expect_instruction(boundary_state0.stdout, 0x300, "BRK")
expect_instruction(boundary_state1.stdout, 0x300, "LDA", "#$11")

rom_regs = dict(pc=0x300, a=0, x=0, y=0, status=0x20, sp=0xff)
rom_call_binary = tmp / "rom-call.b33"
rom_call_binary.write_bytes(bytes([0x00, 0x03, 0x03, 0x00, 0x4c, 0x93, 0xd3]))
rom_call_recording = {
    "BranchTargets": [0xd393],
    "Branches": {"768": [0xd393]},
    "FirstInstructions": [[0x300, 0x4c, 0x93, 0xd3, False]],
    "generations": [{"regs": rom_regs, "code": []}],
}
rom_call_path = tmp / "rom-call.json"
rom_call_path.write_text(json.dumps(rom_call_recording))
rom_call_output_path = tmp / "rom-call-generated.c"
with rom_call_output_path.open("w") as stream:
    rom_call_result = subprocess.run(
        [str(apple2tc), str(rom_call_binary), "--generation-aware",
         f"--run-data={rom_call_path}"],
        stdout=stream, stderr=subprocess.PIPE, text=True)
assert rom_call_result.returncode == 0, rom_call_result.stderr
assert "case 0xd393:" in rom_call_output_path.read_text()

indirect_branch_binary = tmp / "indirect-branch.b33"
indirect_branch_binary.write_bytes(
    bytes([0x00, 0x03, 0x06, 0x00, 0x6c, 0x04, 0x03, 0xea, 0x00, 0x04]))
indirect_branch_recording = {
    "BranchTargets": [0x400],
    "Branches": {"768": [0x400]},
    "FirstInstructions": [
        [0x300, 0x6c, 0x04, 0x03, False],
        [0x400, 0x60, 0x00, 0x00, False],
    ],
    "generations": [{"regs": rom_regs, "code": []}],
}
indirect_branch_path = tmp / "indirect-branch.json"
indirect_branch_path.write_text(json.dumps(indirect_branch_recording))
indirect_branch_result = subprocess.run(
    [str(apple2tc), str(indirect_branch_binary), "--generation-aware",
     f"--run-data={indirect_branch_path}"],
    stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
assert indirect_branch_result.returncode == 0, indirect_branch_result.stderr
assert "case 0x0400:" in indirect_branch_result.stdout

disk2_rom_binary = tmp / "disk2-rom.b33"
disk2_rom_binary.write_bytes(bytes([0x00, 0x03, 0x03, 0x00, 0x4c, 0x00, 0xc6]))
disk2_rom_recording = {
    "BranchTargets": [0xc600],
    "Branches": {"768": [0xc600]},
    "FirstInstructions": [[0x300, 0x4c, 0x00, 0xc6, False]],
    "generations": [{"regs": rom_regs, "code": []}],
}
disk2_rom_path = tmp / "disk2-rom.json"
disk2_rom_path.write_text(json.dumps(disk2_rom_recording))
disk2_rom_result = subprocess.run(
    [str(apple2tc), str(disk2_rom_binary), "--generation-aware",
     f"--run-data={disk2_rom_path}"],
    stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
assert disk2_rom_result.returncode == 0, disk2_rom_result.stderr
assert "case 0xc600:" in disk2_rom_result.stdout

peripheral_rom_binary = tmp / "peripheral-rom.b33"
peripheral_rom_binary.write_bytes(bytes([0x00, 0x03, 0x03, 0x00, 0x4c, 0x00, 0xc1]))
peripheral_rom_recording = {
    "BranchTargets": [0xc100],
    "Branches": {"768": [0xc100]},
    "FirstInstructions": [
        [0x300, 0x4c, 0x00, 0xc1, False],
        [0xc100, 0x60, 0x00, 0x00, False],
    ],
    "generations": [{"regs": rom_regs, "code": []}],
}
peripheral_rom_path = tmp / "peripheral-rom.json"
peripheral_rom_path.write_text(json.dumps(peripheral_rom_recording))
peripheral_rom_result = subprocess.run(
    [str(apple2tc), str(peripheral_rom_binary), "--generation-aware",
     f"--run-data={peripheral_rom_path}"],
    stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
assert peripheral_rom_result.returncode == 0, peripheral_rom_result.stderr
assert "case 0xc100:" in peripheral_rom_result.stdout

io_code_binary = tmp / "io-code.b33"
io_code_binary.write_bytes(bytes([0x00, 0x03, 0x03, 0x00, 0x4c, 0x00, 0xc0]))
io_code_recording = {
    "BranchTargets": [0xc000],
    "Branches": {"768": [0xc000]},
    "FirstInstructions": [[0x300, 0x4c, 0x00, 0xc0, False]],
    "generations": [{"regs": rom_regs, "code": []}],
}
io_code_path = tmp / "io-code.json"
io_code_path.write_text(json.dumps(io_code_recording))
unsupported_io_code = subprocess.run(
    [str(apple2tc), str(io_code_binary), "--generation-aware",
     f"--run-data={io_code_path}"],
    stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
assert unsupported_io_code.returncode != 0 and \
    "does not support executable code in I/O at $C000" in unsupported_io_code.stderr, \
    unsupported_io_code.stderr

unavailable, _ = disassemble_state(2)
assert (unavailable.returncode != 0 and
        "--generation-state 2 is unavailable" in unavailable.stderr), \
    (unavailable.returncode, unavailable.stderr)

incomplete = dict(states)
del incomplete["FirstInstructions"]
incomplete_path = tmp / "state-error.json"
incomplete_path.write_text(json.dumps(incomplete))
missing_observations, _ = disassemble_state(0, incomplete_path)
assert missing_observations.returncode != 0 and \
    "requires non-empty FirstInstructions" in missing_observations.stderr

ambiguous = dict(states)
ambiguous["FirstInstructions"] = states["FirstInstructions"] + [
    [0x500, 0xad, 0x34, 0x12, False],
    [0x501, 0xea, 0x00, 0x00, False],
]
incomplete_path.write_text(json.dumps(ambiguous))
conflicting_observations, _ = disassemble_state(0, incomplete_path)
assert conflicting_observations.returncode != 0 and \
    "--generation-state 0 has conflicting first-observed bytes at $0501" in \
    conflicting_observations.stderr

upper_memory = dict(states)
upper_memory["generations"] = [dict(generation) for generation in states["generations"]]
upper_memory["generations"][1]["code"] = [
    {"addr": 0xd000, "bytes": [0xea]},
]
incomplete_path.write_text(json.dumps(upper_memory))
unsupported_upper_memory, _ = disassemble_state(1, incomplete_path)
assert unsupported_upper_memory.returncode != 0 and \
    "does not support writes to $C100-$FFFF (segment at $D000)" in \
    unsupported_upper_memory.stderr

print("Generation interpreter and recording checks passed")
PY

python3 - "$tmp" "$build/tools/apple2tc/apple2tc" <<'PY'
import json
import pathlib
import re
import subprocess
import sys
import tempfile

tmp = pathlib.Path(sys.argv[1])
apple2tc = pathlib.Path(sys.argv[2])
build = apple2tc.parent.parent.parent
with tempfile.TemporaryDirectory(dir=tmp) as directory:
    work = pathlib.Path(directory)
    image = bytearray([0xea] * 0x108)
    image[0:3] = bytes([0x4c, 0x00, 0x04])
    image[0x40:0x48] = bytes([0xa9, 0xa2, 0x8d, 0x00, 0x04, 0x4c, 0x80, 0x03])
    image[0x80:0x83] = bytes([0x4c, 0x80, 0x03])
    image[0x100:0x108] = bytes([0xa9, 0x11, 0x8d, 0x00, 0x02, 0x4c, 0x80, 0x03])
    binary = work / "single.b33"
    binary.write_bytes(bytes([0x00, 0x03, 0x08, 0x01]) + image)
    pcs = [0x300, 0x340, 0x342, 0x345, 0x380, 0x400, 0x402, 0x405]
    instructions = [[pc, *image[pc - 0x300:pc - 0x300 + 3], False] for pc in pcs]
    recording = {
        "Disk2Mounted": False,
        "BranchTargets": [0x340, 0x380, 0x400],
        "Branches": {},
        "FirstInstructions": instructions,
        "generations": [{"regs": dict(pc=0x300, a=0, x=0, y=0, status=0x20, sp=0xff),
                         "code": []}],
        "GenerationInstructionEvidence": {"version": 1, "generations": [{
            "generation": 0, "sites": [{"pc": 0x400, "firstBytes": [0xa9, 0x11, 0x8d],
                "differentOpcode": {"executions": 1, "bytes": [0xa2, 0x11, 0x8d]}}]}]},
    }
    record_path = work / "single.json"
    record_path.write_text(json.dumps(recording))
    code_at = work / "code-at.txt"
    code_at.write_text("$0300 $0340\n")
    command = [str(apple2tc), str(binary), "--generation-local-validity",
               f"--run-data={record_path}", f"--code-at={code_at}"]
    result = subprocess.run(command, capture_output=True)
    assert result.returncode == 0, result.stderr
    source = result.stdout.decode()
    tracked = re.search(r"case 0x0400:.*?(?=\n    case 0x|\n    default:)", source, re.DOTALL)
    untracked = re.search(r"case 0x0340:.*?(?=\n    case 0x|\n    default:)", source, re.DOTALL)
    assert tracked and "a2_local_resolve(" in tracked.group()
    assert "switch (" not in tracked.group() and "Unsupported local generation" not in tracked.group()
    assert tracked.group().count("CYCLES(") == 1
    assert all(f"${pc} {inst}" in tracked.group()
               for pc, inst in (("0400", "LDA"), ("0402", "STA"), ("0405", "JMP")))
    assert untracked and "a2_local_resolve(" not in untracked.group()
    assert untracked.group().count("CYCLES(") == 1
    assert all(f"${pc} {inst}" in untracked.group()
               for pc, inst in (("0340", "LDA"), ("0342", "STA"), ("0345", "JMP")))
    assert "switch (" not in untracked.group()
    for case in (tracked.group(), untracked.group()):
        assert "generation_match" not in case and "s_active_generation" not in case
        assert "peek(" not in case and "ram_peek(" not in case
    (work / "generation-local-single-generated.c").write_bytes(result.stdout)
    obj, exe = work / "driver.o", work / "run"
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{work}", "-c",
                    "generation-local-single-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    subprocess.run([str(exe)], check=True)
    for mode in ("opcode", "operand", "store"):
        execution = subprocess.run([str(exe), mode], capture_output=True, text=True)
        assert execution.returncode != 0 and "Invalid local code at $0400" in execution.stderr
        match = re.search(r"result=00 cycles=(\d+) expected=(\d+)", execution.stdout)
        assert match and match.group(1) == match.group(2), (mode, execution.stdout)

    snapshot = work / "interpreter.ram"
    interpreter = subprocess.run(
        [str(build / "tools/a2run/a2run"), str(binary), "--frames=150",
         "--snapshot-at=0380", f"--snapshot-out={snapshot}"], capture_output=True)
    assert interpreter.returncode == 0, interpreter.stderr
    assert snapshot.read_bytes()[0x200] == 0x11

    dynamic_recording = json.loads(json.dumps(recording))
    next(inst for inst in dynamic_recording["FirstInstructions"] if inst[0] == 0x402)[4] = True
    dynamic_path = work / "dynamic.json"
    dynamic_path.write_text(json.dumps(dynamic_recording))
    dynamic = subprocess.run(command[:-2] + [f"--run-data={dynamic_path}", f"--code-at={code_at}"],
                             capture_output=True)
    assert dynamic.returncode == 0, dynamic.stderr
    dynamic_case = re.search(r"case 0x0400:.*?(?=\n    case 0x|\n    default:)",
                             dynamic.stdout.decode(), re.DOTALL)
    assert dynamic_case and "Unsupported local generation" in dynamic_case.group()

    overlap_image = bytearray(image)
    overlap_image[0x103:0x105] = bytes([0x05, 0x04])
    overlap_binary = work / "same-block.b33"
    overlap_binary.write_bytes(bytes([0x00, 0x03, 0x08, 0x01]) + overlap_image)
    overlap_recording = json.loads(json.dumps(recording))
    next(inst for inst in overlap_recording["FirstInstructions"] if inst[0] == 0x402)[1:4] = \
        [0x8d, 0x05, 0x04]
    overlap_path = work / "same-block.json"
    overlap_path.write_text(json.dumps(overlap_recording))
    overlap = subprocess.run([str(apple2tc), str(overlap_binary), "--generation-local-validity",
                              f"--run-data={overlap_path}", f"--code-at={code_at}"],
                             capture_output=True)
    assert overlap.returncode == 0, overlap.stderr
    overlap_case = re.search(r"case 0x0400:.*?(?=\n    case 0x|\n    default:)",
                             overlap.stdout.decode(), re.DOTALL)
    assert overlap_case and "Unsupported local generation" in overlap_case.group()
print("Single-body local validity caches, rejects invalid code, and restores")
PY

python3 - "$tmp" "$build/tools/apple2tc/apple2tc" <<'PY'
import json
import pathlib
import re
import subprocess
import sys
import tempfile

tmp = pathlib.Path(sys.argv[1])
apple2tc = pathlib.Path(sys.argv[2])
build = apple2tc.parent.parent.parent
with tempfile.TemporaryDirectory(dir=tmp) as directory:
    work = pathlib.Path(directory)
    generated = subprocess.run(
        [str(apple2tc), str(tmp / "switch.b33"), "--generation-local-validity",
         f"--run-data={tmp / 'switch.json'}"], capture_output=True)
    assert generated.returncode == 0, generated.stderr
    source = generated.stdout.decode()
    body = source.split("case 0x0900:", 1)[1].split("    default:", 1)[0]
    assert "switch (match.body)" in body and "$0900 LDA" in body and "$0900 LDX" in body
    assert body.count("CYCLES(") == 2 and body.count("$0902 RTS") == 2
    assert "generation_match" not in source and "s_active_generation" not in source
    (work / "generation-switch-generated.c").write_bytes(generated.stdout)
    obj, exe = work / "driver.o", work / "run"
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{work}", "-c",
                    "generation-local-two-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    subprocess.run([str(exe)], check=True)
    for mode in ("opcode", "suffix", "unknown", "ambiguous"):
        execution = subprocess.run([str(exe), mode], capture_output=True, text=True)
        assert execution.returncode != 0 and "Invalid local code at $0900" in execution.stderr
        match = re.search(r"a=55 x=66 cycles=(\d+) expected=(\d+)", execution.stdout)
        assert match and match.group(1) == match.group(2), (mode, execution.stdout)

    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{work}", "-c",
                    "generation-switch-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    result = subprocess.run([str(exe)], capture_output=True, text=True)
    assert result.returncode == 0, result.stderr
    ram = (tmp / "switch.ram").read_bytes()
    expected = " ".join(f"${addr:04x}={ram[addr]:02x}" for addr in range(0x200, 0x203))
    assert result.stdout.strip() == expected

    costs = {}
    for pc_text, cycles_text in re.findall(
            r"CYCLES\(0x([0-9a-fA-F]+),\s*(\d+)\)", source):
        pc, cycles = int(pc_text, 16), int(cycles_text)
        assert pc not in costs or costs[pc] == cycles, (hex(pc), costs[pc], cycles)
        costs[pc] = cycles
    sites = ", ".join(f"${pc:04X}" for pc in sorted(costs) if pc != 0x380)
    probe = work / "timing.probe"
    probe.write_text('probe visit(site = pc) { printf("%04X\\n", site) }\n'
                     'probe finish() { stop }\n'
                     f"install visit at {sites}\ninstall finish at $0380\n")
    interpreter_ram, interpreter_probes = work / "interpreter.ram", work / "interpreter.probes"
    interpreter = subprocess.run(
        [str(build / "tools/a2run/a2run"), str(tmp / "switch.b33"), "--from-rom",
         "--frames=150", "--trace", f"--probe={probe}", f"--probe-out={interpreter_probes}",
         "--snapshot-at=0380", f"--snapshot-out={interpreter_ram}"],
        capture_output=True, text=True)
    assert interpreter.returncode == 0, interpreter.stderr
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{work}", "-c",
                    "generation-switch-yield-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)

    def events(trace):
        result = []
        for line in trace.splitlines():
            match = re.match(r"\s*(\d+)\s+([0-9A-F]{4}):", line)
            if match:
                cycles, pc = int(match.group(1)), int(match.group(2), 16)
                if pc in costs:
                    result.append((cycles, pc))
                if pc == 0x380:
                    break
        assert result and result[0][1] == 0x300 and result[-1][1] == 0x380, result
        return result

    def fields(path):
        return dict(line.split(maxsplit=1) for line in path.read_text().splitlines())

    interp_events = events(interpreter.stdout)
    expected_events = [(cycles - interp_events[0][0], pc) for cycles, pc in interp_events]
    interp_regs = fields(pathlib.Path(str(interpreter_ram) + ".regs"))
    for budget in (1, 1000):
        gen_ram, gen_probes = work / f"generated-{budget}.ram", work / f"generated-{budget}.probes"
        run = subprocess.run([str(exe), str(probe), str(gen_probes), str(gen_ram), str(budget)],
                             capture_output=True, text=True)
        assert run.returncode == 0, run.stderr
        gen_events = [(cycles - costs[pc], pc) for cycles, pc in events(run.stdout)]
        assert [(cycles - gen_events[0][0], pc) for cycles, pc in gen_events] == expected_events
        assert gen_probes.read_text() == interpreter_probes.read_text()
        for start, end in ((0x200, 0x203), (0x900, 0x903)):
            assert gen_ram.read_bytes()[start:end] == interpreter_ram.read_bytes()[start:end]
        gen_regs = fields(pathlib.Path(str(gen_ram) + ".regs"))
        for key in ("pc", "a", "x", "y", "sp", "status"):
            assert gen_regs[key] == interp_regs[key], (budget, key, gen_regs[key], interp_regs[key])
        offset = interp_events[0][0] - gen_events[0][0]
        assert int(gen_regs["cycles"]) - costs[0x380] + offset == int(interp_regs["cycles"])

    terminal = subprocess.run(
        [str(apple2tc), str(tmp / "site-control-flow.b33"), "--generation-local-validity",
         "--disk2-rom=absent", f"--run-data={tmp / 'site-control-flow.json'}"],
        capture_output=True)
    assert terminal.returncode == 0, terminal.stderr
    terminal_source = terminal.stdout.decode()
    terminal_case = terminal_source.split("case 0x0400:", 1)[1].split("    default:", 1)[0]
    assert "switch (match.body)" in terminal_case
    assert "$0400 RTS" in terminal_case and "$0400 STA" in terminal_case
    assert terminal_case.count("CYCLES(") == 2
    (work / "generation-site-control-flow-generated.c").write_bytes(terminal.stdout)
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{work}", "-c",
                    "generation-site-control-flow-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    subprocess.run([str(exe)], check=True)
    subprocess.run([str(exe), "patched"], check=True)

    incomplete_terminal = json.loads((tmp / "site-control-flow.json").read_text())
    incomplete_terminal["GenerationInstructionEvidence"] = {
        "version": 1, "generations": [{"generation": 0, "sites": [{
            "pc": 0x400, "firstBytes": [0x9d, 0x00, 0x02],
            "differentOpcode": {"executions": 1, "bytes": [0xa9, 0x00, 0x02]}
        }]}]
    }
    incomplete_path = work / "incomplete-terminal.json"
    incomplete_path.write_text(json.dumps(incomplete_terminal))
    incomplete = subprocess.run(
        [str(apple2tc), str(tmp / "site-control-flow.b33"), "--generation-local-validity",
         "--disk2-rom=absent", f"--run-data={incomplete_path}"], capture_output=True)
    assert incomplete.returncode == 0, incomplete.stderr
    assert re.search(r"case 0x0400:\s+fprintf\(stderr, \"Unsupported local generation",
                     incomplete.stdout.decode())

    (work / "generation-switch-generated.c").write_bytes(terminal.stdout)
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{work}", "-c",
                    "generation-switch-yield-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    probe = work / "terminal.probe"
    probe.write_text('probe visit(site = pc) { printf("%04X\\n", site) }\n'
                     'probe finish() { stop }\n'
                     'install visit at $0300, $0305, $0400\ninstall finish at $0380\n')
    for patched in (False, True):
        image = bytearray((tmp / "site-control-flow.b33").read_bytes())
        if patched:
            image[4 + 0x400 - 0x300] = 0x60
        terminal_binary = work / f"terminal-{patched}.b33"
        terminal_binary.write_bytes(image)
        interp_ram = work / f"terminal-{patched}-interpreter.ram"
        interp_probe = work / f"terminal-{patched}-interpreter.probes"
        interp = subprocess.run(
            [str(build / "tools/a2run/a2run"), str(terminal_binary), "--from-rom",
             "--frames=150", "--trace", f"--probe={probe}", f"--probe-out={interp_probe}",
             "--snapshot-at=0380", f"--snapshot-out={interp_ram}"],
            capture_output=True, text=True)
        assert interp.returncode == 0, interp.stderr
        costs = {int(pc, 16): int(cycles) for pc, cycles in
                 re.findall(r"CYCLES\(0x([0-9a-fA-F]+),\s*(\d+)\)", terminal_source)}
        alt = next(part for part in re.split(r"\n      case \d+:", terminal_case)
                   if ("$0400 RTS" if patched else "$0400 STA") in part)
        costs[0x400] = int(re.search(r"CYCLES\(0x0400,\s*(\d+)\)", alt).group(1))
        interp_events = events(interp.stdout)
        expected_events = [(cycles - interp_events[0][0], pc) for cycles, pc in interp_events]
        interp_regs = fields(pathlib.Path(str(interp_ram) + ".regs"))
        for budget in (1, 1000):
            gen_ram = work / f"terminal-{patched}-{budget}.ram"
            gen_probe = work / f"terminal-{patched}-{budget}.probes"
            run = subprocess.run(
                [str(exe), str(probe), str(gen_probe), str(gen_ram), str(budget),
                 interp_regs["y"], interp_regs["sp"], interp_regs["x"], str(int(patched))],
                capture_output=True, text=True)
            assert run.returncode == 0, run.stderr
            gen_events = [(cycles - costs[pc], pc) for cycles, pc in events(run.stdout)]
            assert [(cycles - gen_events[0][0], pc) for cycles, pc in gen_events] == expected_events
            assert gen_probe.read_text() == interp_probe.read_text()
            for key in ("pc", "a", "x", "y", "sp", "status"):
                gen_regs = fields(pathlib.Path(str(gen_ram) + ".regs"))
                assert gen_regs[key] == interp_regs[key], (patched, budget, key)
            offset = interp_events[0][0] - gen_events[0][0]
            assert int(gen_regs["cycles"]) - costs[0x380] + offset == int(interp_regs["cycles"])
            assert gen_ram.read_bytes()[0x400:0x409] == interp_ram.read_bytes()[0x400:0x409]
            if not patched:
                for address in (0x201, 0x200 + int(interp_regs["x"], 16)):
                    assert gen_ram.read_bytes()[address] == interp_ram.read_bytes()[address]

    image = bytearray([0xea] * 0x605)
    image[:9] = bytes([0x20, 0x00, 0x04, 0x20, 0x00, 0x09, 0x4c, 0x80, 0x03])
    image[0x80:0x83] = bytes([0x4c, 0x80, 0x03])
    image[0x100:0x105] = bytes([0xa9, 0x11, 0xa9, 0x22, 0x60])
    image[0x600:0x603] = bytes([0xa9, 0x33, 0x60])
    binary = work / "coupled.b33"
    binary.write_bytes(bytes([0x00, 0x03, 0x05, 0x06]) + image)
    pcs = [0x300, 0x303, 0x306, 0x380, 0x400, 0x402, 0x404, 0x900, 0x902]
    instructions = [[pc, *image[pc - 0x300:pc - 0x300 + 3], False] for pc in pcs]
    regs = dict(pc=0x300, a=0, x=0, y=0, status=0x20, sp=0xff)
    recording = {"Disk2Mounted": False, "BranchTargets": [0x380, 0x400, 0x900],
                 "Branches": {}, "FirstInstructions": instructions,
                 "generations": [{"regs": regs, "code": []},
                                 {"regs": regs, "code": [
                                     {"addr": 0x400, "bytes": [0xa6, 0x11, 0xa6, 0x22, 0x60]}]}]}
    record_path = work / "coupled.json"
    record_path.write_text(json.dumps(recording))
    command = [str(apple2tc), str(binary), "--generation-local-validity",
               f"--run-data={record_path}"]
    coupled = subprocess.run(command, capture_output=True)
    assert coupled.returncode == 0, coupled.stderr
    coupled_source = coupled.stdout.decode()
    coupled_case = coupled_source.split("case 0x0400:", 1)[1].split("    default:", 1)[0]
    assert "switch (match.body)" in coupled_case
    (work / "generation-local-coupled-generated.c").write_bytes(coupled.stdout)
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{work}", "-c",
                    "generation-local-coupled-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    subprocess.run([str(exe)], check=True)
    mixed = subprocess.run([str(exe), "mixed"], capture_output=True, text=True)
    assert mixed.returncode != 0 and "Invalid local code at $0400" in mixed.stderr
    assert "a=55 x=66" in mixed.stdout

    recording["generations"].append({"regs": regs, "code": [
        {"addr": 0x900, "bytes": [0xa2, 0x33, 0x60]}]})
    record_path.write_text(json.dumps(recording))
    independent = subprocess.run(command, capture_output=True)
    assert independent.returncode == 0, independent.stderr
    for pc in ("0400", "0900"):
        case = independent.stdout.decode().split(f"case 0x{pc}:", 1)[1]
        assert "switch (match.body)" in case.split("    default:", 1)[0], pc
    (work / "generation-local-independent-generated.c").write_bytes(independent.stdout)
    subprocess.run(["cc", "-std=c11", "-I../include", f"-I{work}", "-c",
                    "generation-local-independent-driver.c", "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj), str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm", "-o", str(exe)],
                   check=True)
    subprocess.run([str(exe)], check=True)
    mixed_image = bytearray(image)
    mixed_image[0x600] = 0xa2
    mixed_binary = work / "independent-mixed.b33"
    mixed_binary.write_bytes(bytes([0x00, 0x03, 0x05, 0x06]) + mixed_image)
    mixed_ram = work / "independent-mixed.ram"
    interpreter = subprocess.run(
        [str(build / "tools/a2run/a2run"), str(mixed_binary), "--from-rom", "--frames=150",
         "--trace", "--snapshot-at=0380", f"--snapshot-out={mixed_ram}"],
        capture_output=True, text=True)
    assert interpreter.returncode == 0, interpreter.stderr
    assert mixed_ram.exists(), (interpreter.stderr, interpreter.stdout[-3000:])
    interpreter_regs = fields(pathlib.Path(str(mixed_ram) + ".regs"))
    sequence = subprocess.run([str(exe), "sequence", interpreter_regs["sp"]],
                              capture_output=True, text=True)
    assert sequence.returncode == 0, sequence.stderr
    generated_regs = dict(field.split("=") for field in sequence.stdout.strip().split())
    for key in ("pc", "a", "x", "y", "sp", "status"):
        assert int(generated_regs[key], 16) == int(interpreter_regs[key], 16), (
            key, generated_regs[key], interpreter_regs[key])
    trace = [(int(cycles), int(pc, 16)) for cycles, pc in re.findall(
        r"^\s*(\d+)\s+([0-9A-F]{4}):", interpreter.stdout, re.MULTILINE)]
    start = next(cycles for cycles, pc in trace if pc == 0x300)
    end = next(cycles for cycles, pc in trace if pc == 0x380)
    assert int(generated_regs["cycles"]) == end - start
    for mode, pc in (("partial-a", "0400"), ("unknown-b", "0900")):
        execution = subprocess.run([str(exe), mode], capture_output=True, text=True)
        assert execution.returncode != 0 and f"Invalid local code at ${pc}" in execution.stderr
        match = re.search(r"a=55 x=66 cycles=(\d+) expected=(\d+)", execution.stdout)
        assert match and match.group(1) == match.group(2), (mode, execution.stdout)
print("Two-body local dispatch matches interpreter and rejects unknown results")
PY

python3 - "$tmp" "$build/tools/apple2tc/apple2tc" <<'PY'
import json
import pathlib
import subprocess
import sys

tmp = pathlib.Path(sys.argv[1])
apple2tc = pathlib.Path(sys.argv[2])
binary = tmp / "dynamic-operand.b33"
binary.write_bytes(bytes([
    0x00, 0x03, 0x0d, 0x00,
    0xa9, 0x10,
    0x8d, 0x0b, 0x03,
    0xa9, 0x00,
    0x8d, 0x0b, 0x03,
    0x4c, 0x00, 0x04,
]))
regs = dict(pc=0x300, a=0, x=0, y=0, status=0x20, sp=0xff)
recording = {
    "BranchTargets": [0x400],
    "Branches": {"778": [0x400]},
    "FirstInstructions": [
        [0x300, 0xa9, 0x10, 0x8d, False],
        [0x302, 0x8d, 0x0b, 0x03, False],
        [0x305, 0xa9, 0x00, 0x8d, False],
        [0x307, 0x8d, 0x0b, 0x03, False],
        [0x30a, 0x4c, 0x00, 0x04, False],
        [0x400, 0x4c, 0x00, 0x04, False],
    ],
    "generations": [{"regs": regs, "code": []}],
}
recording_path = tmp / "dynamic-operand.json"
recording_path.write_text(json.dumps(recording))
generated_path = tmp / "dynamic-operand-generated.c"
with generated_path.open("w") as stream:
    result = subprocess.run(
        [str(apple2tc), str(binary), "--generation-aware",
         f"--run-data={recording_path}"],
        stdout=stream, stderr=subprocess.PIPE, text=True)
assert result.returncode == 0, result.stderr
PY
cc -std=c11 -I../include -I"$tmp" -c generation-dynamic-operand-driver.c \
  -o "$tmp/dynamic-operand-driver.o"
c++ "$tmp/dynamic-operand-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/dynamic-operand-run"
"$tmp/dynamic-operand-run"
echo "Runtime-written JMP operands do not trigger generation matching"

cc -std=c11 -I../include -I"$tmp" -c generation-site-composition-driver.c \
  -o "$tmp/site-composition-driver.o"
c++ "$tmp/site-composition-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/site-composition-run"
if ! "$tmp/site-composition-run" >"$tmp/site-composition.out" 2>&1; then
  cat "$tmp/site-composition.out" >&2
  exit 1
fi
echo "Independent local opcode variants compose within one basic block"
for variant in operand opcode; do
  if "$tmp/site-composition-run" "$variant" >"$tmp/site-composition-invalid.out" 2>&1; then
    echo "Expected unsupported local $variant variant to fail closed" >&2
    exit 1
  fi
  grep -q 'Unknown generation instruction at \$0405' "$tmp/site-composition-invalid.out"
done
echo "Mismatched operands and unknown local opcodes fail closed"

cc -std=c11 -I../include -I"$tmp" -c generation-site-control-flow-driver.c \
  -o "$tmp/site-control-flow-driver.o"
c++ "$tmp/site-control-flow-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/site-control-flow-run"
"$tmp/site-control-flow-run"
"$tmp/site-control-flow-run" patched
echo "RTS/STA local variants preserve fall-through and return dispatch"

cc -std=c11 -I../include -I"$tmp" -c generation-switch-independent-driver.c \
  -o "$tmp/independent-driver.o"
c++ "$tmp/independent-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/independent-run"
"$tmp/independent-run" known-a
"$tmp/independent-run" known-b
"$tmp/independent-run" partial-unaffected
"$tmp/independent-run" unrecorded-composition
if "$tmp/independent-run" partial-affected >"$tmp/partial-affected.log" 2>&1; then
  echo "Expected a partially overlaid executable region to fail closed" >&2
  exit 1
fi
grep -q 'Unknown generation instruction at \$0400' "$tmp/partial-affected.log"

if [ "${2:-}" = "--reproduce" ]; then
  "$build/tools/apple2tc/apple2tc" "$tmp/switch.b33" --simple-c \
    --run-data="$tmp/switch.json" >"$tmp/generation-switch-generated.c" 2>"$tmp/generate.log"
  cc -std=c11 -I../include -I"$tmp" -c generation-switch-driver.c -o "$tmp/driver.o"
  c++ "$tmp/driver.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
    -pthread -lm -o "$tmp/generated-run"
  "$tmp/generated-run" >"$tmp/generated.out"
  python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
ram = (tmp / "switch.ram").read_bytes()
expected = " ".join(f"${addr:04x}={ram[addr]:02x}" for addr in range(0x200, 0x203))
actual = (tmp / "generated.out").read_text().strip()
print(f"Interpreter: {expected}\nGenerated:   {actual}")
if actual != expected:
    print("Default Simple C does not yet execute all recorded opcode versions")
PY
fi
"$build/tools/apple2tc/apple2tc" "$tmp/switch.b33" --generation-aware \
  --run-data="$tmp/switch.json" >"$tmp/generation-switch-generated.c" \
  2>"$tmp/generation-aware-generate.log"
python3 - "$tmp/switch.json" "$tmp/switch-duplicate.json" <<'PY'
import copy
import json
import pathlib
import sys

source, destination = map(pathlib.Path, sys.argv[1:])
recording = json.loads(source.read_text())
recording["generations"].append({
    "regs": copy.deepcopy(recording["generations"][-1]["regs"]),
    "code": [],
})
for key in ("GenerationInstructionEvidence", "ExecutedInstructionVariants"):
    extension = recording.get(key)
    if extension is not None:
        extension["generations"].append({
            "generation": len(extension["generations"]),
            "sites": [],
        })
destination.write_text(json.dumps(recording))
PY
"$build/tools/apple2tc/apple2tc" "$tmp/switch.b33" --generation-aware \
  --run-data="$tmp/switch-duplicate.json" >"$tmp/switch-duplicate-generated.c" \
  2>"$tmp/generation-aware-generate.log"
cmp "$tmp/generation-switch-generated.c" "$tmp/switch-duplicate-generated.c"
grep -Fq '/* $030C LDA */ s_a = update_nz(0x11);' "$tmp/generation-switch-generated.c"
grep -Fq '/* $0900 LDA */ s_a = update_nz(peek(0x0901));' \
  "$tmp/generation-switch-generated.c"
python3 - "$tmp/generation-switch-generated.c" <<'PY'
import pathlib
import re
import sys

generated = pathlib.Path(sys.argv[1]).read_text()

if "generation_validity_unit_t" in generated or "s_generation_validity_units" in generated:
    raise SystemExit("FAIL: unused generation validity unit table was emitted")

body_definitions = re.findall(
    r"^static void run_generation_block_(\d+)\(", generated, re.MULTILINE)
body_dispatches = re.findall(
    r"run_generation_block_(\d+)\(&branchTarget\);",
    generated,
    re.MULTILINE)
if (len(body_definitions) != len(set(body_definitions)) or
        set(body_dispatches) != set(body_definitions)):
    raise SystemExit("FAIL: generated block dispatch references missing or duplicate bodies")
if (generated.count("static void run_generation(bool *branchTargetRef)") != 1 or
        "static void run_generation_0(" in generated):
    raise SystemExit("FAIL: generated output does not use a single generation dispatcher")
if "if (s_active_generation >= " not in generated or \
        "Invalid generation state %u" not in generated:
    raise SystemExit("FAIL: single dispatcher does not reject invalid active generations")
if "s_generation_opcode_site_states" not in generated:
    raise SystemExit("FAIL: changing opcode sites were not factored into local state")

def block_cases(address):
    pattern = re.compile(
        rf"^    case 0x{address:04x}: // \[\$.*?"
        r"(?=^    case 0x[0-9a-fA-F]{4}:|^  \})",
        re.MULTILINE | re.DOTALL)
    return pattern.findall(generated)

cases = block_cases(0x0300)
if not cases or any(case.count("if (s_generation_dirty)") != 1 for case in cases):
    raise SystemExit("FAIL: ordinary block has checks between translated instructions")
selector_start = generated.index("static int generation_complete_match(void)")
selector_end = generated.index("static void run_generation(", selector_start)
selector_code = generated[selector_start:selector_end]
if "s_ram[" in selector_code or "generation_match(void)" in selector_code:
    raise SystemExit("FAIL: generation selector still scans simulated memory")
print("Generation-aware switch output: "
      f"{len(generated.encode())} bytes / {len(generated.splitlines())} lines, "
      f"{len(body_definitions)} shared block bodies / {len(body_dispatches)} dispatch cases, "
      f"{generated.count('if (s_generation_dirty')} dirty guards, "
      f"{generated.count('int selected = generation_match_at_pc(')} block selectors, "
      f"{generated.count('int complete = generation_complete_match();')} full-state counter checks, "
      f"{generated.count('// resume inside block')} resume cases")
PY
python3 - "$tmp/generation-switch-generated.c" "$tmp/generation-switch.probe" <<'PY'
import pathlib
import re
import sys

generated = pathlib.Path(sys.argv[1]).read_text()
sites = sorted(set(int(value, 16) for value in
                   re.findall(r"CYCLES\(0x([0-9a-fA-F]+),", generated)))
assert 0x0380 in sites, sites
sites.remove(0x0380)
site_list = ", ".join(f"${site:04X}" for site in sites)
pathlib.Path(sys.argv[2]).write_text(
    'probe visit(site = pc) { printf("%04X\\n", site) }\n'
    'probe finish() { stop }\n'
    f"install visit at {site_list}\n"
    "install finish at $0380\n")
PY
"$build/tools/a2run/a2run" "$tmp/switch.b33" --from-rom --frames=150 \
  --trace --probe="$tmp/generation-switch.probe" --probe-out="$tmp/interpreter.probes" \
  --snapshot-at=0380 --snapshot-out="$tmp/interpreter-snapshot.ram" \
  >"$tmp/interpreter.trace" 2>"$tmp/interpreter.log"
cc -std=c11 -DCHECK_GENERATION_VALIDITY -I../include -I"$tmp" \
  -c generation-switch-driver.c -o "$tmp/driver.o"
c++ "$tmp/driver.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
  -pthread -lm -o "$tmp/generated-run"
"$tmp/generated-run" >"$tmp/generated-aware.out"
cc -std=c11 -I../include -I"$tmp" -c generation-upper-write-driver.c \
  -o "$tmp/upper-write-driver.o"
c++ "$tmp/upper-write-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/upper-write-run"
"$tmp/upper-write-run" softswitch
"$tmp/upper-write-run" disk-rom
if "$tmp/upper-write-run" disk-conflict >"$tmp/disk-conflict.log" 2>&1; then
  echo "Expected mounted media to conflict with an absent recorded ROM" >&2
  exit 1
fi
grep -Fq 'Disk II media conflicts with the recorded absence of its ROM' \
  "$tmp/disk-conflict.log"
if "$tmp/upper-write-run" peripheral >"$tmp/upper-write-c100.log" 2>&1; then
  echo "Expected a generation-aware write to \$C100 to fail" >&2
  exit 1
fi
grep -Fq 'Generation-aware writes to $C100-$FFFF are unsupported' \
  "$tmp/upper-write-c100.log"
if "$tmp/upper-write-run" language-card >"$tmp/upper-write-d000.log" 2>&1; then
  echo "Expected a generation-aware write to \$D000 to fail" >&2
  exit 1
fi
grep -Fq 'Generation-aware writes to $C100-$FFFF are unsupported' \
  "$tmp/upper-write-d000.log"
python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
ram = (tmp / "switch.ram").read_bytes()
expected = " ".join(f"${addr:04x}={ram[addr]:02x}" for addr in range(0x200, 0x203))
actual = (tmp / "generated-aware.out").read_text().strip()
print(f"Interpreter: {expected}\nGeneration-aware: {actual}")
if actual != expected:
    raise SystemExit("FAIL: generation-aware code does not execute all recorded opcode versions")
PY
cc -std=c11 -I../include -I"$tmp" -c generation-switch-yield-driver.c \
  -o "$tmp/yield-driver.o"
c++ "$tmp/yield-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/yield-one-run"
"$tmp/yield-one-run" "$tmp/generation-switch.probe" "$tmp/yield-one.probes" \
  "$tmp/yield-one.ram" 1 >"$tmp/yield-one.trace"
c++ "$tmp/yield-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/yield-bulk-run"
"$tmp/yield-bulk-run" "$tmp/generation-switch.probe" "$tmp/yield-bulk.probes" \
  "$tmp/yield-bulk.ram" 1000 >"$tmp/yield-bulk.trace"
python3 - "$tmp" <<'PY'
import pathlib
import re
import sys

tmp = pathlib.Path(sys.argv[1])

def block_events(trace, block_pcs):
    events = []
    for line in trace.splitlines():
        match = re.match(r"\s*(\d+)\s+([0-9A-F]{4}):", line)
        if not match:
            continue
        cycles, pc = int(match.group(1)), int(match.group(2), 16)
        if pc in block_pcs:
            events.append((cycles, pc))
        if pc == 0x0380:
            break
    assert events and events[-1][1] == 0x0380, events
    return events

def probe_prefix(path):
    lines = path.read_text().splitlines()
    if "0380" in lines:
        lines = lines[:lines.index("0380") + 1]
    return lines

generated = (tmp / "generation-switch-generated.c").read_text()
cycle_costs = {}
for pc_text, cycles_text in re.findall(
        r"CYCLES\(0x([0-9a-fA-F]+),\s*(\d+)\)", generated):
    pc, cycles = int(pc_text, 16), int(cycles_text)
    if pc in cycle_costs and cycle_costs[pc] != cycles:
        raise SystemExit(f"FAIL: block ${pc:04X} has state-dependent cycle costs")
    cycle_costs[pc] = cycles
block_pcs = set(cycle_costs)
interpreter_events = block_events((tmp / "interpreter.trace").read_text(), block_pcs)
if not interpreter_events or interpreter_events[0][1] != 0x0300:
    raise SystemExit(f"FAIL: interpreter trace did not reach the program entry: "
                     f"{interpreter_events[:5]}")
interpreter_offset = interpreter_events[0][0]
normalized_interpreter = [(cycles - interpreter_offset, pc)
                          for cycles, pc in interpreter_events]
target_block_cycles = cycle_costs[0x0380]
for name in ("yield-one", "yield-bulk"):
    actual_events = block_events((tmp / f"{name}.trace").read_text(), block_pcs)
    actual_events = [
        (cycles - cycle_costs[pc], pc) for cycles, pc in actual_events
    ]
    generation_offset = interpreter_events[0][0] - actual_events[0][0]
    normalized_actual = [
        (cycles - actual_events[0][0], pc) for cycles, pc in actual_events
    ]
    if normalized_actual != normalized_interpreter:
        raise SystemExit(f"FAIL: {name} debug events differ at transition boundaries: "
                         f"{normalized_actual} != {normalized_interpreter}")
    if probe_prefix(tmp / f"{name}.probes") != probe_prefix(tmp / "interpreter.probes"):
        raise SystemExit(f"FAIL: {name} probe events differ from interpreter")
    generated_ram = (tmp / f"{name}.ram").read_bytes()
    interpreter_ram = (tmp / "interpreter-snapshot.ram").read_bytes()
    for start, end in ((0x0200, 0x0203), (0x0900, 0x0903)):
        if generated_ram[start:end] != interpreter_ram[start:end]:
            raise SystemExit(f"FAIL: {name} RAM differs at ${start:04X}-${end - 1:04X}")
    def fields(path):
        return dict(line.split(maxsplit=1) for line in path.read_text().splitlines())
    generated_regs = fields(tmp / f"{name}.ram.regs")
    interpreter_regs = fields(tmp / "interpreter-snapshot.ram.regs")
    for key in ("pc", "a", "x", "y", "sp", "status"):
        if generated_regs[key] != interpreter_regs[key]:
            raise SystemExit(f"FAIL: {name} register {key} differs from interpreter")
    if int(generated_regs["cycles"]) - target_block_cycles + generation_offset != \
            int(interpreter_regs["cycles"]):
        raise SystemExit(f"FAIL: {name} transition cycle total differs from interpreter")
print("Transition debug/probe events, cycles, and repeated-call snapshots match")
PY
"$build/tools/apple2tc/apple2tc" "$tmp/same-block.b33" --generation-aware \
  --run-data="$tmp/same-block.json" >"$tmp/generation-switch-generated.c" \
  2>"$tmp/same-block-generation-aware.log"
python3 - "$tmp/generation-switch-generated.c" <<'PY'
import pathlib
import re
import sys

generated = pathlib.Path(sys.argv[1]).read_text()
pattern = re.compile(
    r"^    case 0x0300: // \[\$.*?(?=^    case 0x[0-9a-fA-F]{4}:|^  \})",
    re.MULTILINE | re.DOTALL)
cases = pattern.findall(generated)
if not cases:
    raise SystemExit("FAIL: same-block entry case was not emitted")
for case in cases:
    checks = [match.start() for match in
              re.finditer(r"if \(s_generation_dirty(?:\)|\s*&&)", case)]
    store = case.find("/* $0302 STA */")
    target = case.find("/* $0305 ")
    if (len(checks) != 2 or store < 0 or target < 0 or not store < checks[1] < target or
            "s_generation_last_write_origin == 0x0302" not in case or
            "generation_write_affects_pc(0x0305" not in case):
        raise SystemExit("FAIL: same-block write lacks one targeted continuation check")
if not re.search(
        r"case 0x0305: // generation-specific block bodies\s+"
        r"switch \(s_active_generation\) \{\s+"
        r"case 0:\s+run_generation_block_\d+\(&branchTarget\);\s+"
        r"break;\s+case 1:\s+run_generation_block_\d+\(&branchTarget\);",
        generated):
    raise SystemExit("FAIL: differing same-block code does not dispatch by generation at its PC")
shared_body_count = sum(
    line.startswith("static void run_generation_block_") for line in generated.splitlines())
print("Same-block output: "
      f"{len(generated.encode())} bytes / {len(generated.splitlines())} lines, "
      f"{shared_body_count} shared block bodies, "
      f"{generated.count('if (s_generation_dirty')} dirty guards, "
      f"{generated.count('int selected = generation_match_at_pc(')} block selectors, "
      f"{generated.count('int complete = generation_complete_match();')} full-state counter checks, "
      f"{generated.count('// resume inside block')} resume cases")
PY
python3 - "$tmp/generation-switch-generated.c" "$tmp/same-block-timing.probe" <<'PY'
import pathlib
import re
import sys

generated = pathlib.Path(sys.argv[1]).read_text()
sites = sorted(set(int(value, 16) for value in
                   re.findall(r"CYCLES\(0x([0-9a-fA-F]+),", generated)))
assert 0x0380 in sites, sites
site_list = ", ".join(f"${site:04X}" for site in sites)
pathlib.Path(sys.argv[2]).write_text(
    'probe visit(site = pc) { printf("%04X\\n", site) }\n'
    'probe finish() { stop }\n'
    f"install visit at {site_list}\n"
    "install finish at $0380\n")
PY
"$build/tools/a2run/a2run" "$tmp/same-block.b33" --from-rom --frames=150 --trace \
  --probe="$tmp/same-block-timing.probe" \
  --probe-out="$tmp/same-block-interpreter.probes" \
  --snapshot-at=0380 --snapshot-out="$tmp/same-block-interpreter-snapshot.ram" \
  >"$tmp/same-block-interpreter.trace" 2>"$tmp/same-block-interpreter.log"
cc -std=c11 -I../include -I"$tmp" -c generation-switch-yield-driver.c \
  -o "$tmp/yield-driver.o"
c++ "$tmp/yield-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/yield-one-run"
"$tmp/yield-one-run" "$tmp/same-block-timing.probe" \
  "$tmp/same-block-yield-one.probes" "$tmp/same-block-yield-one.ram" 1 \
  >"$tmp/same-block-yield-one.trace"
c++ "$tmp/yield-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/yield-bulk-run"
"$tmp/yield-bulk-run" "$tmp/same-block-timing.probe" \
  "$tmp/same-block-yield-bulk.probes" "$tmp/same-block-yield-bulk.ram" 1000 \
  >"$tmp/same-block-yield-bulk.trace"
"$build/tools/apple2tc/apple2tc" "$tmp/same-block.b33" --generation-aware \
  --local-validity-shadow --run-data="$tmp/same-block.json" \
  >"$tmp/generation-switch-generated.c" 2>"$tmp/shadow-generate.log"
cc -std=c11 -I../include -I"$tmp" -c generation-switch-yield-driver.c \
  -o "$tmp/yield-driver.o"
c++ "$tmp/yield-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/yield-bulk-run"
"$tmp/yield-bulk-run" "$tmp/same-block-timing.probe" \
  "$tmp/same-block-shadow.probes" "$tmp/same-block-shadow.ram" 1 \
  >"$tmp/same-block-shadow.trace"
python3 - "$tmp" <<'PY'
import pathlib
import re
import sys

tmp = pathlib.Path(sys.argv[1])
generated = (tmp / "generation-switch-generated.c").read_text()
costs = {}
for pc_text, cycles_text in re.findall(
        r"CYCLES\(0x([0-9a-fA-F]+),\s*(\d+)\)", generated):
    pc, cycles = int(pc_text, 16), int(cycles_text)
    if pc in costs and costs[pc] != cycles:
        raise SystemExit(f"FAIL: same-block ${pc:04X} has differing state cycle costs")
    costs[pc] = cycles

def events(path):
    result = []
    for line in path.read_text().splitlines():
        match = re.match(r"\s*(\d+)\s+([0-9A-F]{4}):", line)
        if match:
            pc = int(match.group(2), 16)
            if pc in costs:
                result.append((int(match.group(1)), pc))
            if pc == 0x0380:
                break
    if not result or result[-1][1] != 0x0380:
        raise SystemExit(f"FAIL: missing same-block completion event: {result}")
    return result

interpreter_events = events(tmp / "same-block-interpreter.trace")
if interpreter_events[0][1] != 0x0300:
    raise SystemExit(f"FAIL: same-block interpreter missed entry event: {interpreter_events}")
interpreter_start = interpreter_events[0][0]
expected_events = [(cycles - interpreter_start, pc)
                   for cycles, pc in interpreter_events]
target_cycles = costs[0x0380]

def probes(path):
    lines = path.read_text().splitlines()
    return lines[:lines.index("0380") + 1] if "0380" in lines else lines

for name in ("same-block-yield-one", "same-block-yield-bulk", "same-block-shadow"):
    observed = events(tmp / f"{name}.trace")
    observed = [(cycles - costs[pc], pc) for cycles, pc in observed]
    offset = interpreter_events[0][0] - observed[0][0]
    normalized = [(cycles - observed[0][0], pc) for cycles, pc in observed]
    if normalized != expected_events:
        raise SystemExit(f"FAIL: {name} repeated a block/debug event or changed timing")
    if probes(tmp / f"{name}.probes") != probes(tmp / "same-block-interpreter.probes"):
        raise SystemExit(f"FAIL: {name} repeated or omitted an intra-block transition probe")
    for start, end in ((0x0200, 0x0201), (0x0305, 0x0306)):
        if (tmp / f"{name}.ram").read_bytes()[start:end] != \
                (tmp / "same-block-interpreter-snapshot.ram").read_bytes()[start:end]:
            raise SystemExit(f"FAIL: {name} RAM differs at ${start:04X}")
    def fields(path):
        return dict(line.split(maxsplit=1) for line in path.read_text().splitlines())
    generated_regs = fields(tmp / f"{name}.ram.regs")
    interpreter_regs = fields(tmp / "same-block-interpreter-snapshot.ram.regs")
    for key in ("pc", "a", "x", "status"):
        if generated_regs[key] != interpreter_regs[key]:
            raise SystemExit(f"FAIL: {name} register {key} differs from interpreter")
    if int(generated_regs["cycles"]) - target_cycles + offset != \
            int(interpreter_regs["cycles"]):
        raise SystemExit(f"FAIL: {name} same-block transition cycles differ")
print("Intra-block transition debug/probe events and yield cycle accounting match")
PY
"$build/tools/apple2tc/apple2tc" "$tmp/same-block.b33" --generation-aware \
  --local-validity-shadow --run-data="$tmp/same-block.json" >"$tmp/shadow-generated.c" \
  2>"$tmp/shadow-generate.log"
cc -std=c11 -I../include -I"$tmp" -c local-validity-shadow-driver.c -o "$tmp/shadow-driver.o"
c++ "$tmp/shadow-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/shadow-run"
"$tmp/shadow-run"
"$build/tools/apple2tc/apple2tc" "$tmp/shadow-writes.b33" --generation-aware \
  --local-validity-shadow --run-data="$tmp/shadow-writes.json" >"$tmp/shadow-generated.c" \
  2>"$tmp/shadow-generate.log"
cc -std=c11 -I../include -I"$tmp" -c local-validity-writes-driver.c -o "$tmp/shadow-driver.o"
c++ "$tmp/shadow-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/shadow-run"
"$tmp/shadow-run"
"$build/tools/apple2tc/apple2tc" "$tmp/stack-written-code.b33" --generation-aware \
  --local-validity-shadow --run-data="$tmp/stack-written-code.json" \
  >"$tmp/shadow-generated.c" 2>"$tmp/shadow-generate.log"
cc -std=c11 -I../include -I"$tmp" -c local-validity-stack-driver.c -o "$tmp/shadow-driver.o"
c++ "$tmp/shadow-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/shadow-run"
"$tmp/shadow-run"
"$build/tools/apple2tc/apple2tc" "$tmp/switch.b33" --generation-aware \
  --run-data="$tmp/switch.json" >"$tmp/generation-switch-generated.c" \
  2>"$tmp/generation-aware-generate.log"
cc -std=c11 -I../include -I"$tmp" -c generation-validity-driver.c \
  -o "$tmp/validity-driver.o"
c++ "$tmp/validity-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/validity-run"
"$tmp/validity-run" >"$tmp/validity.out"
grep -q '^Generation validity metadata updates and reinitializes correctly$' \
  "$tmp/validity.out"
cc -std=c11 -I../include -I"$tmp" -c generation-switch-operand-driver.c \
  -o "$tmp/operand-driver.o"
c++ "$tmp/operand-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/operand-run"
"$tmp/operand-run" >"$tmp/operand-aware.out"
grep -q '^A=22$' "$tmp/operand-aware.out"

run_generation_aware_fixture() {
  local name=$1
  "$build/tools/apple2tc/apple2tc" "$tmp/$name.b33" --generation-aware \
    --run-data="$tmp/$name.json" >"$tmp/generation-switch-generated.c" \
    2>"$tmp/$name-generation-aware.log"
  cc -std=c11 -DCHECK_GENERATION_VALIDITY -I../include -I"$tmp" \
    -c generation-switch-driver.c -o "$tmp/driver.o"
  c++ "$tmp/driver.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
    -pthread -lm -o "$tmp/generated-run"
  "$tmp/generated-run" >"$tmp/$name-aware.out"
}
run_generation_aware_fixture delayed
run_generation_aware_fixture preloaded
python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
for name in ("delayed", "preloaded"):
    ram = (tmp / f"{name}.ram").read_bytes()
    expected = " ".join(f"${addr:04x}={ram[addr]:02x}" for addr in range(0x200, 0x203))
    actual = (tmp / f"{name}-aware.out").read_text().strip()
    print(f"{name} interpreter: {expected}\n{name} generated:   {actual}")
    if actual != expected:
        raise SystemExit(f"FAIL: generation-aware {name} replay differs from interpreter")
PY

"$build/tools/apple2tc/apple2tc" "$tmp/validity-rmw.b33" --generation-aware \
  --run-data="$tmp/validity-rmw.json" >"$tmp/generation-switch-generated.c" \
  2>"$tmp/validity-rmw-generation-aware.log"
cc -std=c11 -DCHECK_GENERATION_VALIDITY -DPRESERVE_START_PC -I../include -I"$tmp" \
  -c generation-switch-driver.c -o "$tmp/driver.o"
c++ "$tmp/driver.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
  -pthread -lm -o "$tmp/generated-run"
"$tmp/generated-run" >"$tmp/validity-rmw-aware.out"
python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
ram = (tmp / "validity-rmw.ram").read_bytes()
expected = " ".join(f"${addr:04x}={ram[addr]:02x}" for addr in range(0x200, 0x203))
actual = (tmp / "validity-rmw-aware.out").read_text().strip()
if actual != expected:
    raise SystemExit(f"FAIL: read-modify-write replay differs: {actual} != {expected}")
print("Read-modify-write generation validity matches RAM")
PY

"$build/tools/apple2tc/apple2tc" "$tmp/validity-indirect-hit.b33" --generation-aware \
  --run-data="$tmp/validity-indirect-hit.json" >"$tmp/generation-switch-generated.c" \
  2>"$tmp/validity-indirect-hit-generation-aware.log"
python3 - "$tmp/generation-switch-generated.c" <<'PY'
import pathlib
import re
import sys

generated = pathlib.Path(sys.argv[1]).read_text()
pattern = re.compile(
    r"^    case 0x0300: // \[\$.*?(?=^    case 0x[0-9a-fA-F]{4}:|^  \})",
    re.MULTILINE | re.DOTALL)
cases = pattern.findall(generated)
if not cases:
    raise SystemExit("FAIL: computed-store block was not emitted")
for case in cases:
    checks = [match.start() for match in
              re.finditer(r"if \(s_generation_dirty(?:\)|\s*&&)", case)]
    store = case.find("/* $030C STA */")
    target = case.find("/* $030E ")
    if (len(checks) != 2 or store < 0 or target < 0 or not store < checks[1] < target or
            "s_generation_last_write_origin == 0x030c" not in case or
            "generation_write_affects_pc(0x030e" not in case):
        raise SystemExit("FAIL: indirect same-block store lacks a targeted continuation")
PY
cc -std=c11 -DCHECK_GENERATION_VALIDITY -I../include -I"$tmp" \
  -c generation-switch-driver.c -o "$tmp/driver.o"
c++ "$tmp/driver.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
  -pthread -lm -o "$tmp/generated-run"
"$tmp/generated-run" >"$tmp/validity-indirect-hit-aware.out"
python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
ram = (tmp / "validity-indirect-hit.ram").read_bytes()
expected = " ".join(f"${addr:04x}={ram[addr]:02x}" for addr in range(0x200, 0x203))
actual = (tmp / "validity-indirect-hit-aware.out").read_text().strip()
if actual != expected:
    raise SystemExit(f"FAIL: indirect same-block replay differs: {actual} != {expected}")
print("Indirect same-block transition matches interpreter RAM")
PY

"$build/tools/apple2tc/apple2tc" "$tmp/same-block.b33" --generation-aware \
  --run-data="$tmp/same-block.json" >"$tmp/generation-switch-generated.c" \
  2>"$tmp/same-block-generation-aware.log"
cc -std=c11 -DCHECK_GENERATION_VALIDITY -I../include -I"$tmp" \
  -c generation-switch-driver.c -o "$tmp/driver.o"
c++ "$tmp/driver.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
  -pthread -lm -o "$tmp/generated-run"
"$tmp/generated-run" >"$tmp/same-block-aware.out"
cc -std=c11 -I../include -I"$tmp" -c generation-switch-suffix-driver.c \
  -o "$tmp/suffix-driver.o"
c++ "$tmp/suffix-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/suffix-run"
"$tmp/suffix-run"
python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
ram = (tmp / "same-block.ram").read_bytes()
expected = " ".join(f"${addr:04x}={ram[addr]:02x}" for addr in range(0x200, 0x203))
actual = (tmp / "same-block-aware.out").read_text().strip()
print(f"Same-block interpreter: {expected}\nSame-block generated:   {actual}")
if actual != expected:
    raise SystemExit("FAIL: generation-aware code missed an intra-block transition")
PY

"$build/tools/apple2tc/apple2tc" "$tmp/switch.b33" --generation-aware \
  --run-data="$tmp/switch.json" >"$tmp/generation-switch-generated.c" \
  2>"$tmp/generation-aware-generate.log"
cc -std=c11 -I../include -I"$tmp" -c generation-switch-unknown-driver.c \
  -o "$tmp/unknown-driver.o"
c++ "$tmp/unknown-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/unknown-run"
if "$tmp/unknown-run" >"$tmp/unknown-generation-aware.log" 2>&1; then
  echo "Expected unknown generated opcode to fail closed" >&2
  exit 1
fi
grep -q 'Unknown generation instruction at \$0900' "$tmp/unknown-generation-aware.log"

"$build/tools/apple2tc/apple2tc" "$tmp/ambiguous.b33" --generation-aware \
  --run-data="$tmp/ambiguous.json" >"$tmp/generation-switch-generated.c" \
  2>"$tmp/generation-aware-generate.log"
cc -std=c11 -I../include -I"$tmp" -c generation-validity-overlap-driver.c \
  -o "$tmp/overlap-validity-driver.o"
c++ "$tmp/overlap-validity-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/overlap-validity-run"
"$tmp/overlap-validity-run" >"$tmp/overlap-validity.out"
grep -q '^Overlapping opcode/operand byte remains tracked where it is static$' \
  "$tmp/overlap-validity.out"
cc -std=c11 -I../include -I"$tmp" -c generation-switch-ambiguous-driver.c \
  -o "$tmp/ambiguous-driver.o"
c++ "$tmp/ambiguous-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/ambiguous-run"
if "$tmp/ambiguous-run" >"$tmp/ambiguous-generation-aware.log" 2>&1; then
  echo "Expected overlapping generation signatures to fail closed" >&2
  exit 1
fi
grep -q 'Ambiguous generation state at \$0300' "$tmp/ambiguous-generation-aware.log"

cc -std=c11 -DAMBIGUOUS_PC=1 -I../include -I"$tmp" \
  -c generation-switch-ambiguous-driver.c -o "$tmp/ambiguous-pc-driver.o"
c++ "$tmp/ambiguous-pc-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/ambiguous-pc-run"
if "$tmp/ambiguous-pc-run" >"$tmp/ambiguous-pc-generation-aware.log" 2>&1; then
  echo "Expected ambiguous current-PC instructions to fail closed" >&2
  exit 1
fi
grep -q 'Ambiguous generation block at \$0300' \
  "$tmp/ambiguous-pc-generation-aware.log"

"$build/tools/apple2tc/apple2tc" "$tmp/no-transition.b33" --simple-c \
  --run-data="$tmp/no-transition.json" >"$tmp/generation-switch-generated.c" \
  2>"$tmp/generate.log"
if grep -q 'APPLE2TC_GENERATION_AWARE' "$tmp/generation-switch-generated.c"; then
  echo "Ordinary Simple C unexpectedly enabled generation-aware dispatch" >&2
  exit 1
fi
cc -std=c11 -I../include -I"$tmp" -c generation-switch-driver.c -o "$tmp/driver.o"
c++ "$tmp/driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/generated-run"
"$tmp/generated-run" >"$tmp/no-option.out"
python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
ram = (tmp / "no-transition.ram").read_bytes()
expected = " ".join(f"${addr:04x}={ram[addr]:02x}" for addr in range(0x200, 0x203))
actual = (tmp / "no-option.out").read_text().strip()
if actual != expected:
    raise SystemExit(f"FAIL: ordinary Simple C replay differs: {actual} != {expected}")
print(f"Ordinary Simple C: {actual}")
PY
