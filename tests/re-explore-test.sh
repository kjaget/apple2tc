#!/bin/bash
# Tests of tools/re/explore.py (P6 T5): a fork exploration on the tracked
# dsk/dos33.dsk, drive 1 only: root, runs (-j 1 and -j 2 agree), path, dup
# detection with an exclude file, export and summary.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
re="$here/../tools/re"
dsk="$here/../dsk"
a2run="$build/tools/a2run/a2run"
tool="$re/explore.py"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

printf 'site\trole\tguard\timage\tcomment\tconfidence\tevidence\n' >"$tmp/waits.tsv"
printf 'FD21\tpoll\t-\td1\t-\tobserved\texplore test\n' >>"$tmp/waits.tsv"
printf 'FD28\tckpt\t-\td1\t-\tobserved\texplore test\n' >>"$tmp/waits.tsv"
printf '# probe-stamped keys; explore test\n' >"$tmp/empty.pkeys"
disk="--disk1=$dsk/dos33.dsk"

explore() {
  python3 "$tool" "$@"
}

# (a) a root from power-on with no keys stops at the first poll.
explore root "$tmp/o1" r0 --pkeys "$tmp/empty.pkeys" --count 0 --a2run "$a2run" \
  --waits "$tmp/waits.tsv" -- "$disk" || fail "root"
[ "$(wc -l <"$tmp/o1/roots.tsv")" -eq 2 ] || fail "roots.tsv does not have one row"
[ "$(awk -F'\t' 'NR == 2 { print $1 "," $2 "," $4 "," $5 }' "$tmp/o1/roots.tsv")" = "r0,keys,0,1" ] ||
  fail "roots.tsv row: $(cat "$tmp/o1/roots.tsv")"
[ -f "$tmp/o1/states/1.a2st" ] || fail "no root state"

# (b) 12 runs, -j 2 and -j 1 agree.
explore root "$tmp/o2" r0 --pkeys "$tmp/empty.pkeys" --count 0 --a2run "$a2run" \
  --waits "$tmp/waits.tsv" -- "$disk" || fail "root 2"
explore run "$tmp/o1" --a2run "$a2run" --waits "$tmp/waits.tsv" --keys 65,13 --runs 12 \
  --max-depth 4 -j 2 -- "$disk" || fail "run -j 2"
explore run "$tmp/o2" --a2run "$a2run" --waits "$tmp/waits.tsv" --keys 65,13 --runs 12 \
  --max-depth 4 -j 1 -- "$disk" || fail "run -j 1"
[ "$(wc -l <"$tmp/o1/runs.tsv")" -eq 13 ] || fail "runs.tsv does not have 12 rows"
[ "$(wc -l <"$tmp/o1/nodes.tsv")" -eq 14 ] || fail "nodes.tsv does not have 13 rows"
for f in nodes.tsv runs.tsv code.tsv; do
  cmp "$tmp/o1/$f" "$tmp/o2/$f" || fail "$f differs between -j 2 and -j 1"
done
[ -d "$tmp/o1/tmp" ] && fail "tmp left behind"

# (c) A then Return reaches DOS's command parser: the run with path 65.13 has new code.
row=$(explore export "$tmp/o1" | awk -F'\t' '$3 == "65.13" { print $4 "," $5 }')
[ "$row" = "new,7" ] || fail "run 65.13: '$row'"

# (d) the path to a deepest node, run from power-on, ends in the node's state.
node=$(awk -F'\t' 'NR > 1 && $5 > m { m = $5; n = $1 } END { print n }' "$tmp/o1/nodes.tsv")
[ "$(awk -F'\t' -v n="$node" '$1 == n { print $5 }' "$tmp/o1/nodes.tsv")" -ge 2 ] || fail "deepest node"
explore path "$tmp/o1" "$node" --dir "$tmp/path" || fail "path"
"$a2run" "$disk" --probe="$tmp/path/$node.probe" --probe-out="$tmp/path/out.txt" \
  --key-file="$tmp/path/$node.pkeys" --frames=6000 --save-state="$tmp/path/s.a2st" \
  >/dev/null 2>&1 || fail "run along the path"
want=$(python3 "$re/statefile.py" hash "$tmp/o1/states/$node.a2st")
got=$(python3 "$re/statefile.py" hash "$tmp/path/s.a2st")
[ "$want" = "$got" ] || fail "path state hash $got, node hash $want"

# (e) everything excluded: every run is a dup, one node.
printf 'lo\thi\treason\tconfidence\tevidence\n0000\tFFFF\tall\tobserved\tsynthetic\n' >"$tmp/all.tsv"
explore root "$tmp/o3" r0 --pkeys "$tmp/empty.pkeys" --count 0 --a2run "$a2run" \
  --waits "$tmp/waits.tsv" -- "$disk" || fail "root 3"
explore run "$tmp/o3" --a2run "$a2run" --waits "$tmp/waits.tsv" --keys 65,13 --runs 12 \
  --exclude "$tmp/all.tsv" -- "$disk" || fail "run with exclude"
[ "$(wc -l <"$tmp/o3/nodes.tsv")" -eq 2 ] || fail "excluded run made nodes"
[ "$(awk -F'\t' 'NR > 1 { print $5 }' "$tmp/o3/runs.tsv" | sort -u | tr '\n' ' ')" = "dup " ] ||
  fail "not all runs are dup: $(cat "$tmp/o3/runs.tsv")"

# (f) export and summary are repeatable.
for c in export summary; do
  [ "$(explore $c "$tmp/o1")" = "$(explore $c "$tmp/o1")" ] || fail "$c differs"
done
explore summary "$tmp/o1" | grep -qx 'runs 12' || fail "summary runs"
explore summary "$tmp/o1" | grep -qx 'status new 12' || fail "summary status"

echo "re-explore-test: ok"
