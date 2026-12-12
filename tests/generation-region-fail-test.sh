#!/bin/bash
# Replacement-region generated code must refuse contents and PCs that no
# recorded version explains, and generation must not depend on the order of
# the --run-data files.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
cd "$(dirname "$0")"
tests=$PWD
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
a6502=$build/tools/a6502/a6502
a2run=$build/tools/a2run/a2run
apple2tc=$build/tools/apple2tc/apple2tc
args=(--generation-local-validity --replacement-regions --replacement-min-bytes=16)

$a6502 generation-region-overlay.s "$tmp/overlay.b33" >/dev/null
$a2run "$tmp/overlay.b33" --collect --limit=400 --frames=150 --out="$tmp/full.json" >/dev/null 2>&1
$apple2tc "$tmp/overlay.b33" --simple-c "${args[@]}" --run-data="$tmp/full.json" \
  >"$tmp/region-generated.c" 2>/dev/null

cc -std=c11 -I../include -I"$tmp" -c generation-region-fail-driver.c -o "$tmp/driver.o"
c++ "$tmp/driver.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
  -pthread -lm -o "$tmp/driver"

expect_failure() { # mode message
  if "$tmp/driver" "$1" >"$tmp/out.txt" 2>"$tmp/err.txt"; then
    echo "FAIL: $1 was accepted" >&2
    exit 1
  fi
  if ! grep -q "$2" "$tmp/err.txt"; then
    echo "FAIL: $1 did not report '$2':" >&2
    cat "$tmp/err.txt" >&2
    exit 1
  fi
  echo "PASS: region $1 fails closed"
}
expect_failure before-install "entered before installation"
expect_failure unknown-contents "Unknown replacement region contents"
expect_failure partial-copy "Unknown replacement region contents"
expect_failure unknown-pc "Unknown code address in region"

# Two sources, one of which stops before the restoration of overlay A: the
# output must not depend on the order of the arguments.
$a2run "$tmp/overlay.b33" --collect --limit=150 --frames=150 --out="$tmp/short.json" >/dev/null 2>&1
$apple2tc "$tmp/overlay.b33" --simple-c "${args[@]}" \
  --run-data="$tmp/full.json" --run-data="$tmp/short.json" >"$tmp/forward.c" 2>/dev/null
$apple2tc "$tmp/overlay.b33" --simple-c "${args[@]}" \
  --run-data="$tmp/short.json" --run-data="$tmp/full.json" >"$tmp/reverse.c" 2>/dev/null
cmp "$tmp/forward.c" "$tmp/reverse.c"
grep -q "replacement_regions=1 region_versions=2" "$tmp/forward.c"
echo "PASS: region output is independent of the --run-data order"
