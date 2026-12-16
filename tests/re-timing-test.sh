#!/bin/bash
# Tests of tools/re/checkpoint.py and rerun.py --keys (P5 T3: checkpoint probes,
# comparison, key-file shifts). Synthetic outputs only, plus one end-to-end run
# on the tracked dsk/dos33.dsk. Each section of this file writes only between
# its own begin and end markers.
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
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

# --- T3: checkpoint.py and rerun.py --keys ---
# (a) synthetic outputs: three checkpoints, one changed hash in page $41 of
# checkpoint 2; then the same with D lines, where only byte $4110 differs.
python3 - "$tmp" <<'T3A' || fail "synthetic outputs"
import sys

tmp = sys.argv[1]
PAGES = list(range(0x00, 0xC0)) + list(range(0xD0, 0x100))


def hash_of(n, page, changed):
    if changed and n == 2 and page == 0x41:
        return 'DEADBEEF'
    return f'{n * 0x1000001 + page * 0x101:08X}'


def write(name, changed, dump):
    with open(f'{tmp}/{name}', 'w') as f:
        for n in (1, 2, 3):
            f.write(f'C {n} {n * 10} FD28\n')
            for line in range(8):
                group = PAGES[line * 30:line * 30 + 30]
                values = ' '.join(hash_of(n, p, changed) for p in group)
                f.write(f'H {n} {group[0]:02X} {values}\n')
            if dump:
                for j in range(16):
                    address = 0x4100 + 16 * j
                    data = bytes((address + k) & 0xFF for k in range(16))
                    if n == 2 and address == 0x4110 and changed:
                        data = bytes([data[0] ^ 0xFF]) + data[1:]
                    f.write(f'D {n} {address:04X} {data.hex().upper()}\n')


write('plain-a.txt', False, False)
write('plain-b.txt', True, False)
write('dump-a.txt', False, True)
write('dump-b.txt', True, True)
with open(f'{tmp}/ex-page.tsv', 'w') as f:
    f.write('lo\thi\treason\tconfidence\tevidence\n4100\t41FF\tcounter\tobserved\tsynthetic\n')
with open(f'{tmp}/ex-byte.tsv', 'w') as f:
    f.write('lo\thi\treason\tconfidence\tevidence\n4110\t4110\tcounter\tobserved\tsynthetic\n')
T3A

tool="$re/checkpoint.py"
out=$(python3 "$tool" diff "$tmp/plain-a.txt" "$tmp/plain-b.txt") && fail "diff of changed outputs exits 0"
[ "$(echo "$out" | sed -n 3p)" = "differ 1" ] || fail "diff: differ line: $out"
echo "$out" | grep -qx 'first 2 pages=41' || fail "diff: first line: $out"
echo "$out" | grep -qx 'page 41 1' || fail "diff: page line: $out"
out=$(python3 "$tool" diff "$tmp/plain-a.txt" "$tmp/plain-b.txt" --exclude "$tmp/ex-page.tsv") ||
  fail "diff with page exclude exits nonzero"
echo "$out" | grep -qx 'differ 0' || fail "diff with page exclude: $out"
out=$(python3 "$tool" diff "$tmp/dump-a.txt" "$tmp/dump-b.txt") && fail "diff of dumped outputs exits 0"
echo "$out" | grep -qx 'byte 4110 1' || fail "diff of dumped outputs: byte line: $out"
out=$(python3 "$tool" diff "$tmp/dump-a.txt" "$tmp/dump-b.txt" --exclude "$tmp/ex-byte.tsv") ||
  fail "diff with byte exclude exits nonzero"
echo "$out" | grep -qx 'differ 0' || fail "diff with byte exclude: $out"
python3 "$tool" diff "$tmp/plain-a.txt" "$tmp/plain-a.txt" >/dev/null || fail "diff of equal outputs"
# (b) probe scripts for a waits file with one poll (with a guard) and one ckpt
# row compile in all three modes.
printf 'site\trole\tguard\timage\tcomment\tconfidence\tevidence\n' >"$tmp/waits.tsv"
printf 'FD21\tpoll\tAD00C0\td1\t-\tinferred\tsynthetic\n' >>"$tmp/waits.tsv"
printf 'FD28\tckpt\t-\td1\t-\tinferred\tsynthetic\n' >>"$tmp/waits.tsv"
for mode in observe record play; do
  python3 "$tool" probe --waits "$tmp/waits.tsv" --mode "$mode" --dump-pages 00,41 \
    >"$tmp/$mode.probe" || fail "probe --mode $mode"
  head -n 1 "$tmp/$mode.probe" | grep -qx "# checkpoint probe: waits waits.tsv, mode $mode" ||
    fail "probe header for $mode"
  "$a2run" --probe="$tmp/$mode.probe" --probe-dump >/dev/null || fail "a2run compiles the $mode probe"
