#!/bin/bash
# --access-map checks (P2 T2): the .acc file that each --snapshot-frames
# snapshot writes beside .ram, .lc and .regs; the flags a small program must
# produce; the rule that flags cover one interval; and that observing the run
# does not change it (the frame hashes are the same with and without the map).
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

# The program. The pointer for JMP (abs) is at $0380: the code is 58 bytes
# from $0300, so a pointer at $0310 would lie inside it and be overwritten by
# the program's own stores.
#
# The soft switches (lib/a2io/language_card.c): $C083 is read RAM, bank 2, and
# the second access in a row enables writes.
cat >"$tmp/acc.s" <<'EOF'
        org     $300
        lda     #$00
        sta     $80
        lda     #$22
        sta     $81
        lda     #<tgt
        sta     $0380
        lda     #>tgt
        sta     $0381
        lda     $2000
        sta     $2001
        ldx     #3
        lda     $2100,x
        ldy     #5
        lda     ($80),y
        jmp     ($0380)
tgt     lda     $C083
        lda     $C083
        lda     #$EA
        sta     $D100
        lda     #$60
        sta     $D101
        jsr     $D100
lp      jmp     lp
EOF
"$a6502" "$tmp/acc.s" "$tmp/acc.b33" >/dev/null

# The program is at $0300-$0339 and its loop is `lp` at $0337 (the listing of
# the code above, as a6502 prints it).
printf '20\n40\n' >"$tmp/frames.txt"
mkdir "$tmp/snap1"
"$a2run" "$tmp/acc.b33" --frames=50 --hash-frames="$tmp/h1" \
  --snapshot-frames="$tmp/frames.txt" --snapshot-dir="$tmp/snap1" --access-map \
  >/dev/null 2>"$tmp/err1" || fail "a2run --access-map exited with status $?"

# 1. Each snapshot has a .acc of 65,536 bytes, beside the other three files.
for n in 00000020 00000040; do
  for ext in ram lc regs acc; do
    [ -f "$tmp/snap1/$n.$ext" ] || fail "missing $tmp/snap1/$n.$ext"
  done
  [ "$(stat -c %s "$tmp/snap1/$n.acc")" -eq 65536 ] || fail "$n.acc is not 65536 bytes"
done

# 2-4. The flags. Bit values: X=1 opcode fetched, R=2 read, W=4 written, B=8
# base of an indexed access.
python3 - "$tmp/snap1" <<'PY' || fail "access flags"
import pathlib
import sys

X, R, W, B = 1, 2, 4, 8
d = pathlib.Path(sys.argv[1])
a = (d / "00000020.acc").read_bytes()
b = (d / "00000040.acc").read_bytes()


def need(flags, index, bits, what):
    if flags[index] & bits != bits:
        raise SystemExit(f"FAIL: {what}: index {index:#06x} has {flags[index]:#04x}")


# Frame 20 covers the interval from power-on, so it includes the ROM boot and
# the whole program, which has run to its loop by then.
#
# The program's code, as a6502 lists it.
need(a, 0x0300, X, "opcode of lda #$00 at $0300")
need(a, 0x0302, X, "opcode of sta $80 at $0302")
need(a, 0x0337, X, "opcode of the loop at $0337")
# lda $2000 reads $2000; sta $2001 writes $2001.
need(a, 0x2000, R, "lda $2000")
need(a, 0x2001, W, "sta $2001")
# lda $2100,x with X=3: the base $2100 is B, the address read is $2103.
need(a, 0x2100, B, "base of lda $2100,x")
need(a, 0x2103, R, "effective address of lda $2100,x")
# lda ($80),y: the pointer bytes $80 and $81 are read, and the address $2205
# (pointer $2200 plus Y=5) is read.
need(a, 0x0080, R, "zero-page pointer low byte of (zp),y")
need(a, 0x0081, R, "zero-page pointer high byte of (zp),y")
need(a, 0x2205, R, "effective address of (zp),y")
# jmp ($0380) reads its pointer bytes.
need(a, 0x0380, R, "jmp ($0380) pointer low byte")
need(a, 0x0381, R, "jmp ($0380) pointer high byte")
# Bank 2 (language card): index 0xC000 + 0x1000 + offset, offset $100 and $101.
# The NOP at $D100 is fetched (X), and was stored by sta $D100 (W); the RTS at
# $D101 is fetched and stored by sta $D101.
need(a, 0xC000 + 0x1000 + 0x100, X | W, "bank 2 $D100: executed and written")
need(a, 0xC000 + 0x1000 + 0x101, X | W, "bank 2 $D101: executed and written")

# A byte that is only an operand is not flagged: $0301 is the operand of
# lda #$00.
if a[0x0301] != 0:
    raise SystemExit(f"FAIL: operand byte $0301 flagged {a[0x0301]:#04x}")

# Frame 40: the interval is only the loop. The only flag left is the opcode of
# jmp lp at $0337; the earlier flags are gone (the flags cover one interval).
flagged = [i for i, v in enumerate(b) if v]
if flagged != [0x0337] or b[0x0337] != X:
    raise SystemExit(f"FAIL: frame 40 flags are {[hex(i) for i in flagged]}")
PY

# 5. Two runs give byte-identical .acc files.
mkdir "$tmp/snap2"
"$a2run" "$tmp/acc.b33" --frames=50 --hash-frames="$tmp/h2" \
  --snapshot-frames="$tmp/frames.txt" --snapshot-dir="$tmp/snap2" --access-map \
  >/dev/null 2>&1
for n in 00000020 00000040; do
  cmp -s "$tmp/snap1/$n.acc" "$tmp/snap2/$n.acc" || fail "two runs differ in $n.acc"
done

# 6. Observing does not change the run: the frame hashes match a run with no
# access map and no snapshots.
"$a2run" "$tmp/acc.b33" --frames=50 --hash-frames="$tmp/h0" >/dev/null 2>&1
cmp -s "$tmp/h0" "$tmp/h1" || fail "frame hashes change with --access-map"

# 7. The .regs and other files are still written as before (the .acc is the
# only addition): the .regs of frame 40 names its frame.
grep -qx 'frame 40' "$tmp/snap1/00000040.regs" || fail "00000040.regs has no 'frame 40'"

# 8. --access-map without --snapshot-frames is an error with status 2.
set +e
"$a2run" "$tmp/acc.b33" --frames=5 --access-map >/dev/null 2>"$tmp/err8"
status=$?
set -e
[ "$status" -eq 2 ] || fail "--access-map alone exited with $status, expected 2"
grep -q -- "--access-map requires --snapshot-frames" "$tmp/err8" ||
  fail "no '--access-map requires --snapshot-frames' message"

echo "access-map-test: ok"
