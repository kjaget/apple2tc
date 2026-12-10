#!/bin/bash
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

"$build/tools/a6502/a6502" generation-local-fallthrough-split.s "$tmp/split.b33"
printf '1000 65\n' >"$tmp/long.keys"
printf '1000 66\n' >"$tmp/split.keys"
for name in long split; do
  "$build/tools/a2run/a2run" "$tmp/split.b33" --collect --limit=20 --frames=150 \
    --key-file="$tmp/$name.keys" --snapshot-at=0380 \
    --snapshot-out="$tmp/$name.ram" --out="$tmp/$name.json" \
    >"$tmp/collect.log" 2>&1
done

"$build/tools/apple2tc/apple2tc" "$tmp/split.b33" --generation-local-validity \
  --run-data="$tmp/long.json" --run-data="$tmp/split.json" \
  >"$tmp/generated.c" 2>"$tmp/generate.log"
grep -q 'case 0x0340' "$tmp/generated.c"
grep -q 'fall-through prefix' "$tmp/generated.c"
grep -q 'case 0x0343' "$tmp/generated.c"
grep -Fq 'CYCLES(0x0340, 4);' "$tmp/generated.c"
grep -Fq 'CYCLES(0x0343, 10);' "$tmp/generated.c"
grep -Fq 'CYCLES(0x0343, 6);' "$tmp/generated.c"
cc -std=c11 -I../include -c "$tmp/generated.c" -o "$tmp/generated.o"
c++ "$tmp/generated.o" "$build/lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o" \
  "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" -pthread -lm \
  -o "$tmp/generated-run"
cat >"$tmp/split.probe" <<'PROBE'
probe visit(site = pc) { printf("%04X\n", site) }
probe finish() { stop }
install visit at $0340, $0343
install finish at $0380
PROBE
for name in long split; do
  "$build/tools/a2run/a2run" "$tmp/split.b33" --frames=150 --trace \
    --key-file="$tmp/$name.keys" --probe="$tmp/split.probe" \
    --probe-out="$tmp/$name.interpreter.probes" --snapshot-at=0380 \
    --snapshot-out="$tmp/$name.replay.ram" \
    >"$tmp/$name.interpreter.trace" 2>"$tmp/interpreter.log"
  "$tmp/generated-run" --frames=150 --trace --key-file="$tmp/$name.keys" \
    --probe="$tmp/split.probe" --probe-out="$tmp/$name.generated.probes" \
    --snapshot-at=0380 --snapshot-out="$tmp/$name.generated.ram" \
    >"$tmp/generated.log" 2>&1
done

python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
for name in ("long", "split"):
    interpreter = (tmp / f"{name}.ram").read_bytes()
    generated = (tmp / f"{name}.generated.ram").read_bytes()
    assert interpreter[0x200:0x202] == generated[0x200:0x202], name
    expected = dict(line.split(maxsplit=1) for line in
                    (tmp / f"{name}.ram.regs").read_text().splitlines())
    actual = dict(line.split(maxsplit=1) for line in
                  (tmp / f"{name}.generated.ram.regs").read_text().splitlines())
    replay = dict(line.split(maxsplit=1) for line in
                  (tmp / f"{name}.replay.ram.regs").read_text().splitlines())
    assert replay["pc"] == actual["pc"] == "0380", (name, replay, actual)
    for key in ("a", "x", "y", "sp", "status"):
        assert replay[key] == actual[key], (name, key, replay[key], actual[key])
    for key in ("a", "x", "y", "sp", "status"):
        assert expected[key] == actual[key], (name, key, expected[key], actual[key])
    expected_probes = (tmp / f"{name}.interpreter.probes").read_text().splitlines()
    actual_probes = (tmp / f"{name}.generated.probes").read_text().splitlines()
    assert expected_probes == actual_probes, (name, expected_probes, actual_probes)
    assert "0340" in actual_probes and "0343" in actual_probes, (name, actual_probes)
PY

echo "PASS: fall-through prefix and independent suffix paths match the interpreter"
