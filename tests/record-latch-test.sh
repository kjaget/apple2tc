#!/bin/bash
# --record-keys keeps the latch rule (P5 T2b): a burst of keystrokes between two
# `record`s collapses to its latest key, as a plain run's latch does, and the
# plain, record and play runs agree.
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

# CATALOG and Return, with a second key 100 cycles after each of C, A and L.
python3 - "$tmp/cycle.keys" <<'PY'
import sys
extra = {"C": "X", "A": "Y", "L": "Z"}
lines = []
for i, ch in enumerate("CATALOG\r"):
    t = 12000000 + 300000 * i
    lines.append("%d %d" % (t, ord(ch)))
    if ch in extra:
        lines.append("%d %d" % (t + 100, ord(extra[ch])))
open(sys.argv[1], "w").write("\n".join(lines) + "\n")
PY

common=(--disk1=../dsk/dos33.dsk --frames=1500)

# (a) Record: no error, and one line per key the plain run takes.
"$a2run" "${common[@]}" --key-file="$tmp/cycle.keys" --probe="$tmp/rec.probe" \
  --record-keys="$tmp/out" --probe-out=/dev/null --hash-frames="$tmp/r.hash" >/dev/null \
  2>"$tmp/err_a" || fail "record run exited with status $?"
n=$(grep -cE '^[0-9]+ [0-9]+$' "$tmp/out" || true)
[ "$n" -eq 8 ] || fail "recording has $n key lines, expected 8"
for k in 88 89 90; do
  ! grep -qE "^[0-9]+ $k$" "$tmp/out" && fail "recording lacks the latest key $k of its burst"
done

# (b) Plain, record and play runs agree.
"$a2run" "${common[@]}" --key-file="$tmp/out" --probe="$tmp/play.probe" \
  --probe-out=/dev/null --hash-frames="$tmp/p.hash" >/dev/null 2>&1 ||
  fail "play run exited with status $?"
"$a2run" "${common[@]}" --key-file="$tmp/cycle.keys" --hash-frames="$tmp/c.hash" \
  >/dev/null 2>&1 || fail "plain run exited with status $?"
cmp -s "$tmp/c.hash" "$tmp/r.hash" || fail "frame hashes differ between plain and record runs"
cmp -s "$tmp/c.hash" "$tmp/p.hash" || fail "frame hashes differ between plain and play runs"

echo "record-latch-test: ok"
