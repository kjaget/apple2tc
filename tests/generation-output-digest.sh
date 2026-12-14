#!/bin/bash
# Print "<name> <sha256 of generated stdout> <exit code>" for a fixed set of
# generation runs. Used to check that generator changes do not alter output
# (see docs/plans/2026-12-12-replacement-regions-plan.md, Stage R0).
# Usage: generation-output-digest.sh <build-dir> [extra apple2tc args...]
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
a2run=$bin/tools/a2run/a2run
apple2tc=$bin/tools/apple2tc/apple2tc
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

digest() { # name, apple2tc args...
  local name=$1
  shift
  "$apple2tc" "$@" >"$tmp/out.c" 2>/dev/null
  local rc=$?
  echo "$name $(sha256sum <"$tmp/out.c" | cut -d' ' -f1) $rc"
}

# Fixtures from the cases table of generation-local-behavior-test.py.
for src in $(grep -o '"generation-[A-Za-z0-9-]*\.s"' "$here/generation-local-behavior-test.py" | tr -d '"'); do
  name=${src%.s}
  if [ ! -f "$here/$src" ]; then echo "SKIP $name"; continue; fi
  "$a6502" "$here/$src" "$tmp/$name.b33" >/dev/null 2>&1 &&
    "$a2run" "$tmp/$name.b33" --collect --limit=20 --frames=150 --out="$tmp/$name.json" >/dev/null 2>&1 ||
    { echo "SKIP $name"; continue; }
  digest "$name" "$tmp/$name.b33" --simple-c --run-data="$tmp/$name.json" "$@"
done

run_real() { # name, binary, run-data, extra...
  local name=$1 binary=$2 data=$3
  shift 3
  if [ -f "$binary" ] && [ -f "$data" ]; then
    digest "$name" "$binary" --simple-c --run-data="$data" "$@"
  else
    echo "SKIP $name"
  fi
}
run_real robotron-1 "$root/decoded/robotron/robotron2084.b33" "$root/decoded/robotron/robotron-1.json" "$@"
# The first 1024 generations of bolo-patched-3, regenerated into the scratch
# directory (the trimmed file itself is not kept in decoded/bolo/).
bolo_first=$tmp/bolo-patched-3-first1024.json
if [ -f "$root/decoded/bolo/bolo-patched-3.json" ] &&
   python3 "$root/tools/runtrim.py" -n 1024 --compact \
     "$root/decoded/bolo/bolo-patched-3.json" "$bolo_first" >/dev/null 2>&1; then
  digest bolo-patched-3-first1024 "$root/decoded/bolo/bolo-patched.b33" --simple-c --run-data="$bolo_first" "$@"
else
  echo "SKIP bolo-patched-3-first1024"
fi
run_real bolo_base "$root/decoded/bolo/bolo.b33" "$root/decoded/bolo/bolo_base.json" "$@"
