#!/bin/bash
# Print "<name> <sha256 of generated stdout> <exit code>" for a fixed set of
# IR and IR-C generation runs. Used to check that generator changes do not
# alter single-state output (docs/plans/2026-12-13-ir-generation-plan.md,
# Stage I0, rule 2).
# Usage: ir-output-digest.sh <build-dir> [extra apple2tc args...]
set -u
if [ -z "${1:-}" ]; then
  echo "Usage: $0 <build-dir> [apple2tc args...]" >&2
  exit 1
fi
bin=$(cd "$1" && pwd)
shift
here=$(cd "$(dirname "$0")" && pwd)
root=$(dirname "$here")
a6502=$bin/tools/a6502/a6502
apple2tc=$bin/tools/apple2tc/apple2tc
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

digest() { # name, apple2tc args...
  local name=$1
  shift
  "$apple2tc" "$@" >"$tmp/out.txt" 2>/dev/null
  local rc=$?
  echo "$name $(sha256sum <"$tmp/out.txt" | cut -d' ' -f1) $rc"
}

assemble() { # source-in-tests, out.b33 ; returns non-zero if missing
  [ -f "$here/$1" ] && "$a6502" "$here/$1" "$2" >/dev/null 2>&1
}

# Fixtures with .ir baselines in run-tests.sh, with the arguments used there.
fixture() { # name, extra args (after the binary)
  local name=$1
  shift
  if assemble "$name.s" "$tmp/$name.b33"; then
    digest "ir-$name" "$tmp/$name.b33" "$@" "${EXTRA[@]}"
  else
    echo "SKIP ir-$name"
  fi
}
EXTRA=("$@")
for f in trees trees1 ands func phapla stackmerge callcycle; do
  fixture "$f" -O3 --ir
done
fixture subs --run-data="$here/dclear.json" -O3 --ir
fixture codeat --code-at="$here/codeat.txt" -O3 --ir
fixture selfmod-overlap -O3 --ir
fixture retpoint --code-at="$here/retpoint.txt" -O3 --ir
fixture altexit -O3 --ir --ret-addr --alt-exit
fixture inlinestr -O3 --ir --ret-addr --extern-routines="$here/inlinestr.externs" \
  --inline-str="$here/inlinestr.txt"
fixture pruneret --run-data="$here/pruneret.json" -O3 --ir \
  --extern-routines="$here/pruneret.externs" --prune-returns

# Generator commands of the IR-C runtime tests in run-tests.sh.
fixture ir-observed --irc1 -O3 --run-data="$here/ir-observed.json"
fixture ir-wrap --irc1 -O3 --run-data="$here/ir-wrap.json"
fixture ir-interrupt-static --irc1 -O3 --code-at="$here/ir-interrupt-static.txt"
if assemble language-card-ir.s "$tmp/language-card-ir.b33"; then
  echo '{"LanguageCardStart": "power-on", "FirstInstructions": [], "BranchTargets": [], "generations": []}' \
    >"$tmp/language-card-ir.json"
  digest language-card-ir "$tmp/language-card-ir.b33" --irc1 -O3 \
    --run-data="$tmp/language-card-ir.json" "$@"
  digest language-card-ir-notrees "$tmp/language-card-ir.b33" --irc1 -O3 \
    --run-data="$tmp/language-card-ir.json" --no-ir-trees "$@"
else
  echo "SKIP language-card-ir"
fi

# Decoded examples (commands of their decompile.sh scripts).
run_real() { # name, dir, args... (paths relative to the example directory)
  local name=$1 dir=$2
  shift 2
  if (cd "$dir" && "$apple2tc" "$@" "${EXTRA[@]}" >"$tmp/out.txt" 2>/dev/null); then
    echo "$name $(sha256sum <"$tmp/out.txt" | cut -d' ' -f1) 0"
  else
    echo "$name $(sha256sum <"$tmp/out.txt" | cut -d' ' -f1) FAIL-or-missing"
  fi
}
run_real rom-irc1 "$root/decoded/rom" --rom apple2plus.rom --run-data=run.json --irc1 -O3 --ret-addr
run_real robotron-irc1 "$root/decoded/robotron" robotron2084.b33 --run-data=robotron.json \
  -O3 --irc1 --ret-addr
sb=$root/decoded/snake-byte/testdata
run_real snake-byte-irc1 "$sb" snake-byte.b33 --run-data=snake-byte.json \
  --code-at=code-at.txt -O3 --irc1 --ret-addr
run_real snake-byte-ext "$sb" snake-byte.b33 --run-data=snake-byte.json \
  --code-at=code-at.txt -O3 --irc1 --ret-addr --extern-routines=rom.externs \
  --inline-str=inline-str.txt --alt-exit --prune-returns
run_real snake-byte-easy-ext "$sb" snake-byte-easy.b33 --run-data=snake-byte.json \
  --code-at=code-at.txt -O3 --irc1 --ret-addr --extern-routines=rom.externs \
  --inline-str=inline-str.txt --alt-exit --prune-returns
