#!/bin/bash
# Tests of tools/re/statefile.py (P6 T2): info, hash, diff, peek and poke on
# state files built in Python inside this test. No emulator run.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

here=$(cd "$(dirname "$0")" && pwd)
tool="$here/../tools/re/statefile.py"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

# Build s.a2st: INFO, RAM (pattern), LC (pattern), PROB, and an unknown ZZZZ
# section of 3 bytes last. The pattern values at the edited bytes are not the
# new values, so each poke changes its byte.
python3 - "$tmp/s.a2st" <<'TEST' || fail "build state file"
import struct
import sys

out = sys.argv[1]
ram = bytes((i * 7 + 3) & 0xFF for i in range(0x10000))
lc = bytes((i * 5 + 1) & 0xFF for i in range(0x4000))
sections = [
    (b'INFO', b'frames 12\ncycles 3400\npc 0300\nlc_read_rom 0\nlc_bank 2\nlc_write 1\n'),
    (b'RAM ', ram),
    (b'LC  ', lc),
    (b'PROB', b'polls 7\n'),
    (b'ZZZZ', b'xyz'),
]
with open(out, 'wb') as f:
    f.write(b'A2STATE1')
    for tag, payload in sections:
        f.write(tag + struct.pack('<I', len(payload)) + payload)
TEST

# The pattern must not already hold the new values.
python3 - "$tmp/s.a2st" <<'TEST' || fail "pattern collides with a poke value"
import sys

data = open(sys.argv[1], 'rb').read()
assert data.find(b'ZZZZ') > 0
ram = data.index(b'RAM ') + 8
lc = data.index(b'LC  ') + 8
assert data[ram + 0x0300] != 0xA9
assert data[lc + 0x1000] != 0x11
assert data[lc + 0x2000] != 0x22
TEST

# info lists the sections and the counter.
out=$(python3 "$tool" info "$tmp/s.a2st")
[ "$out" = "$(python3 "$tool" info "$tmp/s.a2st")" ] || fail "info is not repeatable"
echo "$out" | grep -qx 'frames 12' || fail "info: frames line: $out"
for line in 'section INFO 65' 'section RAM 65536' 'section LC 16384' 'section PROB 8' \
  'section ZZZZ 3' 'counter polls 7'; do
  echo "$out" | grep -qxF "$line" || fail "info: missing '$line': $out"
done

# poke writes three bytes in one command: main 0300, bank 2 D000 and high E000.
python3 "$tool" poke "$tmp/s.a2st" "$tmp/p.a2st" 0300=A9 D000=11 E000=22 --bank 2 ||
  fail "poke three bytes"
python3 "$tool" poke "$tmp/s.a2st" "$tmp/p2.a2st" 0300=A9 D000=11 E000=22 --bank 2 ||
  fail "poke three bytes, second time"
cmp "$tmp/p.a2st" "$tmp/p2.a2st" || fail "poke is not repeatable"
[ "$(cmp -l "$tmp/s.a2st" "$tmp/p.a2st" | wc -l)" -eq 3 ] ||
  fail "poke changed other than three bytes: $(cmp -l "$tmp/s.a2st" "$tmp/p.a2st" | wc -l)"
[ "$(tail -c 3 "$tmp/p.a2st")" = "xyz" ] || fail "poke lost the ZZZZ section"
python3 "$tool" info "$tmp/p.a2st" | grep -qxF 'section ZZZZ 3' || fail "info after poke"

# hash: changes after the poke, and does not change after a poke of an excluded byte.
printf 'lo\thi\treason\tconfidence\tevidence\n0300\t0300\ttest\tobserved\tsynthetic\n' \
  >"$tmp/ex.tsv"
h0=$(python3 "$tool" hash "$tmp/s.a2st")
[ "$h0" = "$(python3 "$tool" hash "$tmp/s.a2st")" ] || fail "hash is not repeatable"
echo "$h0" | grep -qE '^[0-9a-f]{16}$' || fail "hash format: $h0"
h1=$(python3 "$tool" hash "$tmp/p.a2st")
[ "$h0" != "$h1" ] || fail "hash did not change after poke"
python3 "$tool" poke "$tmp/s.a2st" "$tmp/q.a2st" 0300=A9 >/dev/null || fail "poke excluded byte"
hx0=$(python3 "$tool" hash "$tmp/s.a2st" --exclude "$tmp/ex.tsv")
hx1=$(python3 "$tool" hash "$tmp/q.a2st" --exclude "$tmp/ex.tsv")
[ "$hx0" = "$hx1" ] || fail "hash changed after poke of an excluded byte"
[ "$h0" != "$(python3 "$tool" hash "$tmp/q.a2st")" ] || fail "poke of 0300 without exclude"

# diff: one run per changed byte in main, bank2 and high, then the count.
out=$(python3 "$tool" diff "$tmp/s.a2st" "$tmp/p.a2st")
[ "$out" = "$(printf 'main 0300 0300\nbank2 D000 D000\nhigh E000 E000\ndiffer 3')" ] ||
  fail "diff output: $out"
[ "$out" = "$(python3 "$tool" diff "$tmp/s.a2st" "$tmp/p.a2st")" ] || fail "diff is not repeatable"
out=$(python3 "$tool" diff "$tmp/s.a2st" "$tmp/p.a2st" --exclude "$tmp/ex.tsv")
echo "$out" | grep -qx 'differ 2' || fail "diff with exclude: $out"
echo "$out" | grep -qx 'bank2 D000 D000' || fail "diff with exclude keeps bank2: $out"

# peek shows the poked bytes; the same command twice gives the same output.
out=$(python3 "$tool" peek "$tmp/p.a2st" 0300 2)
[ "$out" = "$(python3 "$tool" peek "$tmp/p.a2st" 0300 2)" ] || fail "peek is not repeatable"
echo "$out" | grep -q '^0300: A9 ' || fail "peek main: $out"
out=$(python3 "$tool" peek "$tmp/p.a2st" D000 1 --bank 2)
[ "$out" = "$(python3 "$tool" peek "$tmp/p.a2st" D000 1 --bank 2)" ] || fail "peek bank is not repeatable"
[ "$out" = "D000: 11" ] || fail "peek bank 2: $out"
[ "$(python3 "$tool" peek "$tmp/p.a2st" E000)" = "E000: 22" ] || fail "peek high"
python3 "$tool" peek "$tmp/p.a2st" 0300 20 | head -n 2 | grep -q '^0310: ' ||
  fail "peek wraps at 16 bytes per line"

# Bad input exits 2: $C123, $D000 without --bank, a bad magic, a short section.
bad() {
  local status=0
  "$@" >/dev/null 2>&1 || status=$?
  [ "$status" -eq 2 ] || fail "exit $status, want 2: $*"
}
bad python3 "$tool" peek "$tmp/s.a2st" C123
bad python3 "$tool" peek "$tmp/s.a2st" D000
bad python3 "$tool" poke "$tmp/s.a2st" "$tmp/bad.a2st" C123=00
printf 'NOTSTATE' >"$tmp/magic.a2st"
bad python3 "$tool" info "$tmp/magic.a2st"
head -c 30 "$tmp/s.a2st" >"$tmp/short.a2st"
bad python3 "$tool" info "$tmp/short.a2st"

echo "re-statefile-test: ok"
