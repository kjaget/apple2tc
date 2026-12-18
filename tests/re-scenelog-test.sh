#!/bin/bash
# Test of tools/re/scenelog.py: decode of probe logs against a spec, scenes cut
# at the key rows, and segment. Synthetic spec and logs built here; no game data,
# no emulator and no build. The build directory argument is optional and unused,
# so the script runs the same as the other re-*-test.sh files.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
repo="$here/.."
sl="$repo/tools/re/scenelog.py"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() { echo "FAIL: $*" >&2; exit 1; }

# Expected files are written with ~ for a tab, and turned into tabs here.
tab() { tr '~' '\t'; }

# HEX20 (20 digits) and HEX80 (80 digits): the given digits, then zeros.
p20() { printf '%-20s' "$1" | tr ' ' 0; }
p80() { printf '%-80s' "$1" | tr ' ' 0; }
x40=$(printf '78%.0s' $(seq 40))

# The spec: one row of each kind, and of each operand type (u8, x8, u16, a16,
# u16be, u32be).
cat > "$tmp/spec.tsv" <<'EOF'
op	name	kind	args	confidence	evidence	comment
20	SET_PAGE	screen	page:x8	observed	test	-
30	DRAW_AT	draw	x:u8,y:u8	observed	test	-
31	BEEP	sound	pitch:u16	observed	test	-
32	SHOW_NUM	number	val:u32be	observed	test	-
33	JUMP_ROUTINE	control	target:a16	observed	test	-
34	PICK	slot	slot:u16be	observed	test	-
35	SHOW_STR	text	ptr:a16	observed	test	-
EOF

# Log A: every line kind, an op not in the spec (FF), a string with " and \, a
# high-bit byte (8D), a string of len 45 (40 bytes shown), an unknown tag, a
# comment, an empty segment (after key 2), and a screen call that is not 0 in
# segment 3.
{
  echo "# a comment"
  echo "O 0 1 100 0 0800 $(p20 2001)"
  echo "O 0 2 110 0 0803 $(p20 30050A)"
  echo "O 0 3 120 0 0806 $(p20 310201)"
  echo "T 0 4 130 3 4 5 $(p80 4849225C8D)"
  echo "S 0 5 140 1 0C 2A"
  echo "O 0 6 150 0 0900 $(p20 FF01)"
  echo "O 0 7 160 0 0A00 $(p20 3200000100)"
  echo "H 0 8 170 frame_end n=3 flag=ok"
  echo "O 0 9 180 0 0A10 $(p20 340102)"
  echo "O 0 9 190 0 0A12 $(p20 351234)"
  echo "Z unknown tag"
  echo "C 1 52 93A0"
  echo "O 11 20 1200 0 0800 $(p20 2000)"
  echo "O 11 21 1210 0 0800 $(p20 2002)"
  echo "T 11 22 1220 1 2 45 $(p80 "$x40")"
  echo "S 11 23 1230 2 0D 1F"
  echo "C 2 12 2000"
  echo "C 3 13 0000"
  echo "O 14 30 1300 0 0800 $(p20 2003)"
  echo "O 14 31 1310 0 0800 $(p20 300102)"
} > "$tmp/logA.txt"

# Log B: its segment 1 has the same calls and args as log A's segment 1, so the
# two runs share a scene. Its segments 0 and 2 are its own.
{
  echo "O 0 1 100 0 0800 $(p20 300708)"
  echo "C 1 4 0100"
  echo "O 5 20 1200 0 0800 $(p20 2000)"
  echo "O 5 21 1210 0 0800 $(p20 2002)"
  echo "T 5 22 1220 1 2 45 $(p80 "$x40")"
  echo "S 5 23 1230 2 0D 1F"
  echo "C 2 6 0200"
  echo "O 7 30 1300 0 0800 $(p20 351234)"
  echo "C 3 8 0300"
} > "$tmp/logB.txt"

# decode: the rows of log A, and the stderr counts.
python3 "$sl" decode --spec "$tmp/spec.tsv" "$tmp/logA.txt" > "$tmp/A.decoded" 2> "$tmp/A.err"
tab > "$tmp/A.expected" <<'EOF'
polls~frame~cycles~depth~call~args
0~1~100~0~SET_PAGE~page=01
0~2~110~0~DRAW_AT~x=5 y=10
0~3~120~0~BEEP~pitch=258
0~4~130~-~text~x=3 y=4 s="HI\"\\\x8D"
0~5~140~-~select~slot=1 cell=0C op=2A
0~7~160~0~SHOW_NUM~val=256
0~8~170~-~frame_end~n=3 flag=ok
0~9~180~0~PICK~slot=258
0~9~190~0~SHOW_STR~ptr=3412
52~-~-~-~key~n=1 pc=93A0
11~20~1200~0~SET_PAGE~page=00
11~21~1210~0~SET_PAGE~page=02
11~22~1220~-~text~x=1 y=2 s="xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"...
11~23~1230~-~select~slot=2 cell=0D op=1F
12~-~-~-~key~n=2 pc=2000
13~-~-~-~key~n=3 pc=0000
14~30~1300~0~SET_PAGE~page=03
14~31~1310~0~DRAW_AT~x=1 y=2
EOF
diff "$tmp/A.expected" "$tmp/A.decoded" || fail "decode of log A"
printf '%s\n' 'scenelog: dropped 1 O lines for ops not in the spec' \
  'scenelog: ignored 2 other lines' > "$tmp/A.err.expected"
