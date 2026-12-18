#!/bin/bash
# Tests of tools/re/storewatch.py (P8 T3: probes on the store instructions that
# can reach given RAM ranges). Synthetic images built here, and dos33.dsk run
# with --access-map. Each section writes only in its own temporary directory.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
sw="$here/../tools/re/storewatch.py"
a2run=$build/tools/a2run/a2run
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
cd "$here"

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

# --- (a) synthetic image: one site of each family, one store out of range ---
# Ranges 0010-001F (starts below $0100, so zp families can reach it) and
# 0400-07FF. Opcodes: abs $0420, absx $0400,X, absy $0500,Y, indy (10),Y,
# indx (20,X), zp $10, zpx $10,X, zpy $10,Y; the last store, STA $9000, is
# outside both ranges and is no site.
python3 - "$tmp" <<'PY' || fail "could not build the synthetic image"
import os
import sys

work = os.path.join(sys.argv[1], 'syn')
os.makedirs(work)
ram = bytearray(65536)
acc = bytearray(65536)
code = {0x300: [0x8D, 0x20, 0x04],     # STA $0420
        0x303: [0x9D, 0x00, 0x04],     # STA $0400,X
        0x306: [0x99, 0x00, 0x05],     # STA $0500,Y
        0x309: [0x91, 0x10],           # STA (10),Y
        0x30B: [0x81, 0x20],           # STA (20,X)
        0x30D: [0x85, 0x10],           # STA $10
        0x30F: [0x95, 0x10],           # STA $10,X
        0x311: [0x96, 0x10],           # STX $10,Y
        0x313: [0x8D, 0x00, 0x90]}     # STA $9000, out of range
for start, data in code.items():
    ram[start:start + len(data)] = bytes(data)
    acc[start] = 1
for ext, data in (('ram', ram), ('lc', bytearray(16384)), ('acc', acc)):
    with open(os.path.join(work, 'syn1.' + ext), 'wb') as f:
        f.write(bytes(data))
PY

python3 "$sw" probe --work "$tmp/syn" --out "$tmp/out" --range 0010-001F --range 0400-07FF \
  --let a=a --when 'a != $00' --show a >"$tmp/probe.out" 2>"$tmp/probe.err" ||
  fail "probe of the synthetic image exited with status $?"
grep -qx 'abs 1' "$tmp/probe.err" && grep -qx 'zpy 1' "$tmp/probe.err" ||
  fail "per-family counts on stderr"

mkdir "$tmp/exp"
printf '0300\n' >"$tmp/exp/sites-abs.txt"
printf '0303\n' >"$tmp/exp/sites-absx.txt"
printf '0306\n' >"$tmp/exp/sites-absy.txt"
printf '0309\n' >"$tmp/exp/sites-indy.txt"
printf '030B\n' >"$tmp/exp/sites-indx.txt"
printf '030D\n' >"$tmp/exp/sites-zp.txt"
printf '030F\n' >"$tmp/exp/sites-zpx.txt"
printf '0311\n' >"$tmp/exp/sites-zpy.txt"
[ "$(ls "$tmp/out" | sort | tr '\n' ' ')" = \
  "sites-abs.txt sites-absx.txt sites-absy.txt sites-indx.txt sites-indy.txt sites-zp.txt sites-zpx.txt sites-zpy.txt storewatch.probe " ] ||
  fail "files written by probe: $(ls "$tmp/out" | tr '\n' ' ')"
for f in abs absx absy indy indx zp zpx zpy; do
  cmp -s "$tmp/exp/sites-$f.txt" "$tmp/out/sites-$f.txt" || fail "sites-$f.txt"
done

