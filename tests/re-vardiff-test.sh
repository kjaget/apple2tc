#!/bin/bash
# Tests of tools/re/vardiff.py (P7 T4): changed bytes per action over an
# explored set built in this test. One state is saved from dsk/dos33.dsk, the
# children are made with statefile.py poke, and runs.tsv and out/ are written
# here. No emulator run after the save.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
repo="$here/.."
tool="$repo/tools/re/vardiff.py"
sf="$repo/tools/re/statefile.py"
a2run="$build/tools/a2run/a2run"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

x="$tmp/x"
mkdir -p "$x/states" "$x/out"

# One saved state of dos33.dsk is the parent of every run.
"$a2run" --from-rom "--disk1=$repo/dsk/dos33.dsk" --frames=600 \
  --save-state="$x/states/base.a2st" >/dev/null 2>&1 || fail "save base state"

# flip ADDR [BANK] STATE: the value at ADDR plus one, as two hex digits.
flip() {
  local cur
  cur=$(python3 "$sf" peek "$1" "$2" 1 ${3:+--bank "$3"} | cut -d' ' -f2)
  printf '%02X' $(((0x$cur + 1) & 0xFF))
}

base="$x/states/base.a2st"
v0300=$(python3 "$sf" peek "$base" 0300 1 | cut -d' ' -f2)
n0300=$(flip "$base" 0300)
v0301=$(python3 "$sf" peek "$base" 0301 1 | cut -d' ' -f2)
n0301=$(flip "$base" 0301)
v0400=$(python3 "$sf" peek "$base" 0400 1 | cut -d' ' -f2)
n0400=$(flip "$base" 0400)
v0600=$(python3 "$sf" peek "$base" 0600 1 | cut -d' ' -f2)
n0600=$(flip "$base" 0600)
vd000=$(python3 "$sf" peek "$base" D000 1 --bank 2 | cut -d' ' -f2)
nd000=$(flip "$base" D000 2)

# Children. c1: 0300 (in two labels), 0301 (contiguous), 0400 (all runs),
# 0500 (inside the exclude range). c2: 0300 and 0400. c3: 0400, 0500 and bank2
# D000. c4: 0400 only. c5: 0600, which only a timeout row names.
poke() {
  local out=$1
  shift
  python3 "$sf" poke "$base" "$x/states/$out.a2st" "$@" >/dev/null || fail "poke $out"
}
poke c1 0300="$n0300" 0301="$n0301" 0400="$n0400" 0500=77
poke c2 0300="$n0300" 0400="$n0400"
poke c3 0400="$n0400" 0500=77 D000="$nd000" --bank 2
poke c4 0400="$n0400"
poke c5 0600="$n0600"

# The children differ from the parent only where they should.
[ "$(python3 "$sf" diff "$base" "$x/states/c3.a2st" | tail -n 1)" = 'differ 3' ] ||
  fail "c3 differs in other than three bytes"

# runs.tsv: r1-r4 new, d1 dup of c1, t1 timeout, s1 names its own parent.
{
  printf 'run\tround\tparent\tkey\tstatus\tnode\n'
  printf '1\t1\tbase\ta\tnew\tc1\n'
  printf '2\t1\tbase\tb\tnew\tc2\n'
  printf '3\t1\tbase\tc\tnew\tc3\n'
  printf '4\t1\tbase\td\tnew\tc4\n'
  printf '7\t1\tbase\te\tdup\tc1\n'
  printf '8\t1\tbase\tf\ttimeout\tc5\n'
  printf '9\t1\tbase\tg\tnew\tbase\n'
} >"$x/runs.tsv"

# out/RUN.txt: the labels. Run 2 has two S lines, so the last one counts.
printf 'start\nS 1 2 3\nnoise\n' >"$x/out/1.txt"
printf 'S 1 2 3\nS 4 5 6\n' >"$x/out/2.txt"
printf 'start only\n' >"$x/out/3.txt"
printf 'S 9 9 9\n' >"$x/out/4.txt"
printf 'S 1 2 3\n' >"$x/out/7.txt"
printf 'S 6 6 6\n' >"$x/out/8.txt"
printf 'S 6 6 6\n' >"$x/out/9.txt"

