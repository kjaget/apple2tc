#!/bin/bash
# Region fall-in split rule (remaining-work plan A6).
#
# generation-region-fallin.s: the common block at $5FF8 falls into the region
# entry at $6000, which a JSR also reaches, so $6000 is a block start. The
# generated case must end at $6000 and must not report a region crossing.
#
# The same program without the JSR: $6000 is reached only by falling through,
# so it is not a block start and not a region entry. The generator must still
# refuse the block (fail closed).
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
cd "$(dirname "$0")"
a6502=$build/tools/a6502/a6502
a2run=$build/tools/a2run/a2run
apple2tc=$build/tools/apple2tc/apple2tc
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

python3 - generation-region-fallin.s "$tmp/no-entry.s" <<'PY'
import pathlib
import sys

source, destination = map(pathlib.Path, sys.argv[1:])
text = source.read_text()
line = "        jsr     $6000\n"
assert text.count(line) == 1
destination.write_text(text.replace(line, ""))
PY

for name in generation-region-fallin.s no-entry.s; do
  base=${name%.s}
  if [ "$name" = generation-region-fallin.s ]; then src=$name; else src=$tmp/$name; fi
  "$a6502" "$src" "$tmp/$base.b33" >/dev/null
  "$a2run" "$tmp/$base.b33" --collect --limit=200 --frames=150 --out="$tmp/$base.json" \
    >"$tmp/$base.collect" 2>&1
  A2TC_VERBOSE=1 "$apple2tc" "$tmp/$base.b33" --simple-c --replacement-regions \
    --replacement-min-bytes=16 --run-data="$tmp/$base.json" >"$tmp/$base.c" 2>"$tmp/$base.err"
done

# With an entry: the block is generated and ends at the region entry.
if grep -Fq 'block crosses replacement region boundary' "$tmp/generation-region-fallin.err"; then
  echo "FAIL: a fall-through into a region entry was reported as a crossing" >&2
  exit 1
fi
grep -A8 -F 'case 0x5ff8:' "$tmp/generation-region-fallin.c" | grep -Fq 's_pc = 0x6000;' || {
  echo "FAIL: the block at \$5FF8 does not end at the region entry \$6000" >&2
  exit 1
}

# Without an entry: the fall-through is not a region entry and must fail closed.
grep -Fq 'Unsupported local generation at $5FF8: block crosses replacement region boundary' \
  "$tmp/no-entry.err" || {
    echo "FAIL: a fall-through into a non-entry region address was not refused" >&2
    exit 1
  }
echo "Region fall-in split rule matches the expected behaviour"
