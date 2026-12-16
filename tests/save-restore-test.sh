#!/bin/bash
# --save-state / --restore / --snapshot-final checks (P6 T1), on dsk/dos33.dsk
# with CATALOG and Return typed at 12000000 + 300000*i, 1,500 frames.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
dsk="$here/../dsk"
a2run="$build/tools/a2run/a2run"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

python3 - "$tmp/cycle.keys" <<'PY'
import sys

with open(sys.argv[1], 'w') as f:
    for i, ch in enumerate('CATALOG\r'):
        f.write(f'{12000000 + 300000 * i} {ord(ch)}\n')
PY

cat >"$tmp/poll.probe" <<'PROBE'
counter polls
probe poll() {
  inc polls
  if (polls % 50000 == 0)
    printf("mark %u\n", polls)
}
probe ck() {
  printf("%u\n", polls)
}
install poll at $FD21
install ck at $FD28
PROBE

common=(--from-rom "--disk1=$dsk/dos33.dsk" "--key-file=$tmp/cycle.keys")

# Reference, with and without the probe.
"$a2run" "${common[@]}" --frames=1500 --hash-frames="$tmp/ref.h" >/dev/null 2>&1 ||
  fail "reference run"
"$a2run" "${common[@]}" --frames=1500 --probe="$tmp/poll.probe" --probe-out="$tmp/ref.p" \
  >/dev/null 2>&1 || fail "reference probe run"

for k in 30 200 700 1000; do
  "$a2run" "${common[@]}" --frames=$k --save-state="$tmp/s$k.a2st" >/dev/null 2>&1 ||
    fail "save at frame $k"
  [ "$(head -c 8 "$tmp/s$k.a2st")" = "A2STATE1" ] || fail "magic at $k"
  # a. The restored run continues the reference.
  "$a2run" "${common[@]}" --frames=$((1500 - k)) --restore="$tmp/s$k.a2st" \
    --hash-frames="$tmp/r$k.h" >/dev/null 2>&1 || fail "restore at frame $k"
  awk -v k="$k" '{ $1 += k; print }' "$tmp/r$k.h" >"$tmp/r$k.shifted"
  awk -v k="$k" '$1 >= k' "$tmp/ref.h" >"$tmp/ref$k.tail"
  cmp -s "$tmp/r$k.shifted" "$tmp/ref$k.tail" || fail "restored hashes differ at save frame $k"
  [ "$(wc -l <"$tmp/r$k.h")" -eq $((1500 - k)) ] || fail "restored frame count at $k"
  # b. Determinism.
  "$a2run" "${common[@]}" --frames=$k --save-state="$tmp/t$k.a2st" >/dev/null 2>&1 ||
    fail "second save at frame $k"
  cmp -s "$tmp/s$k.a2st" "$tmp/t$k.a2st" || fail "state files differ at frame $k"
done

# c. Probe counters continue.
for k in 200 1000; do
  "$a2run" "${common[@]}" --frames=$k --probe="$tmp/poll.probe" --probe-out="$tmp/ps$k.p" \
    --save-state="$tmp/p$k.a2st" >/dev/null 2>&1 || fail "probe save at $k"
  "$a2run" "${common[@]}" --frames=$((1500 - k)) --probe="$tmp/poll.probe" \
    --probe-out="$tmp/pr$k.p" --restore="$tmp/p$k.a2st" >/dev/null 2>&1 ||
    fail "probe restore at $k"
  n=$(wc -l <"$tmp/ps$k.p")
  tail -n +$((n + 1)) "$tmp/ref.p" >"$tmp/ref$k.ptail"
  [ -s "$tmp/pr$k.p" ] || fail "no probe output after restore at $k"
  cmp -s "$tmp/pr$k.p" "$tmp/ref$k.ptail" || fail "probe output after restore at $k"
done
grep -q '^polls ' "$tmp/p200.a2st" || fail "PROB section has no counter"

# d. --snapshot-final.
printf '3\n' >"$tmp/frames.txt"
mkdir "$tmp/snapA" "$tmp/snapB" "$tmp/snapC"
"$a2run" "${common[@]}" --frames=40 --snapshot-frames="$tmp/frames.txt" --snapshot-dir="$tmp/snapA" \
  --access-map >/dev/null 2>&1 || fail "run without --snapshot-final"
[ "$(ls "$tmp/snapA" | sort | tr '\n' ' ')" = "00000003.acc 00000003.lc 00000003.ram 00000003.regs " ] ||
  fail "file set without --snapshot-final: $(ls "$tmp/snapA")"
"$a2run" "${common[@]}" --frames=40 --snapshot-frames="$tmp/frames.txt" --snapshot-dir="$tmp/snapB" \
  --access-map --snapshot-final >/dev/null 2>&1 || fail "run with --snapshot-final"
[ "$(ls "$tmp/snapB" | sort | tr '\n' ' ')" = "00000003.acc 00000003.lc 00000003.ram 00000003.regs 00000039.acc 00000039.lc 00000039.ram 00000039.regs " ] ||
  fail "file set with --snapshot-final: $(ls "$tmp/snapB")"
[ "$(stat -c %s "$tmp/snapB/00000039.ram")" -eq 65536 ] || fail "final .ram size"
[ "$(stat -c %s "$tmp/snapB/00000039.lc")" -eq 16384 ] || fail "final .lc size"
[ "$(stat -c %s "$tmp/snapB/00000039.acc")" -eq 65536 ] || fail "final .acc size"
# A final frame that is listed is written once, as before.
printf '3\n39\n' >"$tmp/frames2.txt"
"$a2run" "${common[@]}" --frames=40 --snapshot-frames="$tmp/frames2.txt" --snapshot-dir="$tmp/snapC" \
  --snapshot-final >/dev/null 2>&1 || fail "run with a listed final frame"
cmp -s "$tmp/snapC/00000039.ram" "$tmp/snapB/00000039.ram" || fail "listed final frame differs"
if "$a2run" "${common[@]}" --frames=5 --snapshot-final >/dev/null 2>&1; then
  fail "--snapshot-final without --snapshot-frames is accepted"
fi

# e. Errors exit 2.
status=0
printf 'NOTASTATE-and-more-bytes' >"$tmp/bad.a2st"
"$a2run" "${common[@]}" --frames=5 --restore="$tmp/bad.a2st" >/dev/null 2>&1 || status=$?
[ "$status" -eq 2 ] || fail "bad magic exits $status"
status=0
"$a2run" --from-rom "--disk1=$dsk/Bolo.dsk" "--key-file=$tmp/cycle.keys" --frames=5 \
  --restore="$tmp/s30.a2st" >/dev/null 2>&1 || status=$?
[ "$status" -eq 2 ] || fail "a different --disk1 exits $status"
status=0
"$a2run" "${common[@]}" --collect --frames=5 --restore="$tmp/s30.a2st" >/dev/null 2>&1 || status=$?
[ "$status" -eq 2 ] || fail "--restore with --collect exits $status"
status=0
"$a2run" --from-rom --key-file="$tmp/cycle.keys" --frames=5 --restore="$tmp/s30.a2st" \
  >/dev/null 2>&1 || status=$?
[ "$status" -eq 2 ] || fail "a missing disk exits $status"

echo "save-restore-test: OK"
