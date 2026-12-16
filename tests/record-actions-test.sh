#!/bin/bash
# --record-keys records host actions (disk swaps) at the probe's coordinate, and
# a replay of that file swaps the disk again (P5 T2).
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
cd "$(dirname "$0")"
a2run=$build/tools/a2run/a2run
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

cat >"$tmp/rec.probe" <<'PROBE'
counter polls
probe poll() {
  inc polls
  record polls
}
install poll at $FD21
PROBE
cat >"$tmp/play.probe" <<'PROBE'
counter polls
probe poll() {
  inc polls
  key polls
}
install poll at $FD21
PROBE

# Cycle-stamped input: a swap of drive 2, then CATALOG,D2 and Return.
python3 - "$tmp/cycle.keys" <<'PY'
import sys
lines = ["12000000 257"]
for i, ch in enumerate("CATALOG,D2\r"):
    lines.append("%d %d" % (13000000 + 300000 * i, ord(ch)))
open(sys.argv[1], "w").write("\n".join(lines) + "\n")
PY

common=(--disk1=../dsk/dos33.dsk --disk2=../dsk/dos33.dsk --disk2-alt=../dsk/Bolo.dsk
  --frames=2000)

# (a) Record.
"$a2run" "${common[@]}" --key-file="$tmp/cycle.keys" --probe="$tmp/rec.probe" \
  --record-keys="$tmp/out" --probe-out=/dev/null >/dev/null 2>"$tmp/err_a" ||
  fail "record run exited with status $?"
n=$(grep -cE '^[0-9]+ [0-9]+$' "$tmp/out" || true)
[ "$n" -eq 12 ] || fail "recording has $n lines, expected 12"
[ "$(grep -cE '^[0-9]+ 257$' "$tmp/out" || true)" -eq 1 ] || fail "recording has no single 257"

# (b) Play.
"$a2run" "${common[@]}" --key-file="$tmp/out" --probe="$tmp/play.probe" \
  --probe-out=/dev/null --hash-frames="$tmp/p.hash" --disk-log="$tmp/p.log" >/dev/null \
  2>"$tmp/err_b" || fail "play run exited with status $?"
awk -F'\t' '$3 == 2 && $4 == "Bolo.dsk"' "$tmp/p.log" | grep -q . ||
  fail "play disk log has no drive-2 row for Bolo.dsk"

# (c) The cycle-stamped run, with no probe, matches the play run.
"$a2run" "${common[@]}" --key-file="$tmp/cycle.keys" --hash-frames="$tmp/c.hash" \
  >/dev/null 2>&1 || fail "cycle-stamped run exited with status $?"
if ! cmp -s "$tmp/c.hash" "$tmp/p.hash"; then
  first=$(diff "$tmp/c.hash" "$tmp/p.hash" | grep -m1 -E '^[0-9]' || true)
  fail "frame hashes differ between cycle-stamped and play runs (first diff: $first)"
fi

echo "record-actions-test: ok"
