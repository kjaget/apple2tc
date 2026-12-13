#!/bin/bash
# Which path apple2tc takes for each combination of inputs and options, for each
# back end (docs/plans/2026-12-13-ir-generation-plan.md, Stage I10): the exit
# code, the path (the single-state note or the generation summary) and, where
# there is C output, that it compiles.
# Usage: apple2tc-workflow-matrix.sh <build-dir>
set -u
if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi
bin=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
a6502=$bin/tools/a6502/a6502
a2run=$bin/tools/a2run/a2run
apple2tc=$bin/tools/apple2tc/apple2tc
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
failures=0

fail() { echo "FAIL: $*" >&2; failures=$((failures + 1)); }

# Inputs: a generation-capable recording (with a variable site), a shorter one
# of the same program, an old-format recording, and a card recording.
$a6502 "$here/generation-variant-later-opcode.s" "$tmp/gen.b33" >/dev/null
$a2run "$tmp/gen.b33" --collect --limit=20 --frames=150 --out="$tmp/gen.json" >/dev/null 2>&1
$a2run "$tmp/gen.b33" --collect --limit=20 --frames=60 --out="$tmp/gen2.json" >/dev/null 2>&1
python3 - "$tmp" <<'PY'
import json, sys
tmp = sys.argv[1]
old = json.load(open(f"{tmp}/gen.json"))
for key in ("FirstInstructions", "Disk2Mounted", "LanguageCardStart", "LanguageCardTracking",
            "UpperInstructions", "UpperInstructionVariants"):
    old.pop(key, None)
json.dump(old, open(f"{tmp}/old.json", "w"))
PY
$a6502 "$here/language-card.s" "$tmp/lc.b33" >/dev/null
$a2run "$tmp/lc.b33" --collect --limit=200 --frames=150 --out="$tmp/lc.json" >/dev/null 2>&1
printf '$0310 $0380\n' > "$tmp/codeat.txt"
python3 "$here/generation-rom-region.py" "$tmp/region.rom"
$a2run --rom="$tmp/region.rom" --from-rom --collect --frames=150 --limit=200 \
  --out="$tmp/region.json" >/dev/null 2>&1

# check <name> <expect rc> <expect path> <input> <back end> args...
# path: gen (summary line), single (no summary, with or without a note),
# note:<text> (single-state with that note), none (no output expected).
check() {
  local name=$1 rc_want=$2 path=$3 input=$4 backend=$5
  shift 5
  local flag
  case "$backend" in
    simple-c) flag=--simple-c ;;
    ir) flag=--ir ;;
    irc1) flag=--irc1 ;;
  esac
  "$apple2tc" "$input" $flag "$@" >"$tmp/out.txt" 2>"$tmp/err.txt"
  local rc=$?
  if [ "$rc" != "$rc_want" ]; then
    fail "$name ($backend): exit $rc, expected $rc_want: $(tail -1 "$tmp/err.txt")"
    return
  fi
  case "$path" in
    gen)
      grep -q "Generation-aware summary" "$tmp/out.txt" || fail "$name ($backend): no generation summary"
      ;;
    single)
      if grep -q "Generation-aware summary" "$tmp/out.txt"; then
        fail "$name ($backend): generation output was used"
      fi
      ;;
    note:*)
      if grep -q "Generation-aware summary" "$tmp/out.txt"; then
        fail "$name ($backend): generation output was used"
      fi
      grep -q -- "note: .*${path#note:}" "$tmp/err.txt" || fail "$name ($backend): missing note '${path#note:}'"
      ;;
    err:*)
      grep -q -- "${path#err:}" "$tmp/err.txt" || fail "$name ($backend): missing message '${path#err:}'"
      ;;
  esac
  if [ "$backend" != ir ] && [ "$rc" = 0 ] && [ "$backend" = simple-c -o "$backend" = irc1 ]; then
    cc -std=gnu11 -pthread -I"$here/../include" -fsyntax-only -x c "$tmp/out.txt" 2>"$tmp/cc.txt" \
      || fail "$name ($backend): output does not compile: $(head -1 "$tmp/cc.txt")"
  fi
  echo "PASS: $name ($backend)"
}

for backend in simple-c ir irc1; do
  check "no run-data" 0 single "$tmp/gen.b33" $backend
  check "generation recording" 0 gen "$tmp/gen.b33" $backend --run-data="$tmp/gen.json"
  check "two recordings" 0 gen "$tmp/gen.b33" $backend --run-data="$tmp/gen.json" --run-data="$tmp/gen2.json"
  check "old recording" 0 "note:lacks FirstInstructions" "$tmp/gen.b33" $backend --run-data="$tmp/old.json"
  check "old and new recordings" 2 "err:Incompatible run-data\|Multiple --run-data" "$tmp/gen.b33" $backend \
    --run-data="$tmp/old.json" --run-data="$tmp/gen.json"
  check "--no-gen" 0 "note:--no-gen" "$tmp/gen.b33" $backend --run-data="$tmp/gen.json" --no-gen
  check "--inline-str" 2 "err:--inline-str requires --extern-routines" "$tmp/gen.b33" $backend \
    --run-data="$tmp/gen.json" --inline-str="$tmp/none.txt"
  check "--code-at" 0 gen "$tmp/gen.b33" $backend --run-data="$tmp/gen.json" --code-at="$tmp/codeat.txt"
  check "--no-replacement-regions" 0 gen "$tmp/gen.b33" $backend --run-data="$tmp/gen.json" \
    --no-replacement-regions
  check "--replacement-min-bytes" 0 gen "$tmp/gen.b33" $backend --run-data="$tmp/gen.json" \
    --replacement-min-bytes=16
  check "--replacement-min-bytes, single-state" 0 "note:--replacement-\* options ignored" \
    "$tmp/gen.b33" $backend --run-data="$tmp/old.json" --replacement-min-bytes=16
  check "card recording" 0 gen "$tmp/lc.b33" $backend --run-data="$tmp/lc.json"
  check "--rom" 0 gen "$tmp/region.rom" $backend --rom --run-data="$tmp/region.json"
done

# The removed option names itself.
"$apple2tc" "$tmp/gen.b33" --simple-c --generation-local-validity --run-data="$tmp/gen.json" \
  >/dev/null 2>"$tmp/err.txt"
rc=$?
if [ "$rc" = 0 ] || ! grep -q -- "--generation-local-validity was removed" "$tmp/err.txt"; then
  fail "--generation-local-validity: exit $rc: $(head -1 "$tmp/err.txt")"
else
  echo "PASS: --generation-local-validity is an error naming the option"
fi
# --asm never uses generation output, with or without run-data.
"$apple2tc" "$tmp/gen.b33" --asm --run-data="$tmp/gen.json" >"$tmp/out.txt" 2>/dev/null \
  && ! grep -q "Generation-aware summary" "$tmp/out.txt" \
  && echo "PASS: --asm with run-data" || fail "--asm with run-data"

if [ "$failures" != 0 ]; then
  echo "$failures workflow matrix check(s) failed" >&2
  exit 1
fi
