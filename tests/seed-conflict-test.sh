#!/bin/bash
# Seed-conflict checks on a generation-capable recording (remaining-work plan A5).
#
# Two first-observed instructions disagree about the unmapped byte at $5001:
# $5000 is "LDA #$01" (its operand is $5001) and $5001 is "LDA #$02" (its opcode
# is $5001). The conflict is refused unless a recorded generation segment covers
# $5001, in which case the address is unseeded and the output is generated.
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

printf '        org     $300\n        lda     #$01\n        rts\n' >"$tmp/seed.s"
"$a6502" "$tmp/seed.s" "$tmp/seed.b33" >/dev/null
printf '1000 65\n' >"$tmp/a.keys"
"$a2run" "$tmp/seed.b33" --collect --limit=20 --frames=150 --key-file="$tmp/a.keys" \
  --out="$tmp/seed.json" >"$tmp/collect.log" 2>&1

python3 - "$tmp/seed.json" "$tmp/uncovered.json" "$tmp/covered.json" <<'PY'
import json
import pathlib
import sys

source, uncovered, covered = map(pathlib.Path, sys.argv[1:])
recording = json.loads(source.read_text())
# The recording must carry the generation fields, or this tests nothing.
assert "FirstInstructions" in recording and "Disk2Mounted" in recording
regs = dict(pc=0x300, a=0, x=0, y=0, sp=0xff, status=0x20)
conflict = [[0x5000, 0xA9, 0x01, 0x60, False], [0x5001, 0xA9, 0x02, 0x60, False]]
recording["FirstInstructions"] = [
    item for item in recording["FirstInstructions"] if item[0] not in (0x5000, 0x5001)
] + conflict
recording["BranchTargets"] = []
# Generation output needs at least one state. This one does not cover $5001.
recording["generations"] = [dict(regs=regs, code=[dict(addr=0x0300, bytes=[0xA9, 0x01, 0x60])])]
uncovered.write_text(json.dumps(recording))
recording["generations"].append(
    dict(regs=regs, code=[dict(addr=0x5000, bytes=[0xA9, 0xA9, 0x02, 0x60])]))
covered.write_text(json.dumps(recording))
PY

for backend in --simple-c --irc1; do
  opt=()
  [ "$backend" = --irc1 ] && opt=(-O1)

  # Uncovered: refused, and the message names the address and both instructions.
  if "$apple2tc" "$tmp/seed.b33" "$backend" "${opt[@]}" --run-data="$tmp/uncovered.json" \
      >/dev/null 2>"$tmp/uncovered.err"; then
    echo "FAIL: $backend accepted conflicting first-observed bytes without a covering generation" >&2
    exit 1
  fi
  grep -Fq 'conflicting first-observed bytes at $5001 (instruction PCs $5000 and $5001)' \
    "$tmp/uncovered.err" || {
      echo "FAIL: $backend refused the uncovered conflict with the wrong message" >&2
      cat "$tmp/uncovered.err" >&2
      exit 1
    }

  # Covered: accepted, and the verbose log reports the unseeded address.
  A2TC_VERBOSE=1 "$apple2tc" "$tmp/seed.b33" "$backend" "${opt[@]}" \
    --run-data="$tmp/covered.json" >"$tmp/covered.out" 2>"$tmp/covered.err" || {
      echo "FAIL: $backend refused a conflict that a generation covers" >&2
      cat "$tmp/covered.err" >&2
      exit 1
    }
  grep -Fq 'Unseeded 1 conflicting first-observed addresses covered by generations' \
    "$tmp/covered.err" || {
      echo "FAIL: $backend did not unseed the covered conflict" >&2
      exit 1
    }
  [ -s "$tmp/covered.out" ] || {
    echo "FAIL: $backend printed no output for the covered conflict" >&2
    exit 1
  }
done
echo "Seed-conflict checks match the expected behaviour"
