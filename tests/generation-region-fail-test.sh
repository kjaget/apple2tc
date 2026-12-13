#!/bin/bash
# Replacement-region generated code must refuse contents and PCs that no
# recorded version explains, and generation must not depend on the order of
# the --run-data files.
set -euo pipefail

if [ "$#" -lt 1 ] || [ "$#" -gt 3 ]; then
  echo "Usage: $0 <build-dir> [simple-c|irc1 [opt]]" >&2
  exit 2
fi
backend=${2:-simple-c}
opt=${3:--O1}
case "$backend" in
  simple-c) emit=(--simple-c); cstd=-std=c11 ;;
  irc1) emit=(--irc1 "$opt"); cstd=-std=gnu11 ;;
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
args=(--generation-local-validity --replacement-regions --replacement-min-bytes=16)

$a6502 generation-region-overlay.s "$tmp/overlay.b33" >/dev/null
$a2run "$tmp/overlay.b33" --collect --limit=400 --frames=150 --out="$tmp/full.json" >/dev/null 2>&1
$apple2tc "$tmp/overlay.b33" "${emit[@]}" "${args[@]}" --run-data="$tmp/full.json" \
  >"$tmp/region-generated.c" 2>/dev/null

cc $cstd -pthread $([ "$backend" = irc1 ] && echo -DA2TC_IRC1) -I../include -I"$tmp" -c generation-region-fail-driver.c -o "$tmp/driver.o"
c++ "$tmp/driver.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
  -pthread -lm -o "$tmp/driver"

expect_failure() { # mode message
  if "$tmp/driver" "$1" >"$tmp/out.txt" 2>"$tmp/err.txt"; then
    echo "FAIL: $1 was accepted" >&2
    exit 1
  else
    status=$?
  fi
  if [ "$backend" = irc1 ] && [ "$status" = 77 ]; then
    # IR-C cannot be started at a chosen PC: the message must be in the output.
    if ! grep -q "$2" "$tmp/region-generated.c"; then
      echo "FAIL: $1: '$2' is not in the generated code" >&2
      exit 1
    fi
    echo "PASS: region $1 message is generated ($backend)"
    return
  fi
  if ! grep -q "$2" "$tmp/err.txt"; then
    echo "FAIL: $1 did not report '$2':" >&2
    cat "$tmp/err.txt" >&2
    exit 1
  fi
  echo "PASS: region $1 fails closed ($backend)"
}
expect_failure before-install "entered before installation"
expect_failure unknown-contents "Unknown replacement region contents"
expect_failure partial-copy "Unknown replacement region contents"
if [ "$backend" = simple-c ]; then
  expect_failure unknown-pc "Unknown code address in region"
else
  # IR only has edges to recorded targets, so a PC in the middle of an
  # instruction has no block to arrive at; the message exists only for a
  # recorded edge into a PC that a version does not own.
  echo "SKIP: region unknown-pc cannot occur in IR-C ($backend)"
fi

# Two sources, one of which stops before the restoration of overlay A: the
# output must not depend on the order of the arguments.
$a2run "$tmp/overlay.b33" --collect --limit=150 --frames=150 --out="$tmp/short.json" >/dev/null 2>&1
$apple2tc "$tmp/overlay.b33" "${emit[@]}" "${args[@]}" \
  --run-data="$tmp/full.json" --run-data="$tmp/short.json" >"$tmp/forward.c" 2>/dev/null
$apple2tc "$tmp/overlay.b33" "${emit[@]}" "${args[@]}" \
  --run-data="$tmp/short.json" --run-data="$tmp/full.json" >"$tmp/reverse.c" 2>/dev/null
cmp "$tmp/forward.c" "$tmp/reverse.c"
grep -q "replacement_regions=1 region_versions=2" "$tmp/forward.c"
echo "PASS: region output is independent of the --run-data order"