cat >"$tmp/expected.probe" <<'EOF'
# storewatch: ranges 0010-001F, 0400-07FF, 8 sites
probe w_abs(op = peek8(pc), ea = peek16(pc + 1), a = a) {
  if ((op == $8D || op == $8E || op == $8C || op == $EE || op == $CE || op == $0E || op == $4E || op == $2E || op == $6E) && ((ea >= $0010 && ea <= $001F) || (ea >= $0400 && ea <= $07FF)) && (a != $00)) {
    printf("W %04X %04X %X\n", pc, ea, a)
  }
}
install w_abs at @"sites-abs.txt"
probe w_absx(op = peek8(pc), ea = (peek16(pc + 1) + x) & $FFFF, a = a) {
  if ((op == $9D || op == $FE || op == $DE || op == $1E || op == $5E || op == $3E || op == $7E) && ((ea >= $0010 && ea <= $001F) || (ea >= $0400 && ea <= $07FF)) && (a != $00)) {
    printf("W %04X %04X %X\n", pc, ea, a)
  }
}
install w_absx at @"sites-absx.txt"
probe w_absy(op = peek8(pc), ea = (peek16(pc + 1) + y) & $FFFF, a = a) {
  if ((op == $99) && ((ea >= $0010 && ea <= $001F) || (ea >= $0400 && ea <= $07FF)) && (a != $00)) {
    printf("W %04X %04X %X\n", pc, ea, a)
  }
}
install w_absy at @"sites-absy.txt"
probe w_indy(op = peek8(pc), ea = ((peek8(peek8(pc + 1)) | (peek8((peek8(pc + 1) + 1) & $FF) << 8)) + y) & $FFFF, a = a) {
  if ((op == $91) && ((ea >= $0010 && ea <= $001F) || (ea >= $0400 && ea <= $07FF)) && (a != $00)) {
    printf("W %04X %04X %X\n", pc, ea, a)
  }
}
install w_indy at @"sites-indy.txt"
probe w_indx(op = peek8(pc), z = (peek8(pc + 1) + x) & $FF, ea = peek8(z) | (peek8((z + 1) & $FF) << 8), a = a) {
  if ((op == $81) && ((ea >= $0010 && ea <= $001F) || (ea >= $0400 && ea <= $07FF)) && (a != $00)) {
    printf("W %04X %04X %X\n", pc, ea, a)
  }
}
install w_indx at @"sites-indx.txt"
probe w_zp(op = peek8(pc), ea = peek8(pc + 1), a = a) {
  if ((op == $85 || op == $86 || op == $84 || op == $E6 || op == $C6 || op == $06 || op == $46 || op == $26 || op == $66) && ((ea >= $0010 && ea <= $001F) || (ea >= $0400 && ea <= $07FF)) && (a != $00)) {
    printf("W %04X %04X %X\n", pc, ea, a)
  }
}
install w_zp at @"sites-zp.txt"
probe w_zpx(op = peek8(pc), ea = (peek8(pc + 1) + x) & $FF, a = a) {
  if ((op == $95 || op == $94 || op == $F6 || op == $D6 || op == $16 || op == $56 || op == $36 || op == $76) && ((ea >= $0010 && ea <= $001F) || (ea >= $0400 && ea <= $07FF)) && (a != $00)) {
    printf("W %04X %04X %X\n", pc, ea, a)
  }
}
install w_zpx at @"sites-zpx.txt"
probe w_zpy(op = peek8(pc), ea = (peek8(pc + 1) + y) & $FF, a = a) {
  if ((op == $96) && ((ea >= $0010 && ea <= $001F) || (ea >= $0400 && ea <= $07FF)) && (a != $00)) {
    printf("W %04X %04X %X\n", pc, ea, a)
  }
}
install w_zpy at @"sites-zpy.txt"
EOF
cmp -s "$tmp/expected.probe" "$tmp/out/storewatch.probe" || {
  diff "$tmp/expected.probe" "$tmp/out/storewatch.probe" >&2 || true
  fail "storewatch.probe text differs"
}

# A range that only the out-of-range store reaches: its abs site is the one
# new site, and no absy site appears (its operand $0500 + 255 does not reach $9000).
python3 "$sw" probe --work "$tmp/syn" --out "$tmp/out9" --range 9000-9000 2>/dev/null ||
  fail "probe with range 9000-9000"
[ "$(cat "$tmp/out9/sites-abs.txt")" = "0313" ] || fail "abs site for the out-of-range store"
[ ! -e "$tmp/out9/sites-absy.txt" ] || fail "absy site without reach"

# summary: W lines only, shown columns in probe order, one row per (pc, values).
printf '%s\n' \
  'W 0300 0420 0' \
  'W 0300 0420 5' \
  'W 0303 0400 5' \
  'other line, ignored' >"$tmp/logA.txt"
printf '%s\n' \
  'W 0300 0420 5' \
  'W 0300 0421 5' >"$tmp/logB.txt"
printf '%s\n' \
  'pc	a	count	ea_min	ea_max	logs' \
  '0300	0	1	0420	0420	1' \
  '0300	5	3	0420	0421	2' \
  '0303	5	1	0400	0400	1' >"$tmp/sum.expected"
python3 "$sw" summary --show a "$tmp/logA.txt" "$tmp/logB.txt" >"$tmp/sum.out" ||
  fail "summary exited with status $?"
