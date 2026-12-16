#!/bin/bash
# --disk-phase checks (P5 T1): the option changes when sectors pass under the
# head, not which bytes are read, and the default run is unchanged.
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

frames=900

# (a) --disk-phase=0 gives the same video hashes as no option.
"$a2run" --disk1=../dsk/dos33.dsk --frames=$frames --hash-frames="$tmp/none.hash" \
  --disk-log="$tmp/none.log" >/dev/null 2>&1 || fail "run without --disk-phase failed"
"$a2run" --disk1=../dsk/dos33.dsk --frames=$frames --disk-phase=0 \
  --hash-frames="$tmp/zero.hash" --disk-log="$tmp/zero.log" >/dev/null 2>&1 ||
  fail "run with --disk-phase=0 failed"
cmp -s "$tmp/none.hash" "$tmp/zero.hash" || fail "--disk-phase=0 changed the hashes"

# (b) --disk-phase=3331 changes the cycle column, and reads the same set of
# distinct track/sector pairs. The order and the number of re-reads depend on
# rotation, so neither is compared.
"$a2run" --disk1=../dsk/dos33.dsk --frames=$frames --disk-phase=3331 \
  --hash-frames="$tmp/ph.hash" --disk-log="$tmp/ph.log" >/dev/null 2>&1 ||
  fail "run with --disk-phase=3331 failed"

python3 -I - "$tmp/none.log" "$tmp/ph.log" <<'PY' || fail "disk-phase log comparison"
import sys

def rows(path):
    lines = open(path, encoding="ascii").read().split("\n")
    assert lines[0] == "# a2host disk log v1", lines[0]
    assert lines[1] == "frame\tcycle\tdrive\timage\ttrack\tsector\tphys", lines[1]
    return [l.split("\t") for l in lines[2:] if l]

default = rows(sys.argv[1])
phased = rows(sys.argv[2])
assert default and phased, "empty disk log"
assert any(a[1] != b[1] for a, b in zip(default, phased)), "cycle column did not change"
pairs = lambda rs: sorted({(r[4], r[5]) for r in rs})
assert pairs(default) == pairs(phased), "distinct track/sector pairs differ"
PY

# (c) The DOS prompt is drawn at the last frame in both runs.
last_hash() {
  awk -v f="$frames" '$1 == f - 1 { print $3 }' "$1"
}
h1=$(last_hash "$tmp/none.hash")
h2=$(last_hash "$tmp/ph.hash")
[ -n "$h1" ] || fail "no hash for frame $((frames - 1))"
[ "$h1" = "$h2" ] || fail "frame $((frames - 1)) hash differs with --disk-phase=3331"

# (d) A value past the last nibble is a usage error.
set +e
"$a2run" --disk1=../dsk/dos33.dsk --frames=1 --disk-phase=6656 >/dev/null 2>"$tmp/err"
status=$?
set -e
[ "$status" -eq 2 ] || fail "--disk-phase=6656 exited with $status, expected 2"

echo "disk-phase-test: ok"
