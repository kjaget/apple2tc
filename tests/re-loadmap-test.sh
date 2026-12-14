#!/bin/bash
# Test of tools/re/loadmap.py on a synthetic disk log. Needs no EOS files, no
# emulator and no build; runs from any directory.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
lm="$here/../tools/re/loadmap.py"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() { echo "FAIL: $*" >&2; exit 1; }

# Three bursts:
#   burst 1: 40 events at frames 100..139, one per frame
#   burst 2: 3 events at frames 300, 301, 305
#   burst 3: 1 event at frame 1000
python3 - "$tmp/log" <<'PY'
import sys
frames = list(range(100, 140)) + [300, 301, 305, 1000]
with open(sys.argv[1], "w", encoding="ascii", newline="\n") as f:
    f.write("# a2host disk log v1\n")
    f.write("frame\tcycle\tdrive\timage\ttrack\tsector\tphys\n")
    for i, frame in enumerate(frames):
        f.write(f"{frame}\t{frame * 100}\t1\tsynthetic.dsk\t00\t{i % 16:02X}\t{i % 16:02X}\n")
PY

# 1. bursts with the default gap of 60: three bursts with the expected rows.
out=$("$lm" bursts "$tmp/log")
[ "$(echo "$out" | head -n 1)" = $'burst\tfirst\tlast\tevents\timages' ] || fail "bursts header: $out"
[ "$(echo "$out" | tail -n +2)" = $'1\t100\t139\t40\tsynthetic.dsk\n2\t300\t305\t3\tsynthetic.dsk\n3\t1000\t1000\t1\tsynthetic.dsk' ] \
  || fail "bursts rows: $out"

# 2. A gap of 400 merges bursts 1 and 2 (161 frames apart), not 3 (695 apart).
out=$("$lm" bursts "$tmp/log" --gap 400)
[ "$(echo "$out" | tail -n +2 | wc -l)" -eq 2 ] || fail "bursts --gap 400 is not two bursts: $out"
[ "$(echo "$out" | sed -n 2p | cut -f4)" = "43" ] || fail "merged burst does not have 43 events: $out"

# 3. Snapshot frames with the defaults (gap 60, margin 2, every 16).
#    Burst 1 (40 events, frames 100..139): events at positions 16 and 32 are
#    frames 115 and 131, and the last event is frame 139. Each plus margin 2:
#    117, 133, 141. Burst 2 (300, 301, 305): no position is a multiple of 16,
#    so only the last event counts: 305 + 2 = 307. Burst 3: 1000 + 2 = 1002.
out=$("$lm" snapframes "$tmp/log" | tr '\n' ' ')
[ "$out" = "117 133 141 307 1002 " ] || fail "snapframes defaults: [$out]"

# 4. --every 1000 leaves only the last event of each burst.
out=$("$lm" snapframes "$tmp/log" --every 1000 | tr '\n' ' ')
[ "$out" = "141 307 1002 " ] || fail "snapframes --every 1000: [$out]"

# 5. Over --max: nothing on stdout, a message on stderr, status 1.
set +e
out=$("$lm" snapframes "$tmp/log" --max 3 2>"$tmp/err5")
rc=$?
set -e
[ "$rc" -eq 1 ] || fail "snapframes --max 3 exited $rc, expected 1"
[ -z "$out" ] || fail "snapframes --max 3 printed to stdout: $out"
grep -q 'raise --max' "$tmp/err5" || fail "snapframes --max 3 did not say to raise --max"

# 6. A log whose first line is wrong is refused with status 2.
printf 'not a log\n' >"$tmp/bad"
set +e
"$lm" bursts "$tmp/bad" >/dev/null 2>&1
rc=$?
set -e
[ "$rc" -eq 2 ] || fail "bursts on a bad log exited $rc, expected 2"

# An empty log (header only) prints no snapshot frames and exits 0.
head -n 2 "$tmp/log" >"$tmp/empty"
out=$("$lm" snapframes "$tmp/empty")
[ -z "$out" ] || fail "snapframes on an empty log printed: $out"

echo "re-loadmap-test: ok"
