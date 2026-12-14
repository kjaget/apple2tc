#!/bin/bash
# --disk-log checks (P1 T1): the log format, what an "entry" is, and that the
# option changes nothing the program can see.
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

# 1. The run succeeds with the option.
"$a2run" --disk1=../dsk/dos33.dsk --frames=600 --disk-log="$tmp/log" \
  --hash-frames="$tmp/with.hash" >/dev/null 2>"$tmp/err1" ||
  fail "a2run --disk-log exited with status $?"

# 2-4. Format, row fields and the phys-to-logical mapping.
python3 - "$tmp/log" <<'PY' || fail "disk log format"
import sys

# DOS 3.3 physical -> logical sector, as in docs/disk/disk-formats.md.
PHYS_TO_LOGICAL = [0x00, 0x07, 0x0E, 0x06, 0x0D, 0x05, 0x0C, 0x04,
                   0x0B, 0x03, 0x0A, 0x02, 0x09, 0x01, 0x08, 0x0F]
lines = open(sys.argv[1], encoding="ascii").read().split("\n")
assert lines[0] == "# a2host disk log v1", lines[0]
assert lines[1] == "frame\tcycle\tdrive\timage\ttrack\tsector\tphys", lines[1]
rows = [l.split("\t") for l in lines[2:] if l]
assert len(rows) >= 20, len(rows)
frames = []
for r in rows:
    assert len(r) == 7, r
    frame, cycle, drive, image, track, sector, phys = r
    assert drive == "1", r
    assert image == "dos33.dsk", r
    for h in (track, sector, phys):
        assert len(h) == 2 and h == h.upper(), r
        int(h, 16)
    assert int(sector, 16) == PHYS_TO_LOGICAL[int(phys, 16)], r
    frames.append(int(frame))
assert frames == sorted(frames), "frames must not decrease"
# 4. Track 00 is where the boot ROM starts. The first sector entered is the one
# that passes under the head first, which depends on when the motor turned on,
# so it is not necessarily physical sector 0.
assert rows[0][4] == "00", rows[0]
PY

# 5. Same arguments, byte-identical log.
"$a2run" --disk1=../dsk/dos33.dsk --frames=600 --disk-log="$tmp/log2" \
  --hash-frames="$tmp/with2.hash" >/dev/null 2>&1
cmp -s "$tmp/log" "$tmp/log2" || fail "two runs give different disk logs"

# 6. The option leaves the video hashes alone.
"$a2run" --disk1=../dsk/dos33.dsk --frames=600 --hash-frames="$tmp/without.hash" \
  >/dev/null 2>&1
cmp -s "$tmp/with.hash" "$tmp/without.hash" || fail "--disk-log changed the run"

# 7. An unopenable path is a usage error.
set +e
"$a2run" --disk1=../dsk/dos33.dsk --frames=1 --disk-log=/nonexistent-dir/x >/dev/null \
  2>"$tmp/err7"
status=$?
set -e
[ "$status" -eq 2 ] || fail "--disk-log with a bad path exited with $status, expected 2"
grep -q "cannot open" "$tmp/err7" || fail "--disk-log with a bad path printed no 'cannot open'"

echo "disk-log-test: ok"
