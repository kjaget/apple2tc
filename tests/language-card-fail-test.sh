#!/bin/bash
# Language-card generated code must refuse what no recording explains, and the
# output must not depend on the order of the --run-data files (plan 5.8, 5.9).
set -euo pipefail

if [ "$#" -lt 1 ] || [ "$#" -gt 3 ]; then
  echo "Usage: $0 <build-dir> [simple-c|irc1 [opt]]" >&2
  exit 2
fi
backend=${2:-simple-c}
opt=${3:--O1}
case "$backend" in
  simple-c) emit=(--simple-c); cstd=-std=c11; fixture=lc-bank2-only.s ;;
  irc1) emit=(--irc1 "$opt"); cstd=-std=gnu11; fixture=lc-fail-indexed.s ;;
  *) echo "Unknown backend $backend" >&2; exit 2 ;;
esac

build=$(cd "$1" && pwd)
cd "$(dirname "$0")"
tests=$PWD
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
a6502=$build/tools/a6502/a6502
a2run=$build/tools/a2run/a2run
apple2tc=$build/tools/apple2tc/apple2tc
args=("${emit[@]}" --generation-local-validity)

expect_generator_refusal() { # message json...
  local message=$1
  shift
  if "$apple2tc" "$tmp/lc.b33" "${args[@]}" "$@" >/dev/null 2>"$tmp/refusal.err"; then
    echo "FAIL: generation with $* was accepted" >&2
    exit 1
  fi
  if ! grep -q "$message" "$tmp/refusal.err"; then
    echo "FAIL: generation with $* did not report '$message':" >&2
    cat "$tmp/refusal.err" >&2
    exit 1
  fi
}

# Recording of language-card.s with tracking, and a short one for order tests.
$a6502 language-card.s "$tmp/lc.b33" >/dev/null
$a2run "$tmp/lc.b33" --collect --limit=200 --frames=150 --out="$tmp/full.json" >/dev/null 2>&1
$a2run "$tmp/lc.b33" --collect --limit=40 --frames=150 --out="$tmp/short.json" >/dev/null 2>&1

# An old recording: no LanguageCardTracking or LanguageCardStart, no upper
# instruction data, and no store tags on the generation segments.
python3 - "$tmp" <<'PY'
import json, sys
tmp = sys.argv[1]
old = json.load(open(f"{tmp}/full.json"))
for key in ("LanguageCardTracking", "LanguageCardStart", "UpperInstructions",
            "UpperInstructionVariants"):
    old.pop(key, None)
for generation in old["generations"]:
    for segment in generation.get("code", []):
        segment.pop("store", None)
json.dump(old, open(f"{tmp}/old.json", "w"))

# An old recording whose card RAM code was loaded before collection started: no
# upper segment, but first instructions in upper memory that differ from the ROM.
loaded = json.load(open(f"{tmp}/full.json"))
for key in ("LanguageCardTracking", "UpperInstructions", "UpperInstructionVariants"):
    loaded.pop(key, None)
for generation in loaded["generations"]:
    generation["code"] = [segment for segment in generation.get("code", [])
                          if "store" not in segment]
rom = loaded["LanguageCardStart"]["rom"]
upper = [entry for entry in loaded["FirstInstructions"] if entry[0] >= 0xD000]
assert upper, "fixture has no upper first instruction"
upper[0][1] = rom[upper[0][0] - 0xD000] ^ 0xFF
json.dump(loaded, open(f"{tmp}/old-preloaded.json", "w"))

# The same recording with bank 1 changed in one byte of the start state.
changed = json.load(open(f"{tmp}/full.json"))
changed["LanguageCardStart"]["bank2"][0] ^= 0x55
json.dump(changed, open(f"{tmp}/changed-start.json", "w"))
PY
expect_generator_refusal "no LanguageCardTracking: re-record" "--run-data=$tmp/old.json"
echo "PASS: old recording with an upper segment is refused (re-record)"
expect_generator_refusal "differs from the language-card ROM and the recording has no" \
  "--run-data=$tmp/old-preloaded.json"
echo "PASS: old recording with preloaded card RAM code is refused (re-record)"
expect_generator_refusal "Incompatible run-data machine mapping" \
  "--run-data=$tmp/full.json" "--run-data=$tmp/changed-start.json"
echo "PASS: two sources with different LanguageCardStart are refused"

# Output must not depend on the order of the sources.
"$apple2tc" "$tmp/lc.b33" "${args[@]}" --run-data="$tmp/full.json" --run-data="$tmp/short.json" \
  >"$tmp/forward.c" 2>/dev/null
"$apple2tc" "$tmp/lc.b33" "${args[@]}" --run-data="$tmp/short.json" --run-data="$tmp/full.json" \
  >"$tmp/reverse.c" 2>/dev/null
cmp "$tmp/forward.c" "$tmp/reverse.c"
echo "PASS: language-card output is independent of the --run-data order"

# Runtime refusals: generated code stops with a reason when it reaches a
# mapping or a PC that no recording covers.
$a6502 $fixture "$tmp/b2.b33" >/dev/null
$a2run "$tmp/b2.b33" --collect --limit=200 --frames=150 --out="$tmp/b2.json" >/dev/null 2>&1
"$apple2tc" "$tmp/b2.b33" "${args[@]}" --run-data="$tmp/b2.json" >"$tmp/lc-fail-generated.c" 2>/dev/null
cc $cstd -pthread $([ "$backend" = irc1 ] && echo -DA2TC_IRC1) -I../include -I"$tmp" -c language-card-fail-driver.c -o "$tmp/driver.o"
c++ "$tmp/driver.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
  -pthread -lm -o "$tmp/driver"

expect_runtime_refusal() { # mode message
  if "$tmp/driver" "$1" >"$tmp/out.txt" 2>"$tmp/err.txt"; then
    echo "FAIL: $1 ran on" >&2
    exit 1
  fi
  if ! grep -q "$2" "$tmp/err.txt"; then
    echo "FAIL: $1 did not report '$2':" >&2
    cat "$tmp/err.txt" >&2
    exit 1
  fi
  echo "PASS: language-card $1 fails closed ($backend)"
}
expect_runtime_refusal unrecorded-mapping "Unrecorded language-card mapping at \$D000"
if [ "$backend" = simple-c ]; then
  expect_runtime_refusal unknown-store-pc "Unrecorded code in language-card store bank2 at \$D7F0"
else
  # IR-C runs from the start address: the unrecorded PC is $D000 with the ROM
  # selected, which the ROM store did not record.
  expect_runtime_refusal unknown-store-pc "Unrecorded code in language-card store rom at \$D000"
fi