done
# Bad input exits 2: a short site, an odd guard, a long guard, no ckpt row, 16 dump pages.
bad() {
  local status=0
  python3 "$tool" probe --waits "$1" --mode observe "${@:2}" >/dev/null 2>&1 || status=$?
  [ "$status" -eq 2 ] || fail "probe exit $status for bad input ($1 ${*:2})"
}
printf 'site\trole\tguard\timage\tcomment\tconfidence\tevidence\nFD2\tckpt\t-\td1\t-\tinferred\tx\n' >"$tmp/bad1.tsv"
bad "$tmp/bad1.tsv"
printf 'site\trole\tguard\timage\tcomment\tconfidence\tevidence\nFD28\tckpt\tAD0\td1\t-\tinferred\tx\n' >"$tmp/bad2.tsv"
bad "$tmp/bad2.tsv"
printf 'site\trole\tguard\timage\tcomment\tconfidence\tevidence\nFD28\tckpt\tAD00C0FF\td1\t-\tinferred\tx\n' >"$tmp/bad3.tsv"
bad "$tmp/bad3.tsv"
printf 'site\trole\tguard\timage\tcomment\tconfidence\tevidence\nFD21\tpoll\t-\td1\t-\tinferred\tx\n' >"$tmp/bad4.tsv"
bad "$tmp/bad4.tsv"
pages=$(python3 -c 'print(",".join("%02X" % p for p in range(16)))')
bad "$tmp/waits.tsv" --dump-pages "$pages"
# --- end T3 ---
# (c) end to end on dos33.dsk: drive 1 only, 1,500 frames, the waits FD21 poll
# and FD28 ckpt, the keys CATALOG and Return at 12000000 + 300000*i. Observe
# (cycle keys), record, then play the recorded file.
kb="$tmp/kb"
mkdir -p "$kb"
printf 'recording\tkeys\tframes\tdisk1\tdisk1_alt\tdisk2\tdisk2_alt\textra_args\tnotes\n' \
  >"$kb/recordings.tsv"
printf 'dos33\tcycle.keys\t1500\td1\t-\t-\t-\t-\ttest row\n' >>"$kb/recordings.tsv"
python3 - "$kb/cycle.keys" <<'T3C' || fail "key file"
import sys

with open(sys.argv[1], 'w') as f:
    for i, ch in enumerate('CATALOG\r'):
        f.write(f'{12000000 + 300000 * i} {ord(ch)}\n')
T3C
printf 'site\trole\tguard\timage\tcomment\tconfidence\tevidence\n' >"$tmp/waits-e2e.tsv"
printf 'FD21\tpoll\t-\td1\t-\tobserved\tcatalog run\n' >>"$tmp/waits-e2e.tsv"
printf 'FD28\tckpt\t-\td1\t-\tobserved\tcatalog run\n' >>"$tmp/waits-e2e.tsv"
for mode in observe record play; do
  python3 "$tool" probe --waits "$tmp/waits-e2e.tsv" --mode "$mode" >"$tmp/e2e-$mode.probe"
done
python3 "$tool" probe --waits "$tmp/waits-e2e.tsv" --mode observe --dump-pages 00 >"$tmp/e2e-observe-d.probe"
python3 "$tool" probe --waits "$tmp/waits-e2e.tsv" --mode play --dump-pages 00 >"$tmp/e2e-play-d.probe"
run() {
  python3 "$re/rerun.py" --kb "$kb" --a2run "$a2run" "d1=$dsk/dos33.dsk" dos33 "$@"
}
run -- --hash-frames="$tmp/plain.hash" >"$tmp/plain.log" 2>&1 || fail "plain cycle run"
run --keys "$kb/cycle.keys" -- --probe="$tmp/e2e-observe.probe" --probe-out="$tmp/observe.txt" \
  --hash-frames="$tmp/observe.hash" >"$tmp/observe.log" 2>&1 || fail "observe run"
