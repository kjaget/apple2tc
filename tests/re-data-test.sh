#!/bin/bash
# Tests of the P3 data tools in tools/re (reach/gaps fixes, coverage --rebuild,
# transforms, textfind, sigscan, valsearch, records, zpuse, fingerprint,
# view hgr, interp, tabfind, xref). Synthetic data only, except where a section
# says it reads ../dsk/dos33.dsk. No EOS files. Plan:
# docs/plans/2026-12-15-eos-p3-data-text-tables-plan.md
#
# Each task of the plan writes only between its own begin and end markers.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
re="$here/../tools/re"
dsk="$here/../dsk"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

# --- T2: reach bad paths, gaps --min-insns (begin) ---
# --- T2 (end) ---

# --- T3: coverage --rebuild, new claim sources (begin) ---
# --- T3 (end) ---

# --- T4: transforms (begin) ---
# --- T4 (end) ---

# --- T5: textfind (begin) ---
# --- T5 (end) ---

# --- T6: sigscan (begin) ---
# --- T6 (end) ---

# --- T7: valsearch (begin) ---
# --- T7 (end) ---

# --- T8: records (begin) ---
# --- T8 (end) ---

# --- T9: zpuse (begin) ---
# --- T9 (end) ---

# --- T10: fingerprint, view hgr (begin) ---
# --- T10 (end) ---

# --- T11: interp (begin) ---
# --- T11 (end) ---

# --- T12: provenance ram, tabfind (begin) ---
# --- T12 (end) ---

# --- T13: xref (begin) ---
# --- T13 (end) ---

echo "re-data-test: ok"