printf 'lo\thi\treason\tconfidence\tevidence\n0500\t0500\ttest\tobserved\tsynthetic\n' \
  >"$tmp/ex.tsv"

# Expected --out with --label '^S ': 0300 changed in runs 1, 2 and 7 (two
# labels); 0301 in runs 1 and 7; 0400 in all five runs; bank2 D000 in run 3.
# 0500 is excluded and 0600 is named only by a timeout row.
want_out=$(printf '%s\n' \
  'space	addr	changed	runs	labels	top	values' \
  "main	0300	3	5	2	S:1:2:3=2,S:4:5:6=1	$v0300>$n0300@1,$v0300>$n0300@2,$v0300>$n0300@7" \
  "main	0301	2	5	1	S:1:2:3=2	$v0301>$n0301@1,$v0301>$n0301@7" \
  "main	0400	5	5	4	S:1:2:3=2,S:4:5:6=1,S:9:9:9=1,key:c=1	$v0400>$n0400@1,$v0400>$n0400@2,$v0400>$n0400@3,$v0400>$n0400@4" \
  "bank2	D000	1	5	1	key:c=1	$vd000>$nd000@3")

python3 "$tool" --explore "$x" --exclude "$tmp/ex.tsv" --label '^S ' --out "$tmp/out.tsv" \
  --by-label "$tmp/label.tsv" || fail "vardiff run"
[ "$(cat "$tmp/out.tsv")" = "$want_out" ] || fail "--out: $(cat "$tmp/out.tsv")"

# --by-label with --frac 0.5 and --scratch-frac 0.9: 0400 is changed in all
# runs and is scratch; the 0300-0301 range is one range.
want_label=$(printf '%s\n' \
  'label	runs	addrs' \
  'S:1:2:3	2	main:0300-0301' \
  'S:4:5:6	1	main:0300-0300' \
  'S:9:9:9	1	-' \
  'key:c	1	bank2:D000-D000')
[ "$(cat "$tmp/label.tsv")" = "$want_label" ] || fail "--by-label: $(cat "$tmp/label.tsv")"

# Repeatable, and -j 2 gives the same bytes as -j 1.
python3 "$tool" --explore "$x" --exclude "$tmp/ex.tsv" --label '^S ' --out "$tmp/out2.tsv" \
  --by-label "$tmp/label2.tsv" -j 2 || fail "vardiff -j 2"
cmp "$tmp/out.tsv" "$tmp/out2.tsv" || fail "-j 2 --out differs from -j 1"
cmp "$tmp/label.tsv" "$tmp/label2.tsv" || fail "-j 2 --by-label differs from -j 1"

# --min-changed 2 keeps the bytes changed in at least two runs.
python3 "$tool" --explore "$x" --exclude "$tmp/ex.tsv" --label '^S ' --min-changed 2 \
  --out "$tmp/out3.tsv" || fail "vardiff --min-changed"
[ "$(cut -f1,2 "$tmp/out3.tsv" | tr '\t\n' '  ')" = 'space addr main 0300 main 0301 main 0400 ' ] ||
  fail "--min-changed 2: $(cat "$tmp/out3.tsv")"

# Without --label every run is labelled key:KEY, so 0400 has five labels.
python3 "$tool" --explore "$x" --exclude "$tmp/ex.tsv" --out "$tmp/out4.tsv" ||
  fail "vardiff without --label"
grep -qP '^main\t0400\t5\t5\t5\t' "$tmp/out4.tsv" || fail "no-label labels: $(cat "$tmp/out4.tsv")"

# Bad input exits 2: a missing runs.tsv, and a --label that is not a regex.
bad() {
  local status=0
  "$@" >/dev/null 2>&1 || status=$?
  [ "$status" -eq 2 ] || fail "exit $status, want 2: $*"
}
bad python3 "$tool" --explore "$tmp/none" --out "$tmp/o.tsv"
bad python3 "$tool" --explore "$x" --label '(' --out "$tmp/o.tsv"

echo "re-vardiff-test: ok"
