#!/bin/bash

set -euo pipefail

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
  echo "Usage: $0 <build-dir> [output-dir]" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
cd "$(dirname "$0")"
repo=$(cd .. && pwd)
output=${2:-/tmp/apple2tc-runtime-matrix}
mkdir -p "$output"

apple2tc=$build/tools/apple2tc/apple2tc
code_at=$repo/decoded/bolo/bolo-1-code-at.txt
b33=$repo/decoded/bolo/bolo-patched.b33

if [ ! -x "$apple2tc" ]; then
  echo "Error: apple2tc binary not found: $apple2tc" >&2
  exit 2
fi

run_case() {
  local name=$1
  shift
  local c=$output/$name.c
  local err=$output/$name.err
  if [ "${RUNTIME_TIMING:-0}" = "1" ]; then
    export A2TC_TIMING=1
  else
    unset A2TC_TIMING
  fi
  /usr/bin/time -v "$apple2tc" --simple-c --generation-local-validity \
    --code-at="$code_at" "$@" "$b33" >"$c" 2>"$err"
  local digest
  digest=$(sha256sum "$c" | awk '{print $1}')
  local elapsed
  elapsed=$(grep 'Elapsed (wall clock) time' "$err" |
    sed 's/.*(h:mm:ss or m:ss):[[:space:]]*//')
  local rss
  rss=$(grep 'Maximum resident set size' "$err" | awk '{print $NF}')
  local summary
  summary=$(grep '^// Generation-aware summary:' "$c" || true)
  printf '%s\twall=%s\trss_kb=%s\tbytes=%s\tsha256=%s\tunsupported=%s\t%s\n' \
    "$name" "${elapsed:-unknown}" "${rss:-unknown}" "$(stat -c '%s' "$c")" "$digest" \
    "$(grep -c 'Unsupported local generation at' "$err" || true)" "$summary"
  case "$name" in
    one256)
      [ "$digest" = "13900ce641a1a12b31807562b433be4df6c6d7df2601f4d52bf6fb0f6aa71031" ] ||
        { echo "FAIL: unexpected one256 digest: $digest" >&2; exit 1; }
      ;;
    first2048)
      [ "$digest" = "fa8df6f8dd9739f67052338369fe89d8b832454053365e165a351da51a1e6b53" ] ||
        { echo "FAIL: unexpected first2048 digest: $digest" >&2; exit 1; }
      ;;
    exploration)
      [ "$digest" = "0cfb395d8cc9969b68c7137f4114857be52e8106b71305c77cd19fb0ae116ab3" ] ||
        { echo "FAIL: unexpected exploration digest: $digest" >&2; exit 1; }
      ;;
    three256)
      [ "$digest" = "35a8dadfe47bae94368f60b02de5cd6e92c8b1eead1ce0f03a67a7fbc5de78a6" ] ||
        { echo "FAIL: unexpected three256 digest: $digest" >&2; exit 1; }
      ;;
    four-source)
      [ "$digest" = "2c62bdf4a711153e5a06239092aa2c8b394151902fabc7d1063f5700601c5369" ] ||
        { echo "FAIL: unexpected four-source digest: $digest" >&2; exit 1; }
      ;;
  esac
}

run_case one256 --run-data="$repo/decoded/bolo/bolo-patched-3-first256.json"
run_case three256 \
  --run-data="$repo/decoded/bolo/bolo-patched-3-first256.json" \
  --run-data="$repo/decoded/bolo/bolo-patched-4-first256.json" \
  --run-data="$repo/decoded/bolo/bolo-patched-5-12-first256.json"
run_case first2048 --run-data="$repo/decoded/bolo/bolo-patched-3-first2048.json"
run_case exploration \
  --run-data="$repo/decoded/bolo/exploration-20261211-072523-259895/run-000-digits-07-all-keys.json"
run_case four-source \
  --run-data="$repo/decoded/bolo/bolo-patched-3-first256.json" \
  --run-data="$repo/decoded/bolo/bolo-patched-4-first256.json" \
  --run-data="$repo/decoded/bolo/bolo-patched-5-12-first256.json" \
  --run-data="$repo/decoded/bolo/exploration-20261211-072523-259895/run-000-digits-07-all-keys.json"

four_forward=$output/four-source.c
four_reversed=$output/four-source-reversed.c
/usr/bin/time -v "$apple2tc" --simple-c --generation-local-validity \
  --code-at="$code_at" \
  --run-data="$repo/decoded/bolo/exploration-20261211-072523-259895/run-000-digits-07-all-keys.json" \
  --run-data="$repo/decoded/bolo/bolo-patched-5-12-first256.json" \
  --run-data="$repo/decoded/bolo/bolo-patched-4-first256.json" \
  --run-data="$repo/decoded/bolo/bolo-patched-3-first256.json" \
  "$b33" >"$four_reversed" 2>"$output/four-source-reversed.err"
cmp "$four_forward" "$four_reversed"

if [ "${RUNTIME_LONG:-0}" = "1" ]; then
  first8000_json=$output/first8000-compact.json
  full_json=$output/full-compact.json
  python3 "$repo/tools/runtrim.py" --compact \
    "$repo/decoded/bolo/bolo-patched-3-first8000.json" "$first8000_json"
  python3 "$repo/tools/runtrim.py" --compact \
    "$repo/decoded/bolo/bolo-patched-3.json" "$full_json"
  run_case first8000-compact --run-data="$first8000_json"
  run_case compact-full --run-data="$full_json"
  case "$(sha256sum "$output/first8000-compact.c" | awk '{print $1}')" in
    d4850bafe78b5fc9c7fa1f9f05bc16458eb5d8dc57b3db1a3a6d7db319d65f3e) ;;
    *) echo "FAIL: unexpected first8000 compact digest" >&2; exit 1 ;;
  esac
  case "$(sha256sum "$output/compact-full.c" | awk '{print $1}')" in
    dafa7c7ac2820a44b498562bb8d423e7812a578f2a8087c1dfbb46d33b2e525d) ;;
    *) echo "FAIL: unexpected compact-full digest" >&2; exit 1 ;;
  esac
fi
