#!/bin/bash
# Region and store unit totals in the planning timing line (remaining-work plan
# B4). The overlay fixture installs two region versions, so two region units.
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

"$a6502" generation-region-overlay.s "$tmp/overlay.b33" >/dev/null
"$a2run" "$tmp/overlay.b33" --collect --limit=400 --frames=150 --out="$tmp/overlay.json" \
  >"$tmp/collect.log" 2>&1
A2TC_TIMING=1 "$apple2tc" "$tmp/overlay.b33" --simple-c --replacement-regions \
  --replacement-min-bytes=16 --run-data="$tmp/overlay.json" >/dev/null 2>"$tmp/timing.log"

line=$(grep 'A2TC_TIMING phase=planning units' "$tmp/timing.log") || {
  echo "FAIL: no region/store unit totals in the planning timing output" >&2
  exit 1
}
python3 - "$line" <<'PY'
import re
import sys

fields = dict(re.findall(r"(\w+)=(\d+)", sys.argv[1]))
expected = ["region_units", "region_bodies", "region_keyed_entries", "region_unsupported_entries",
            "region_dynamic_operands", "store_units", "store_bodies", "store_keyed_entries",
            "store_unsupported_entries", "store_dynamic_operands"]
missing = [name for name in expected if name not in fields]
if missing:
    raise SystemExit(f"FAIL: timing line lacks {missing}")
if int(fields["region_units"]) != 2:
    raise SystemExit(f"FAIL: expected 2 region units for two versions, got {fields['region_units']}")
if int(fields["region_bodies"]) < 2:
    raise SystemExit("FAIL: region units planned no bodies")
print("Unit counters match the expected totals")
PY