cmp -s "$tmp/sum.expected" "$tmp/sum.out" || {
  diff "$tmp/sum.expected" "$tmp/sum.out" >&2 || true
  fail "summary TSV differs"
}
set +e
python3 "$sw" summary "$tmp/logA.txt" >/dev/null 2>&1
status=$?
set -e
[ "$status" -eq 2 ] || fail "summary without --show: exit status $status, expected 2"

# --- (b) dos33.dsk: stores into $0400-$07FF while DOS runs ---
# Snapshot at frame 299 of a 300-frame run, with --access-map. The probe
# compiles, each run prints W lines, every effective address is in the range,
# and the summary of two runs is the same whatever the order.
mkdir "$tmp/d33"
printf '299\n' >"$tmp/frames.txt"
"$a2run" --disk1=../dsk/dos33.dsk --frames=300 --snapshot-frames="$tmp/frames.txt" \
  --snapshot-dir="$tmp/d33" --access-map >/dev/null 2>"$tmp/a2run.err" ||
  fail "a2run --access-map exited with status $?"
python3 "$sw" probe --work "$tmp/d33" --out "$tmp/o33" --range 0400-07FF --show a \
  2>/dev/null || fail "probe of the dos33.dsk snapshot"
"$a2run" --disk1=../dsk/dos33.dsk --frames=300 --probe="$tmp/o33/storewatch.probe" \
  --probe-dump >/dev/null 2>&1 || fail "the probe does not compile"
"$a2run" --disk1=../dsk/dos33.dsk --frames=300 --probe="$tmp/o33/storewatch.probe" \
  --probe-out="$tmp/run1.txt" >/dev/null 2>&1 || fail "first run exited with status $?"
"$a2run" --disk1=../dsk/dos33.dsk --frames=300 --probe="$tmp/o33/storewatch.probe" \
  --probe-out="$tmp/run2.txt" >/dev/null 2>&1 || fail "second run exited with status $?"
count=$(grep -c '^W ' "$tmp/run1.txt" || true)
[ "$count" -ge 1 ] || fail "no W lines in the dos33.dsk run"
bad=$(awk '$1 == "W" && ($3 < "0400" || $3 > "07FF")' "$tmp/run1.txt" | wc -l)
[ "$bad" -eq 0 ] || fail "$bad W lines with an address outside 0400-07FF"
python3 "$sw" summary --show a "$tmp/run1.txt" "$tmp/run2.txt" >"$tmp/d1.tsv" ||
  fail "summary of two runs"
python3 "$sw" summary --show a "$tmp/run2.txt" "$tmp/run1.txt" >"$tmp/d2.tsv" ||
  fail "summary of two runs, reversed"
cmp -s "$tmp/d1.tsv" "$tmp/d2.tsv" || fail "summary of two runs is not the same"

# --- (c) more sites than the probe limit: exit 2 ---
# 8192 zp stores (opcode $85 with the X flag) are the most that fit; one more
# is over the limit and writes nothing. Range 0010-001F starts below $0100.
python3 - "$tmp" <<'PY' || fail "could not build the limit images"
import os
import sys

for name, count in (('lim-ok', 8192), ('lim-over', 8193)):
    work = os.path.join(sys.argv[1], name)
    os.makedirs(work)
    ram = bytearray(65536)
    acc = bytearray(65536)
    for i in range(count):
        ram[0x1000 + i] = 0x85
        acc[0x1000 + i] = 1
    for ext, data in (('ram', ram), ('lc', bytearray(16384)), ('acc', acc)):
        with open(os.path.join(work, 'lim.' + ext), 'wb') as f:
            f.write(bytes(data))
PY
python3 "$sw" probe --work "$tmp/lim-ok" --out "$tmp/lim-ok-out" --range 0010-001F \
  2>/dev/null || fail "8192 sites should be accepted"
[ "$(wc -l <"$tmp/lim-ok-out/sites-zp.txt")" -eq 8192 ] || fail "8192 zp sites were not written"
set +e
python3 "$sw" probe --work "$tmp/lim-over" --out "$tmp/lim-over-out" --range 0010-001F \
  2>/dev/null
status=$?
set -e
[ "$status" -eq 2 ] || fail "8193 sites: exit status $status, expected 2"
[ ! -e "$tmp/lim-over-out" ] || fail "8193 sites wrote output"

echo "re-storewatch-test: ok ($count W lines in the dos33.dsk run)"
