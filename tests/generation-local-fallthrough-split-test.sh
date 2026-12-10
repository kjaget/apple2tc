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
printf '1000 67\n' >"$tmp/chain.keys"
for name in long split chain; do
  "$build/tools/a2run/a2run" "$tmp/split.b33" --collect --limit=100 --frames=150 \
    --key-file="$tmp/$name.keys" --snapshot-at=0380 \
    --snapshot-out="$tmp/$name.ram" --out="$tmp/$name.json" \
    >"$tmp/collect.log" 2>&1
  if [ ! -s "$tmp/$name.json" ]; then
    cat "$tmp/collect.log" >&2
    echo "Missing run-data output for $name" >&2
    exit 1
  fi
done

if ! "$build/tools/apple2tc/apple2tc" "$tmp/split.b33" --generation-local-validity \
    --run-data="$tmp/long.json" --run-data="$tmp/split.json" --run-data="$tmp/chain.json" \
    >"$tmp/generated.c" 2>"$tmp/generate.log"; then
  cat "$tmp/generate.log" >&2
  exit 1
fi
grep -q 'case 0x0340' "$tmp/generated.c"
grep -q 'fall-through prefix' "$tmp/generated.c"
grep -q 'case 0x0343' "$tmp/generated.c"
grep -q 'case 0x0350' "$tmp/generated.c"
grep -q 'case 0x0353' "$tmp/generated.c"
grep -q 'case 0x0356' "$tmp/generated.c"
grep -A20 'case 0x0350:' "$tmp/generated.c" | grep 'fall-through prefix' >/dev/null
grep -Fq 'CYCLES(0x0340, 4);' "$tmp/generated.c"
grep -Fq 'CYCLES(0x0343, 10);' "$tmp/generated.c"
grep -Fq 'CYCLES(0x0343, 6);' "$tmp/generated.c"
cc -std=c11 -I../include -c "$tmp/generated.c" -o "$tmp/generated.o"
c++ "$tmp/generated.o" "$build/lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o" \
  "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" -pthread -lm \
  -o "$tmp/generated-run"
"$build/tools/apple2tc/apple2tc" "$tmp/split.b33" --generation-keyed \
  --run-data="$tmp/long.json" --run-data="$tmp/split.json" --run-data="$tmp/chain.json" \
  >"$tmp/keyed.c"
cc -std=c11 -I../include -c "$tmp/keyed.c" -o "$tmp/keyed.o"
c++ "$tmp/keyed.o" "$build/lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o" \
  "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" -pthread -lm \
  -o "$tmp/keyed-run"
cat >"$tmp/split.probe" <<'PROBE'
probe visit(site = pc) { printf("%04X\n", site) }
probe finish() { stop }
install visit at $0340, $0343, $0350, $0353, $0356
install finish at $0380
PROBE
for name in long split chain; do
  "$build/tools/a2run/a2run" "$tmp/split.b33" --frames=150 --trace \
    --key-file="$tmp/$name.keys" --probe="$tmp/split.probe" \
    --probe-out="$tmp/$name.interpreter.probes" --snapshot-at=0380 \
    --snapshot-out="$tmp/$name.replay.ram" \
    >"$tmp/$name.interpreter.trace" 2>"$tmp/interpreter.log"
  "$tmp/generated-run" --frames=150 --trace --key-file="$tmp/$name.keys" \
    --probe="$tmp/split.probe" --probe-out="$tmp/$name.generated.probes" \
    --snapshot-at=0380 --snapshot-out="$tmp/$name.generated.ram" \
    >"$tmp/generated.log" 2>&1
  if ! "$tmp/keyed-run" --frames=150 --trace --key-file="$tmp/$name.keys" \
    --probe="$tmp/split.probe" --probe-out="$tmp/$name.keyed.probes" \
    --snapshot-at=0380 --snapshot-out="$tmp/$name.keyed.ram" \
    >"$tmp/generated.log" 2>&1; then
    cat "$tmp/generated.log" >&2
    exit 1
  fi
done

python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
for name in ("long", "split", "chain"):
    interpreter = (tmp / f"{name}.ram").read_bytes()
    generated = (tmp / f"{name}.generated.ram").read_bytes()
    keyed = (tmp / f"{name}.keyed.ram").read_bytes()
    assert interpreter[0x200:0x205] == generated[0x200:0x205], name
    assert interpreter[0x200:0x205] == keyed[0x200:0x205], name
    expected = dict(line.split(maxsplit=1) for line in
                    (tmp / f"{name}.ram.regs").read_text().splitlines())
    actual = dict(line.split(maxsplit=1) for line in
                  (tmp / f"{name}.generated.ram.regs").read_text().splitlines())
    keyed_regs = dict(line.split(maxsplit=1) for line in
                      (tmp / f"{name}.keyed.ram.regs").read_text().splitlines())
    replay = dict(line.split(maxsplit=1) for line in
                  (tmp / f"{name}.replay.ram.regs").read_text().splitlines())
    assert replay["pc"] == actual["pc"] == "0380", (name, replay, actual)
    assert replay["pc"] == keyed_regs["pc"] == "0380", (name, replay, keyed_regs)
    for key in ("a", "x", "y", "sp", "status"):
        assert replay[key] == actual[key], (name, key, replay[key], actual[key])
    for key in ("a", "x", "y", "sp", "status"):
        assert expected[key] == actual[key], (name, key, expected[key], actual[key])
    for key in ("a", "x", "y", "sp", "status"):
        assert replay[key] == keyed_regs[key], (name, key, replay[key], keyed_regs[key])
    expected_probes = (tmp / f"{name}.interpreter.probes").read_text().splitlines()
    actual_probes = (tmp / f"{name}.generated.probes").read_text().splitlines()
    keyed_probes = (tmp / f"{name}.keyed.probes").read_text().splitlines()
    assert expected_probes == actual_probes, (name, expected_probes, actual_probes)
    assert expected_probes == keyed_probes, (name, expected_probes, keyed_probes)
    if name == "chain":
        assert all(address in actual_probes for address in ("0350", "0353", "0356")), (
            name, actual_probes
        )
    else:
        assert "0340" in actual_probes and "0343" in actual_probes, (name, actual_probes)
PY

echo "PASS: fall-through prefix and independent suffix paths match the interpreter"
