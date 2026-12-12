#!/bin/bash
# Stage L0 (language-card plan): --rom input with a replacement region.
# Checks that replacement-region inference is on for --rom (LD8) and reports
# the one known unsupported entry, a block that crosses the region start
# (regions plan Section 11.2, Gate 2 item 2). Usage: generation-rom-region-test.sh <build-dir>
set -e
bin=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
a2run=$bin/tools/a2run/a2run
apple2tc=$bin/tools/apple2tc/apple2tc
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

python3 "$here/generation-rom-region.py" "$tmp/region.rom"
"$a2run" --rom="$tmp/region.rom" --from-rom --collect --frames=150 --limit=200 \
  --out="$tmp/region.json" >"$tmp/collect.out" 2>&1

A2TC_VERBOSE=1 "$apple2tc" "$tmp/region.rom" --rom --generation-local-validity \
  --replacement-min-bytes=16 --run-data="$tmp/region.json" \
  >"$tmp/region.c" 2>"$tmp/region.err"
grep -q 'replacement_regions=1 region_versions=2' "$tmp/region.c" || {
  echo "FAIL: --rom input did not infer a replacement region" >&2; exit 1; }
grep -q 'Replacement region \$030A-\$0325 (2 versions)' "$tmp/region.c"
grep -q 'unsupported_entries=1' "$tmp/region.c" || {
  echo "FAIL: --rom region output has unexpected unsupported entries" >&2; exit 1; }
grep -q 'Unsupported local generation at \$0300: block crosses replacement region boundary' \
  "$tmp/region.err" || { echo "FAIL: unexpected unsupported-entry reason" >&2; exit 1; }
cc -std=c11 -Wall -Wno-unused-function -Wno-unused-variable -I"$here/../include" -fsyntax-only -x c "$tmp/region.c"

# Default threshold (128 bytes): the same recording has no region.
"$apple2tc" "$tmp/region.rom" --rom --generation-local-validity \
  --run-data="$tmp/region.json" >"$tmp/plain.c" 2>/dev/null
if grep -q 'region_' "$tmp/plain.c"; then
  echo "FAIL: region emitted below the default threshold" >&2; exit 1
fi
echo "PASS: --rom replacement region inferred (known mid-block limit reported)"