run --keys "$kb/cycle.keys" -- --probe="$tmp/e2e-record.probe" --probe-out="$tmp/record.txt" \
  --record-keys="$tmp/rec.keys" >"$tmp/record.log" 2>&1 || fail "record run"
run --keys "$tmp/rec.keys" -- --probe="$tmp/e2e-play.probe" --probe-out="$tmp/play.txt" \
  --hash-frames="$tmp/play.hash" >"$tmp/play.log" 2>&1 || fail "play run"
python3 "$tool" summary "$tmp/observe.txt" | grep -qx 'checkpoints 8' || fail "observe has 8 checkpoints"
out=$(python3 "$tool" diff "$tmp/observe.txt" "$tmp/play.txt") || fail "observe and play differ: $out"
echo "$out" | grep -qx 'checkpoints A=8 B=8' || fail "observe/play checkpoint count: $out"
echo "$out" | grep -qx 'differ 0' || fail "observe/play differ: $out"
cmp "$tmp/plain.hash" "$tmp/play.hash" || fail "plain and play frame hashes differ"
python3 "$tool" shift "$tmp/rec.keys" --by 5 >"$tmp/shift5.keys" || fail "shift --by 5"
run --keys "$tmp/shift5.keys" -- --probe="$tmp/e2e-play.probe" --probe-out="$tmp/play5.txt" \
  >"$tmp/play5.log" 2>&1 || fail "shifted play run"
out=$(python3 "$tool" diff "$tmp/observe.txt" "$tmp/play5.txt") && fail "shifted play does not differ"
[ "$(echo "$out" | grep -c '^page ')" -eq 1 ] && echo "$out" | grep -qx 'page 00 8' ||
  fail "shifted play pages are not page 00 only: $out"
run --keys "$kb/cycle.keys" -- --probe="$tmp/e2e-observe-d.probe" --probe-out="$tmp/observe-d.txt" \
  >/dev/null 2>&1 || fail "observe run with dump"
run --keys "$tmp/shift5.keys" -- --probe="$tmp/e2e-play-d.probe" --probe-out="$tmp/play5-d.txt" \
  >/dev/null 2>&1 || fail "shifted play run with dump"
out=$(python3 "$tool" diff "$tmp/observe-d.txt" "$tmp/play5-d.txt") || true
bytes=$(echo "$out" | awk '$1 == "byte" { printf "%s ", $2 }')
[ "$bytes" = "004E 004F " ] || fail "shifted play differing bytes are '$bytes', want 004E 004F"
row=$(python3 "$tool" diff "$tmp/observe.txt" "$tmp/play.txt" --row dos33 play)
[ "$row" = "$(printf 'dos33\tplay\t8\t8\t8\t0\t0\t-\t-')" ] || fail "--row output: $row"
# rerun.py --keys: resolved against the current directory; without it the row's key file.
dry=$(cd "$tmp" && python3 "$re/rerun.py" --kb "$kb" --a2run "$a2run" --keys rec.keys \
  --dry-run "d1=$dsk/dos33.dsk" dos33)
echo "$dry" | grep -q -- "--key-file=.*rec.keys" ||
  fail "rerun --keys does not use the key file: $dry"
dry=$(python3 "$re/rerun.py" --kb "$kb" --a2run "$a2run" --dry-run "d1=$dsk/dos33.dsk" dos33)
echo "$dry" | grep -q -- "--key-file=$kb/cycle.keys" || fail "rerun without --keys: $dry"

# --- T8b: shift --from K (synthetic: three key lines, the second is a host action) ---
printf '# header\n10 67\n20 13\n30 13\n' >"$tmp/from.keys"
python3 "$tool" shift "$tmp/from.keys" --by 5 --from 2 >"$tmp/from.out" || fail "shift --from 2"
[ "$(cat "$tmp/from.out")" = "$(printf '# header\n10 67\n25 13\n35 13')" ] ||
  fail "shift --from 2: $(cat "$tmp/from.out")"
python3 "$tool" shift "$tmp/from.keys" --by 5 >"$tmp/all.out" || fail "shift without --from"
[ "$(cat "$tmp/all.out")" = "$(printf '# header\n15 67\n25 13\n35 13')" ] ||
  fail "shift without --from: $(cat "$tmp/all.out")"
# --- end T8b ---

echo "re-timing-test: ok"