diff "$tmp/A.err.expected" "$tmp/A.err" || fail "decode stderr counts"

python3 "$sl" decode --spec "$tmp/spec.tsv" "$tmp/logB.txt" > "$tmp/B.decoded" 2>/dev/null

# segment: segment 1 of A (with its key), segment 2 of A (its key only), and
# segment 9 is out of range (exit 2).
python3 "$sl" segment "$tmp/A.decoded" 1 > "$tmp/seg1.out"
tab > "$tmp/seg1.expected" <<'EOF'
polls~frame~cycles~depth~call~args
52~-~-~-~key~n=1 pc=93A0
11~20~1200~0~SET_PAGE~page=00
11~21~1210~0~SET_PAGE~page=02
11~22~1220~-~text~x=1 y=2 s="xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"...
11~23~1230~-~select~slot=2 cell=0D op=1F
EOF
diff "$tmp/seg1.expected" "$tmp/seg1.out" || fail "segment 1 of A"

python3 "$sl" segment "$tmp/A.decoded" 2 > "$tmp/seg2.out"
tab > "$tmp/seg2.expected" <<'EOF'
polls~frame~cycles~depth~call~args
12~-~-~-~key~n=2 pc=2000
EOF
diff "$tmp/seg2.expected" "$tmp/seg2.out" || fail "segment 2 of A"

set +e
python3 "$sl" segment "$tmp/A.decoded" 9 > /dev/null 2>&1
status=$?
set -e
[ "$status" -eq 2 ] || fail "segment out of range exit $status, expected 2"

# scenes: A then B. The scenes are the kept segments: A 0, 1 and 3 (A 2 is empty),
# then B 0 and 2 (B 1 is the same scene as A 1). The sig is the SHA-1 of the
# "call args" lines of the non-key rows; it is computed here, independently of
# the tool, and put in place of the SIG_ placeholders.
sig() {
  python3 - "$1" "$2" <<'PY'
import hashlib, sys
path, seg = sys.argv[1], int(sys.argv[2])
lines = open(path, encoding='utf-8').read().split('\n')[1:]
segs = [[]]
for line in lines:
  if not line:
    continue
  f = line.split('\t')
  if f[4] == 'key':
    segs.append([])
  else:
    segs[-1].append(f)
text = '\n'.join(f[4] + ' ' + f[5] for f in segs[seg])
print(hashlib.sha1(text.encode('utf-8')).hexdigest()[:12])
PY
}
sa0=$(sig "$tmp/A.decoded" 0)
sa1=$(sig "$tmp/A.decoded" 1)
sa3=$(sig "$tmp/A.decoded" 3)
sb0=$(sig "$tmp/B.decoded" 0)
sb2=$(sig "$tmp/B.decoded" 2)
[ "$sa1" = "$(sig "$tmp/B.decoded" 1)" ] || fail "A 1 and B 1 have different sigs"

python3 "$sl" scenes --spec "$tmp/spec.tsv" "A=$tmp/A.decoded" "B=$tmp/B.decoded" \
  > "$tmp/scenes.out"
python3 "$sl" scenes --spec "$tmp/spec.tsv" "A=$tmp/A.decoded" "B=$tmp/B.decoded" \
  > "$tmp/scenes2.out"
cmp "$tmp/scenes.out" "$tmp/scenes2.out" || fail "scenes is not the same twice"

tab > "$tmp/scenes.expected" <<'EOF'
sig~screen~screens~count~runs~run~seg~polls~first_frame~last_frame~next_frame~ncalls~calls~texts~slots
SIG_A0~20 01~20 01~1~1~A~0~0~1~9~20~9~BEEP:1,DRAW_AT:1,PICK:1,SET_PAGE:1,SHOW_NUM:1,SHOW_STR:1,frame_end:1,select:1,text:1~"HI\"\\\x8D"~slot=258
SIG_A1~20 00~20 00,20 02~2~2~A~1~52~20~23~30~4~SET_PAGE:2,select:1,text:1~"xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx"...~-
SIG_A3~20 03~20 03~1~1~A~3~13~30~31~-~2~DRAW_AT:1,SET_PAGE:1~-~-
SIG_B0~-~-~1~1~B~0~0~1~1~20~1~DRAW_AT:1~-~-
SIG_B2~-~-~1~1~B~2~6~30~30~-~1~SHOW_STR:1~-~-
EOF
sed -i -e "s/SIG_A0/$sa0/" -e "s/SIG_A1/$sa1/" -e "s/SIG_A3/$sa3/" \
  -e "s/SIG_B0/$sb0/" -e "s/SIG_B2/$sb2/" "$tmp/scenes.expected"
diff "$tmp/scenes.expected" "$tmp/scenes.out" || fail "scenes"

echo "Success!"
