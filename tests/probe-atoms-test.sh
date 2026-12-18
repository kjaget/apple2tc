#!/bin/bash
# Probe atoms `frame` and `cycles` (P8 T1), on dsk/dos33.dsk. DOS boots to the
# BASIC prompt and then sits in the monitor's key-wait loop, KEYIN:
#   $FD1B INC $4E   $FD1D BNE $FD21   $FD1F INC $4F   $FD21 BIT $C000   $FD24 BPL $FD1B
# A probe at $FD1B runs about 1,100 times a frame, and each time sees the 16-bit
# word at $4E-$4F (peek16($4E), the monitor's random-number seed) *before* the
# INC adds 1 to it. That makes it a store the probe sees with a known frame:
#   * the INC after a probe print with `frame` F is in the snapshot taken after
#     frame F: snapshot F holds (last value printed in F) + 1;
#   * it is not in the snapshot after frame F-1: snapshot F-1 holds the value
#     the probe printed first in frame F (the INC had not run yet).
# The loop is reached at about frame 700; frames 800..839 are all inside it.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
dsk="$here/../dsk"
a2run="$build/tools/a2run/a2run"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

cat >"$tmp/atoms.probe" <<'PROBE'
probe w() { printf("%u %u %u\n", frame, cycles, peek16($4E)) }
install w at $FD1B
PROBE

mkdir "$tmp/snap"
seq 799 840 >"$tmp/frames.txt"
common=(--from-rom "--disk1=$dsk/dos33.dsk")

"$a2run" "${common[@]}" --frames=841 --probe="$tmp/atoms.probe" --probe-out="$tmp/out.txt" \
  --snapshot-frames="$tmp/frames.txt" --snapshot-dir="$tmp/snap" >/dev/null 2>&1 ||
  fail "probe run"

python3 - "$tmp" <<'PY' || exit 1
import sys

tmp = sys.argv[1]
FRAME_CYCLES = 1023000 // 60  # A2_CLOCK_FREQ / 60, a2host_frame_cycles()
rows = []
for line in open(f"{tmp}/out.txt"):
    parts = line.split()
    if len(parts) == 3 and all(p.isdigit() for p in parts):
        rows.append(tuple(map(int, parts)))

def bad(msg):
    print(f"FAIL: {msg}", file=sys.stderr)
    sys.exit(1)

frames = [r[0] for r in rows]
if not frames or frames != sorted(frames):
    bad("frame decreased")
if any(b - a > 1 for a, b in zip(frames, frames[1:])):
    bad("frame skipped a number")
first, last = {}, {}
count = {}
for f, c, v in rows:
    first.setdefault(f, (c, v))
    last[f] = (c, v)
    count[f] = count.get(f, 0) + 1
if min(count[f] for f in range(799, 841)) < 100:
    bad("the probe ran fewer than 100 times in some frame: not in the wait loop")

# cycles never decreases within the run, and a frame is FRAME_CYCLES long. The
# loop has a 15-cycle period, so one step is within 15 of a frame.
cyc = [r[1] for r in rows]
if any(b < a for a, b in zip(cyc, cyc[1:])):
    bad("cycles decreased")
steps = [first[f + 1][0] - first[f][0] for f in range(799, 840)]
if any(abs(s - FRAME_CYCLES) > 15 for s in steps):
    bad(f"cycles per frame outside {FRAME_CYCLES}+-15: {steps}")
mean = sum(steps) / len(steps)
if abs(mean - FRAME_CYCLES) > 1:
    bad(f"mean cycles per frame {mean}")

# The snapshot rule.
def snap(f):
    ram = open(f"{tmp}/snap/{f:08d}.ram", "rb").read()
    return ram[0x4E] | ram[0x4F] << 8

for f in range(800, 840):
    if snap(f) != last[f][1] + 1:
        bad(f"snapshot after frame {f} holds {snap(f)}, want {last[f][1] + 1}")
    if snap(f - 1) != first[f][1]:
        bad(f"snapshot after frame {f - 1} holds {snap(f - 1)}, want {first[f][1]}")
print("probe-atoms: frame and cycles OK")
PY

# The dump names them like registers (LOAD_REG 6 and 7).
"$a2run" --probe="$tmp/atoms.probe" --probe-dump >"$tmp/dump.txt"
grep -q "LOAD_REG 6" "$tmp/dump.txt" || fail "dump has no LOAD_REG 6 for frame"
grep -q "LOAD_REG 7" "$tmp/dump.txt" || fail "dump has no LOAD_REG 7 for cycles"

# Shadowing: a counter or parameter named frame or cycles wins.
cat >"$tmp/shadow.probe" <<'PROBE'
counter frame
probe s(cycles = 5) {
  inc frame
  printf("%u %u\n", frame, cycles)
}
install s at $FD1B
PROBE
"$a2run" --probe="$tmp/shadow.probe" --probe-dump >"$tmp/dump2.txt"
if grep -q "LOAD_REG" "$tmp/dump2.txt"; then fail "a shadowed atom compiled to LOAD_REG"; fi
"$a2run" "${common[@]}" --frames=800 --probe="$tmp/shadow.probe" --probe-out="$tmp/sh.txt" \
  >/dev/null 2>&1 || fail "shadow run"
grep -qx "1 5" "$tmp/sh.txt" || fail "shadowing counter/parameter did not read as itself"

# A counter declared after a probe read `frame` as the atom is the register error.
printf 'probe p() { printf("%%u\\n", frame) }\ncounter frame\n' >"$tmp/late.probe"
if "$a2run" --probe="$tmp/late.probe" --probe-dump >/dev/null 2>"$tmp/err.txt"; then
  fail "a late counter 'frame' was accepted"
fi
grep -q "declared after a probe resolved 'frame' as a register" "$tmp/err.txt" ||
  fail "late counter diagnostic: $(cat "$tmp/err.txt")"

# Assignment is the register error.
for atom in frame cycles; do
  printf 'probe p() { %s = 1 }\n' "$atom" >"$tmp/assign.probe"
  if "$a2run" --probe="$tmp/assign.probe" --probe-dump >/dev/null 2>"$tmp/err.txt"; then
    fail "assignment to $atom was accepted"
  fi
  grep -q "cannot assign to register '$atom'" "$tmp/err.txt" ||
    fail "assignment to $atom: $(cat "$tmp/err.txt")"
done

# --restore: frame counts from 0 again, cycles continue. Save after frame 819;
# restored frame 0 is the original run's frame 820, at the same cycle count.
"$a2run" "${common[@]}" --frames=820 --save-state="$tmp/s.a2st" >/dev/null 2>&1 || fail "save"
"$a2run" "${common[@]}" --frames=3 --restore="$tmp/s.a2st" --probe="$tmp/atoms.probe" \
  --probe-out="$tmp/rest.txt" >/dev/null 2>&1 || fail "restore run"
python3 - "$tmp" <<'PY' || exit 1
import sys

tmp = sys.argv[1]
def read(p):
    return [tuple(map(int, l.split())) for l in open(p)
            if len(l.split()) == 3 and all(x.isdigit() for x in l.split())]
orig, rest = read(f"{tmp}/out.txt"), read(f"{tmp}/rest.txt")
o820 = next(r for r in orig if r[0] == 820)
if rest[0][0] != 0:
    print(f"FAIL: restored run starts at frame {rest[0][0]}", file=sys.stderr)
    sys.exit(1)
if rest[0][1:] != o820[1:]:
    print(f"FAIL: restored cycles/peek {rest[0][1:]} != {o820[1:]}", file=sys.stderr)
    sys.exit(1)
PY

echo "probe-atoms-test: OK"
