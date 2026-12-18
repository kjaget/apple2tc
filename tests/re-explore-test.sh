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

# (g) keys: for the deepest node, the key file and stop equal path's.
keys_path=$(tail -n +2 "$tmp/path/$node.pkeys" | awk '{ print $2 }' | paste -sd. -)
[ -n "$keys_path" ] || fail "deepest node has no keys"
stop=$(explore keys "$tmp/k.pkeys" --pkeys "$tmp/o1/roots/r0.pkeys" --count 0 --path "$keys_path") ||
  fail "keys"
# the header and the first K (0) lines are the root's; the keys are path's, in order
[ "$(head -1 "$tmp/k.pkeys")" = "$(head -1 "$tmp/path/$node.pkeys")" ] || fail "keys header"
[ "$(tail -n +2 "$tmp/k.pkeys" | awk '{ print $2 }' | paste -sd. -)" = "$keys_path" ] ||
  fail "keys key order differs from path's"
# P0 = 1 (K is 0): key i has stamp P0 + 1 + 2i = 2 + 2i, and stop = P0 + 2n
n=$(tail -n +2 "$tmp/k.pkeys" | wc -l)
awk 'NR > 1 && $1 != 2 + 2 * (NR - 2) { exit 1 }' "$tmp/k.pkeys" || fail "keys stamps not 2 + 2i"
[ "$stop" = "stop $((1 + 2 * n))" ] || fail "keys stop '$stop', want stop $((1 + 2 * n))"

# (h) keys with --polls: stamps start after P polls; - gives no keys.
explore keys "$tmp/p.pkeys" --polls 7 --path 65.13 >"$tmp/p.out" || fail "keys --polls"
[ "$(cat "$tmp/p.out")" = "stop 11" ] || fail "keys --polls stop: $(cat "$tmp/p.out")"
[ "$(head -1 "$tmp/p.pkeys")" = "# probe-stamped keys; explore.py" ] || fail "keys --polls header"
[ "$(tail -n +2 "$tmp/p.pkeys" | tr '\n' ' ')" = "8 65 10 13 " ] || fail "keys --polls lines"
[ "$(explore keys "$tmp/n.pkeys" --polls 7 --path -)" = "stop 7" ] || fail "keys path -"
[ "$(wc -l <"$tmp/n.pkeys")" -eq 1 ] || fail "keys path - wrote keys"
[ "$(explore keys "$tmp/z.pkeys" --pkeys "$tmp/o1/roots/r0.pkeys" --count 0 --path -)" = "stop 1" ] ||
  fail "keys path - with pkeys"

# (i) keys exit 2 for bad input: K above the key lines, a key above 257.
rc=0
explore keys "$tmp/x.pkeys" --pkeys "$tmp/o1/roots/r0.pkeys" --count 1 --path 65 2>/dev/null || rc=$?
[ "$rc" -eq 2 ] || fail "keys count above lines: exit $rc"
rc=0
explore keys "$tmp/x.pkeys" --polls 7 --path 65.258 2>/dev/null || rc=$?
[ "$rc" -eq 2 ] || fail "keys key 258: exit $rc"

echo "re-explore-test: ok"
