#!/bin/bash
# --snapshot-frames / --snapshot-dir checks (P1 T2): the three files per frame,
# their contents, the agreement with --hash-frames, and the error paths.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
cd "$(dirname "$0")"
a6502=$build/tools/a6502/a6502
a2run=$build/tools/a2run/a2run
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

# A program that fills the three language-card stores with known bytes, then
# writes a main-RAM marker and loops at $0300-$0322.
#
# The soft switches (checked against lib/a2io/language_card.c): $C083 is read
# RAM, write enabled, bank 2; $C08B is the same for bank 1. Two accesses are
# needed for the write enable.
#
# Timing: the program is entered with --from-rom, which runs the BASIC ROM
# boot first. It is in its loop by frame 12. The plan said --frames=10 with
# snapshots at 3 and 8; those frames come before the program starts, so the
# checks use frame 20 instead (see the plan's Results section).
printf '        org     $300\n        lda     $C083\n        lda     $C083\n        lda     #$B2\n        sta     $D000\n        lda     $C08B\n        lda     $C08B\n        lda     #$B1\n        sta     $D000\n        lda     #$A5\n        sta     $E000\n        lda     #$5A\n        sta     $0500\nloop    jmp     loop\n' >"$tmp/lc.s"
"$a6502" "$tmp/lc.s" "$tmp/lc.b33" >/dev/null

printf '3\n20\n' >"$tmp/frames.txt"
mkdir "$tmp/snap1"
"$a2run" "$tmp/lc.b33" --from-rom --frames=30 --hash-frames="$tmp/h1" \
  --snapshot-frames="$tmp/frames.txt" --snapshot-dir="$tmp/snap1" >/dev/null 2>"$tmp/err1" ||
  fail "a2run with --snapshot-frames exited with status $?"

# 1. Six files exist.
for n in 00000003 00000020; do
  for ext in ram lc regs; do
    [ -f "$tmp/snap1/$n.$ext" ] || fail "missing $tmp/snap1/$n.$ext"
  done
done

# 2-3. Sizes and contents at frame 20.
python3 - "$tmp/snap1" <<'PY' || fail "snapshot contents"
import pathlib
import sys

d = pathlib.Path(sys.argv[1])
ram = (d / "00000020.ram").read_bytes()
lc = (d / "00000020.lc").read_bytes()
assert len(ram) == 65536, len(ram)
assert len(lc) == 16384, len(lc)
assert lc[0] == 0xB1, hex(lc[0])          # bank 1, $D000
assert lc[4096] == 0xB2, hex(lc[4096])    # bank 2, $D000
assert lc[8192] == 0xA5, hex(lc[8192])    # high, $E000
assert ram[0x0500] == 0x5A, hex(ram[0x0500])
PY

# 4. The .regs lines.
regs=$tmp/snap1/00000020.regs
grep -qx 'frame 20' "$regs" || fail "00000020.regs has no 'frame 20'"
grep -qx 'lc_bank 1' "$regs" || fail "00000020.regs has no 'lc_bank 1'"
grep -qx 'lc_write 1' "$regs" || fail "00000020.regs has no 'lc_write 1'"
pc=$(awk '$1 == "pc" { print $2 }' "$regs")
[ "$((16#$pc))" -ge $((16#0300)) ] && [ "$((16#$pc))" -le $((16#0320)) ] ||
  fail "pc $pc is not in the loop 0300-0320"

# 5. The cycles line equals the cycle field of frame 20's --hash-frames line.
# Lines are numbered by their first field, not by position.
cycles=$(awk '$1 == "cycles" { print $2 }' "$regs")
hash_cycles=$(awk '$1 == 20 { print $2 }' "$tmp/h1")
[ -n "$hash_cycles" ] || fail "no frame 20 in the hash file"
[ "$cycles" = "$hash_cycles" ] ||
  fail "regs cycles $cycles differ from hash-frames cycles $hash_cycles"

# 6. Two runs give byte-identical files.
mkdir "$tmp/snap2"
"$a2run" "$tmp/lc.b33" --from-rom --frames=30 --hash-frames="$tmp/h2" \
  --snapshot-frames="$tmp/frames.txt" --snapshot-dir="$tmp/snap2" >/dev/null 2>&1
for f in "$tmp"/snap1/*; do
  cmp -s "$f" "$tmp/snap2/$(basename "$f")" || fail "two runs differ in $(basename "$f")"
done

# 7-8. Option errors.
set +e
"$a2run" "$tmp/lc.b33" --frames=5 --snapshot-frames="$tmp/frames.txt" >/dev/null 2>"$tmp/err7"
status=$?
set -e
[ "$status" -eq 2 ] || fail "--snapshot-frames without --snapshot-dir exited with $status, expected 2"
grep -q "must be given together" "$tmp/err7" || fail "no 'must be given together' message"

printf '999999\n' >"$tmp/far.txt"
mkdir "$tmp/snap8"
"$a2run" "$tmp/lc.b33" --from-rom --frames=30 --snapshot-frames="$tmp/far.txt" \
  --snapshot-dir="$tmp/snap8" >/dev/null 2>"$tmp/err8" ||
  fail "an unreached frame changed the exit status"
grep -q "was never reached" "$tmp/err8" || fail "no 'was never reached' message"

echo "snapshot-frames-test: ok"
