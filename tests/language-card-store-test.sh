#!/bin/bash
# Stage L2 (language-card plan): mapping-aware collection. Checks, on
# recordings from a2run:
#   1. bank 1 and bank 2 code at $D000 are two UpperInstructions, one per
#      store, and there is no CPU-keyed InstructionVariants entry at $D000;
#   2. the pinball pattern (write card RAM under read-ROM, then execute the
#      ROM at the same address) produces no generation segment, while the
#      same recording did under HEAD's CPU-keyed bookkeeping.
# Usage: language-card-store-test.sh <build-dir>
set -e
bin=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
a6502=$bin/tools/a6502/a6502
a2run=$bin/tools/a2run/a2run
apple2tc=$bin/tools/apple2tc/apple2tc
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

# 1. Two banks at $D000.
$a6502 "$here/language-card.s" "$tmp/lc.b33" >/dev/null
printf 'CALL 768\n' > "$tmp/keys.txt"
"$a2run" "$tmp/lc.b33" --preload --collect --from-rom --frames=150 \
  --kbd-file="$tmp/keys.txt" --out="$tmp/lc.json" >"$tmp/lc.out" 2>&1
python3 - "$tmp/lc.json" <<'PY'
import json, sys

with open(sys.argv[1]) as f:
    recording = json.load(f)
assert recording.get("LanguageCardTracking") == 1, "tracking marker missing"
upper = {entry[0]: entry[2:] for entry in recording["UpperInstructions"] if entry[1] == 0xD000}
assert set(upper) == {"bank1", "bank2"}, f"expected one entry per bank, got {sorted(upper)}"
assert upper["bank2"][:2] == [0xA9, 0x11], upper["bank2"]
assert upper["bank1"][:2] == [0xA2, 0x22], upper["bank1"]
assert not any(v["pc"] == 0xD000 for v in recording["InstructionVariants"]), \
    "CPU-keyed variant at $D000 with a card present"
PY

# 2. Pinball pattern: write card RAM under read-ROM, execute ROM at the same
# address. The ROM image is built by language-card-store-rom.py.
python3 "$here/language-card-store-rom.py" "$tmp/store.rom"
"$a2run" --rom="$tmp/store.rom" --from-rom --collect --frames=150 \
  --out="$tmp/store.json" >"$tmp/store.out" 2>&1
python3 - "$tmp/store.json" <<'PY'
import json, sys

with open(sys.argv[1]) as f:
    recording = json.load(f)
segments = [seg for gen in recording["generations"] for seg in gen["code"]
            if seg["addr"] >= 0xC000]
assert not segments, f"pinball pattern produced upper segments: {segments}"
stores = {entry[0] for entry in recording["UpperInstructions"] if entry[1] == 0xE0F0}
assert stores == {"rom"}, f"$E0F0 executed from {stores}, expected rom"
PY
"$apple2tc" "$tmp/store.rom" --rom --generation-local-validity \
  --run-data="$tmp/store.json" >"$tmp/store.c" 2>"$tmp/store.err"
echo "PASS: language-card store tags and pinball pattern"
