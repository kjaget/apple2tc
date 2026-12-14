#!/bin/bash
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
cd "$(dirname "$0")"
tmp=$(mktemp -d)
trap 'rm -f "$tmp/multi.b33" "$tmp/a.keys" "$tmp/b.keys" "$tmp/a.json" "$tmp/b.json" \
  "$tmp/a.ram" "$tmp/a.ram.regs" "$tmp/b.ram" "$tmp/b.ram.regs" \
  "$tmp/a.generated.ram" "$tmp/a.generated.ram.regs" \
  "$tmp/b.generated.ram" "$tmp/b.generated.ram.regs" \
  "$tmp/generated.c" "$tmp/reversed.c" \
  "$tmp/generated.o" "$tmp/generated-run" \
  "$tmp/keyed.c" "$tmp/keyed.o" "$tmp/keyed-run" \
  "$tmp/keyed-reversed.c" "$tmp/keyed-reversed.o" "$tmp/keyed-reversed-run" \
  "$tmp/keyed-unknown.o" "$tmp/keyed-unknown-run" "$tmp/keyed-unknown.log" \
  "$tmp/a.keyed.ram" "$tmp/a.keyed.ram.regs" \
  "$tmp/b.keyed.ram" "$tmp/b.keyed.ram.regs" \
  "$tmp/a.keyed-reversed.ram" "$tmp/a.keyed-reversed.ram.regs" \
  "$tmp/b.keyed-reversed.ram" "$tmp/b.keyed-reversed.ram.regs" \
  "$tmp/unknown.o" "$tmp/unknown-run" "$tmp/unknown.log" \
  "$tmp/same-block.b33" "$tmp/same-block.json" "$tmp/same-block.c" \
  "$tmp/same-block.o" "$tmp/same-block-run" "$tmp/same-block.log" \
  "$tmp/same-block-interpreter.ram" "$tmp/same-block-interpreter.ram.regs" \
  "$tmp/same-block-generated.ram" "$tmp/same-block-generated.ram.regs" \
  "$tmp/variants.b33" "$tmp/variants-a.json" "$tmp/variants-b.json" \
  "$tmp/variants-a.ram" "$tmp/variants-a.ram.regs" \
  "$tmp/variants-b.ram" "$tmp/variants-b.ram.regs" \
  "$tmp/variants-a.collect.log" "$tmp/variants-b.collect.log" \
  "$tmp/variants-a.generated.ram" "$tmp/variants-a.generated.ram.regs" \
  "$tmp/variants-b.generated.ram" "$tmp/variants-b.generated.ram.regs" \
  "$tmp/variants-a.keyed.ram" "$tmp/variants-a.keyed.ram.regs" \
  "$tmp/variants-b.keyed.ram" "$tmp/variants-b.keyed.ram.regs" \
  "$tmp/variants-a.keyed-reversed.ram" "$tmp/variants-a.keyed-reversed.ram.regs" \
  "$tmp/variants-b.keyed-reversed.ram" "$tmp/variants-b.keyed-reversed.ram.regs" \
  "$tmp/variants-a.keyed.probes" "$tmp/variants-b.keyed.probes" \
  "$tmp/variants-a.keyed-reversed.probes" "$tmp/variants-b.keyed-reversed.probes" \
  "$tmp/variants.probe" "$tmp/variants-driver.o" "$tmp/variants-driver" \
  "$tmp/generation-switch-generated.c" \
  "$tmp/variants-keyed-reversed.c" "$tmp/reversed-variants-driver.o" \
  "$tmp/reversed-variants-driver" "$tmp/reversed-keyed-source/driver.c" \
  "$tmp/reversed-keyed-source/generation-switch-generated.c" \
  "$tmp/reversed-keyed-source/unknown-driver.c" "$tmp/reversed-keyed-source/keyed.c" \
  "$tmp/reversed-keyed-unknown.o" "$tmp/reversed-keyed-unknown-run" \
  "$tmp/reversed-keyed-unknown.log" \
  "$tmp/variants.c" "$tmp/variants-reversed.c" "$tmp/variants.o" "$tmp/variants-run" \
  "$tmp/operand-b.json" "$tmp/operand-unmaterialized-b.json" \
  "$tmp/operand.o" "$tmp/operand-run" "$tmp/operand.log" \
  "$tmp/base-mismatch-b.json" "$tmp/base-mismatch-keyed.c" \
  "$tmp/base-mismatch-keyed.log" "$tmp/base-mismatch-legacy.c" \
  "$tmp/operand-keyed.c" "$tmp/operand-keyed.log" \
  "$tmp/safety.b33" "$tmp/safety-a.json" "$tmp/safety-b.json" \
  "$tmp/safety-a.log" "$tmp/safety-b.log" "$tmp/safety-stable.c" \
  "$tmp/safety-stable.log" "$tmp/safety-unstable-b.json" \
  "$tmp/safety-unstable.c" "$tmp/safety-unstable.log" \
  "$tmp/trimmed.json" \
  "$tmp/collect.log" "$tmp/generate.log" "$tmp/generated.log" \
  "$tmp/interpreter.log" \
  "$tmp/synthetic.json" "$tmp/synthetic-dup.json" \
  "$tmp/synthetic.c" "$tmp/synthetic-dup.c" \
  "$tmp/synthetic.o" "$tmp/synthetic-dup.o" \
  "$tmp/synthetic-run" "$tmp/synthetic-dup-run" \
  "$tmp/synthetic-a.ram" "$tmp/synthetic-a.ram.regs" \
  "$tmp/synthetic-b.ram" "$tmp/synthetic-b.ram.regs" \
  "$tmp/synthetic-dup-a.ram" "$tmp/synthetic-dup-a.ram.regs" \
  "$tmp/synthetic-dup-b.ram" "$tmp/synthetic-dup-b.ram.regs"; rm -rf "$tmp/reversed-keyed-source"; rmdir "$tmp"' EXIT

"$build/tools/a6502/a6502" generation-local-multi.s "$tmp/multi.b33"
printf '1000 65\n' >"$tmp/a.keys"
printf '1000 66\n' >"$tmp/b.keys"
for name in a b; do
  "$build/tools/a2run/a2run" "$tmp/multi.b33" --collect --limit=20 --frames=150 \
    --key-file="$tmp/$name.keys" --snapshot-at=0380 --snapshot-out="$tmp/$name.ram" \
    --out="$tmp/$name.json" >"$tmp/collect.log" 2>&1
done

apple2tc="$build/tools/apple2tc/apple2tc"
if ! "$apple2tc" "$tmp/multi.b33" --simple-c \
    --run-data="$tmp/a.json" --run-data="$tmp/b.json" >"$tmp/generated.c" \
    2>"$tmp/generate.log"; then
  cat "$tmp/generate.log" >&2
  exit 1
fi
if ! grep -Fq '// Generation-aware summary:' "$tmp/generated.c"; then
  echo "FAIL: missing generation-aware summary" >&2
  exit 1
fi
if grep -Fq '// Materialized generation state ' "$tmp/generated.c"; then
  echo "FAIL: retained per-state generated comments" >&2
  exit 1
fi
digest=$(sha256sum "$tmp/generated.c" | awk '{print $1}')
echo "P0.4 multi-source generated-C SHA-256: $digest"
if [ "$digest" != "fccf0eae8e5c4a4e4a4bb164ea9d574fb36ff47a850e0882cc647684473977b7" ]; then
  echo "FAIL: unexpected multi-source generated-C SHA-256: $digest" >&2
  exit 1
fi
if grep -Fq 's_sites_0500' "$tmp/generated.c" ||
      grep -Fq 's_ram[0x0500]' "$tmp/generated.c"; then
    echo "Expected a single-body entry at \$0500 without variant tables or opcode checks" >&2
    exit 1
fi
"$apple2tc" "$tmp/multi.b33" --simple-c \
  --run-data="$tmp/b.json" --run-data="$tmp/a.json" >"$tmp/reversed.c" \
  2>>"$tmp/generate.log"
cmp "$tmp/generated.c" "$tmp/reversed.c"
cc -std=c11 -I../include -c "$tmp/generated.c" -o "$tmp/generated.o"
c++ "$tmp/generated.o" "$build/lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o" \
  "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" -pthread -lm \
  -o "$tmp/generated-run"
"$apple2tc" "$tmp/multi.b33" --simple-c \
  --run-data="$tmp/a.json" --run-data="$tmp/b.json" >"$tmp/keyed.c"
"$apple2tc" "$tmp/multi.b33" --simple-c \
  --run-data="$tmp/b.json" --run-data="$tmp/a.json" >"$tmp/keyed-reversed.c"
cmp "$tmp/keyed.c" "$tmp/keyed-reversed.c"
cc -std=c11 -I../include -c "$tmp/keyed.c" -o "$tmp/keyed.o"
c++ "$tmp/keyed.o" "$build/lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o" \
  "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" -pthread -lm \
  -o "$tmp/keyed-run"
cc -std=c11 -I../include -c "$tmp/keyed-reversed.c" -o "$tmp/keyed-reversed.o"
c++ "$tmp/keyed-reversed.o" "$build/lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o" \
  "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" -pthread -lm \
  -o "$tmp/keyed-reversed-run"
for name in a b; do
  if ! "$tmp/generated-run" --frames=150 --key-file="$tmp/$name.keys" --snapshot-at=0380 \
      --snapshot-out="$tmp/$name.generated.ram" >"$tmp/generated.log" 2>&1; then
    cat "$tmp/generated.log" >&2
    cat "$tmp/generate.log" >&2
    exit 1
  fi
  if ! "$tmp/keyed-run" --frames=150 --key-file="$tmp/$name.keys" --snapshot-at=0380 \
      --snapshot-out="$tmp/$name.keyed.ram" >"$tmp/generated.log" 2>&1; then
    cat "$tmp/generated.log" >&2
    cat "$tmp/generate.log" >&2
    exit 1
  fi
  if ! "$tmp/keyed-reversed-run" --frames=150 --key-file="$tmp/$name.keys" \
      --snapshot-at=0380 --snapshot-out="$tmp/$name.keyed-reversed.ram" \
      >"$tmp/generated.log" 2>&1; then
    cat "$tmp/generated.log" "$tmp/generate.log" >&2
    exit 1
  fi
  cmp "$tmp/$name.keyed.ram" "$tmp/$name.keyed-reversed.ram"
  cmp "$tmp/$name.keyed.ram.regs" "$tmp/$name.keyed-reversed.ram.regs"
done
cc -std=c11 -I../include -I"$tmp" -c generation-local-multi-unknown-driver.c \
  -o "$tmp/unknown.o"
c++ "$tmp/unknown.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
  -pthread -lm -o "$tmp/unknown-run"
"$tmp/unknown-run" >"$tmp/unknown.log" 2>&1

"$build/tools/a6502/a6502" generation-same-block.s "$tmp/same-block.b33"
"$build/tools/a2run/a2run" "$tmp/same-block.b33" --collect --limit=20 --frames=150 \
  --out="$tmp/same-block.json" >"$tmp/collect.log" 2>&1
"$apple2tc" "$tmp/same-block.b33" --simple-c \
  --run-data="$tmp/same-block.json" >"$tmp/same-block.c" 2>"$tmp/generate.log"
cc -std=c11 -I../include -c "$tmp/same-block.c" -o "$tmp/same-block.o"
c++ "$tmp/same-block.o" "$build/lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o" \
  "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" -pthread -lm \
  -o "$tmp/same-block-run"
"$build/tools/a2run/a2run" "$tmp/same-block.b33" --frames=150 --trace --snapshot-at=0380 \
  --snapshot-out="$tmp/same-block-interpreter.ram" >"$tmp/interpreter.log" 2>&1
"$tmp/same-block-run" --frames=150 --snapshot-at=0380 \
  --snapshot-out="$tmp/same-block-generated.ram" >"$tmp/same-block.log" 2>&1

python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
for name, expected in (("a", 0x11), ("b", 0x22)):
    interpreter = (tmp / f"{name}.ram").read_bytes()
    generated = (tmp / f"{name}.generated.ram").read_bytes()
    keyed = (tmp / f"{name}.keyed.ram").read_bytes()
    assert interpreter[0x200] == generated[0x200] == keyed[0x200] == expected
    regs = [dict(line.split(maxsplit=1) for line in
                 (tmp / f"{name}{suffix}.ram.regs").read_text().splitlines())
            for suffix in ("", ".generated", ".keyed")]
    assert int(regs[0]["pc"], 16) == int(regs[1]["pc"], 16) == 0x380
    for key in ("a", "x", "y", "sp", "status"):
        assert regs[0][key] == regs[1][key], (name, key, regs)
PY
python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
interpreter_ram = (tmp / "same-block-interpreter.ram").read_bytes()
generated_ram = (tmp / "same-block-generated.ram").read_bytes()
for start, end in ((0x0200, 0x0201), (0x0300, 0x030D)):
    assert interpreter_ram[start:end] == generated_ram[start:end], (
        start, interpreter_ram[start:end].hex(), generated_ram[start:end].hex())
expected = dict(line.split(maxsplit=1) for line in
                (tmp / "same-block-interpreter.ram.regs").read_text().splitlines())
actual = dict(line.split(maxsplit=1) for line in
              (tmp / "same-block-generated.ram.regs").read_text().splitlines())
for key in ("pc", "a", "x", "y", "sp", "status"):
    assert expected[key] == actual[key], (key, expected[key], actual[key])
start_cycles = next(
    int(line.split()[0]) for line in (tmp / "interpreter.log").read_text().splitlines()
    if len(line.split()) >= 2 and line.split()[1] == "D43C:")
assert int(expected["cycles"]) - start_cycles == int(actual["cycles"]) - 3
PY
python3 - "$tmp" "$apple2tc" <<'PY'
import copy
import json
import pathlib
import subprocess
import sys
import tempfile

tmp, apple2tc = pathlib.Path(sys.argv[1]), sys.argv[2]
recording = json.loads((tmp / "a.json").read_text())
base = [apple2tc, str(tmp / "multi.b33"), "--simple-c"]

def run(*args):
    return subprocess.run(base + list(args), capture_output=True)

one = run(f"--run-data={tmp / 'a.json'}")
duplicate = run(f"--run-data={tmp / 'a.json'}", f"--run-data={tmp / 'a.json'}")
assert one.returncode == duplicate.returncode == 0, (one.stderr, duplicate.stderr)
assert one.stdout == duplicate.stdout

with tempfile.TemporaryDirectory(dir=tmp) as directory:
    directory = pathlib.Path(directory)
    def check(data, expected, *extra):
        path = directory / "other.json"
        path.write_text(json.dumps(data))
        result = run(f"--run-data={tmp / 'a.json'}", f"--run-data={path}", *extra)
        assert result.returncode != 0 and expected in result.stderr, result.stderr

    changed = copy.deepcopy(recording)
    changed["BaseStats"]["startRegs"]["a"] ^= 1
    check(changed, b"Incompatible run-data startup registers")
    changed = copy.deepcopy(recording)
    changed["Disk2Mounted"] = not changed["Disk2Mounted"]
    check(changed, b"Incompatible run-data machine mapping (Disk2Mounted)")
    changed = copy.deepcopy(recording)
    del changed["Disk2Mounted"]
    check(changed, b"Incompatible run-data machine mapping")
    # One negative test per startup-mapping field (plan B3): the refusal names it.
    for key, value in recording.get("LanguageCardStart", {}).items():
        if isinstance(value, list) and not value:
            continue
        changed = copy.deepcopy(recording)
        if isinstance(value, bool):
            changed["LanguageCardStart"][key] = not value
        elif key == "bank":
            changed["LanguageCardStart"][key] = 3 - value  # 1 and 2 are the only banks
        elif isinstance(value, int):
            changed["LanguageCardStart"][key] = value ^ 1
        else:
            changed["LanguageCardStart"][key] = [value[0] ^ 1] + value[1:]
        check(changed, f"Incompatible run-data machine mapping (LanguageCardStart.{key})".encode())
    for invalid_variants in (
        [{"pc": 0x10000, "opcodes": [0xea]}],
        [{"pc": 0x0300, "opcodes": [0x100]}],
        [{"pc": 0x0300, "operands": [0]}],
    ):
        changed = copy.deepcopy(recording)
        changed["InstructionVariants"] = invalid_variants
        check(changed, b"Invalid InstructionVariants")
    changed = copy.deepcopy(recording)
    del changed["BaseStats"]
    changed["generations"] = []
    check(changed, b"no startup registers")

    legacy = copy.deepcopy(recording)
    del legacy["Disk2Mounted"]
    first, second = directory / "legacy-a.json", directory / "legacy-b.json"
    first.write_text(json.dumps(legacy))
    second.write_text(json.dumps(legacy))
    inputs = [f"--run-data={first}", f"--run-data={second}"]
    # Since IR plan I10 an old-format recording takes the single-state path,
    # which refuses several --run-data files.
    missing = run(*inputs)
    assert missing.returncode != 0 and b"lacks Disk2Mounted" in missing.stderr, missing.stderr
    assert b"Multiple --run-data files require generation output" in missing.stderr, \
        missing.stderr

    image = directory / "code-at.b33"
    assembled = subprocess.run([str(pathlib.Path(apple2tc).parents[1] / "a6502" / "a6502"),
                                "generation-code-at.s", str(image)], capture_output=True)
    assert assembled.returncode == 0, assembled.stderr
    first, second = directory / "code-a.json", directory / "code-b.json"
    collected = subprocess.run([str(pathlib.Path(apple2tc).parents[1] / "a2run" / "a2run"),
                                str(image), "--collect", "--limit=20", "--frames=150",
                                f"--out={first}"], capture_output=True)
    assert collected.returncode == 0, collected.stderr
    second.write_bytes(first.read_bytes())
    code_at = directory / "edges.txt"
    code_at.write_text("$0400 $0500\n")
    generated = subprocess.run(
        [apple2tc, str(image), "--simple-c", f"--run-data={first}",
         f"--run-data={second}", f"--code-at={code_at}"], capture_output=True)
    assert generated.returncode == 0, generated.stderr
    assert b"case 0x0500:" in generated.stdout

    tools = pathlib.Path(apple2tc).parents[1]
    trimmed = tmp / "trimmed.json"
    subprocess.run(
        [sys.executable, str(tools.parent.parent / "tools" / "runtrim.py"),
         str(tmp / "a.json"), str(trimmed), "--generations", "1"],
        check=True, capture_output=True)
    original = json.loads((tmp / "a.json").read_text())
    trimmed_data = json.loads(trimmed.read_text())
    assert len(trimmed_data["generations"]) == 1
    for field in ("BaseStats", "Disk2Mounted", "BranchTargets", "Branches", "FirstInstructions"):
        assert trimmed_data[field] == original[field]
    assert trimmed_data["InstructionVariants"] == original["InstructionVariants"]

    runtrim = tools.parent.parent / "tools" / "runtrim.py"
    compact_input = directory / "legacy-compact.json"
    compact_output = directory / "compact.json"
    compact_fixture = {
        "Disk2Mounted": True,
        "generations": [
            {"regs": {}, "code": [{"addr": 0x1000, "bytes": [1, 2, 3]}]},
            {"regs": {}, "code": [{"addr": 0x1000, "bytes": [1, 2, 3]}]},
            {"regs": {}, "code": [{"addr": 0x1000, "bytes": [1, 4, 3]}]},
        ],
        "GenerationInstructionEvidence": {
            "version": 1,
            "generations": [{
                "generation": 0,
                "sites": [{
                    "pc": 0x1000,
                    "firstBytes": [0xa9, 1, 0x60],
                    "differentOpcode": {"bytes": [0xea, 1, 0x60]},
                    "ambiguousLegacyOperandChange": {"bytes": [0xd0, 2, 0x60]},
                    "sameOpcodeDifferentOperands": {"bytes": [0xa9, 2, 0x60]},
                }],
            }],
        },
        "ExecutedInstructionVariants": {"ignored": True},
    }
    compact_input.write_text(json.dumps(compact_fixture))
    compacted = subprocess.run(
        [sys.executable, str(runtrim), "--compact", str(compact_input), str(compact_output)],
        capture_output=True)
    assert compacted.returncode == 0, compacted.stderr
    compacted_data = json.loads(compact_output.read_text())
    assert compacted_data["InstructionVariants"] == [
        {"pc": 0x1000, "opcodes": [0xd0, 0xea], "operands": [1]}
    ]
    assert compacted_data["generations"] == [
        {"regs": {}, "code": [{"addr": 0x1000, "bytes": [1, 2, 3]}]},
        {"regs": {}, "code": [{"addr": 0x1001, "bytes": [4]}]},
    ]
    assert "GenerationInstructionEvidence" not in compacted_data
    assert "ExecutedInstructionVariants" not in compacted_data

    compact_fixture.pop("Disk2Mounted")
    compact_input.write_text(json.dumps(compact_fixture))
    missing_disk = subprocess.run(
        [sys.executable, str(runtrim), "--compact", str(compact_input),
         str(compact_output)], capture_output=True)
    assert missing_disk.returncode != 0 and b"lacks Disk2Mounted" in missing_disk.stderr
    supplied_disk = subprocess.run(
        [sys.executable, str(runtrim), "--compact", "--disk2-mounted=false",
         str(compact_input), str(compact_output)], capture_output=True)
    assert supplied_disk.returncode == 0, supplied_disk.stderr
    assert json.loads(compact_output.read_text())["Disk2Mounted"] is False

    disk = directory / "empty.dsk"
    disk.write_bytes(bytes(143360))
    boot_rom = bytearray([0xea] * 0x3000)
    boot_rom[0x2ffc:0x2ffe] = bytes([0x3c, 0xd4])
    boot_path = directory / "boot.rom"
    boot_path.write_bytes(boot_rom)
    mounted = directory / "mounted.json"
    collected = subprocess.run(
        [str(tools / "a2run" / "a2run"), str(tmp / "multi.b33"), f"--disk1={disk}",
         f"--rom={boot_path}", "--collect", "--limit=20", "--frames=150",
         f"--key-file={tmp / 'a.keys'}", f"--out={mounted}"], capture_output=True)
    assert collected.returncode == 0, collected.stderr
    assert json.loads(mounted.read_text())["Disk2Mounted"] is True
    second.write_bytes(mounted.read_bytes())
    inputs = [f"--run-data={mounted}", f"--run-data={second}"]
    assert run(*inputs).returncode == 0

    rom = bytearray([0xea] * 0x1000)
    program = bytes([
        0xad, 0x00, 0xc0,       # Consume the initial carriage return.
        0x2c, 0x10, 0xc0,
        0xad, 0x00, 0xc0,       # Wait for the scheduled key.
        0x10, 0xfb,
        0x8d, 0xf0, 0x02,
        0x2c, 0x10, 0xc0,
        0xad, 0xf0, 0x02,
        0x29, 0x7f,
        0xc9, 0x41,
        0xf0, 0x06,
        0x4c, 0x30, 0xf0,
    ])
    rom[:len(program)] = program
    rom[0x20:0x26] = bytes([0xa9, 0x42, 0x8d, 0x00, 0x02, 0x4c])
    rom[0x26:0x29] = bytes([0x25, 0xf0, 0xea])
    rom[0x30:0x36] = bytes([0xa9, 0x43, 0x8d, 0x00, 0x02, 0x4c])
    rom[0x36:0x38] = bytes([0x35, 0xf0])
    rom[0xffc:0xffe] = bytes([0x00, 0xf0])
    rom_path = directory / "input.rom"
    rom_path.write_bytes(rom)
    rom_records, rom_keys = [], []
    for name, key, snapshot in (("a", 65, "f025"), ("b", 66, "f035")):
        key_path = directory / f"rom-{name}.keys"
        key_path.write_text(f"30 {key}\n")
        rom_record = directory / f"rom-{name}.json"
        recorded = subprocess.run(
            [str(tools / "a2run" / "a2run"), f"--rom={rom_path}", "--from-rom",
             "--collect", "--frames=150", f"--key-file={key_path}",
             f"--snapshot-at={snapshot}", f"--snapshot-out={directory / f'rom-{name}.ram'}",
             f"--out={rom_record}"], capture_output=True)
        assert recorded.returncode == 0, recorded.stderr
        rom_records.append(rom_record)
        rom_keys.append(key_path)
    observed_rom_entries = [
        {item[0] for item in json.loads(record.read_text())["FirstInstructions"]}
        for record in rom_records
    ]
    assert 0xf030 not in observed_rom_entries[0] and 0xf030 in observed_rom_entries[1]
    rom_command = [apple2tc, str(rom_path), "--rom", "--simple-c",
                   *(f"--run-data={record}" for record in rom_records)]
    generated = subprocess.run(rom_command, capture_output=True)
    assert generated.returncode == 0, generated.stderr
    assert b"case 0xf000:" in generated.stdout and b"case 0xf030:" in generated.stdout
    reversed_rom = subprocess.run(
        [apple2tc, str(rom_path), "--rom", "--simple-c",
         *(f"--run-data={record}" for record in reversed(rom_records))],
        capture_output=True)
    assert reversed_rom.returncode == 0 and reversed_rom.stdout == generated.stdout
    keyed_rom = subprocess.run(
        [apple2tc, str(rom_path), "--rom", "--simple-c",
         *(f"--run-data={record}" for record in rom_records)],
        capture_output=True)
    assert keyed_rom.returncode == 0, keyed_rom.stderr
    assert b"case 0xf030:" in keyed_rom.stdout
    assert b"Unsupported local generation at $f030" not in keyed_rom.stderr
    (directory / "rom-generated.c").write_bytes(generated.stdout)
    (directory / "rom-keyed.c").write_bytes(keyed_rom.stdout)
    obj, executable = directory / "rom.o", directory / "rom-run"
    subprocess.run(["cc", "-std=c11", "-I../include", "-c",
                    str(directory / "rom-generated.c"), "-o", str(obj)], check=True)
    build = tools.parent
    subprocess.run(["c++", str(obj),
                    str(build / "lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o"),
                    str(build / "lib/a2host/liba2host.a"),
                    str(build / "lib/a2io/liba2io.a"), "-pthread", "-lm",
                    "-o", str(executable)], check=True)
    for name, key, expected, snapshot in (
            ("a", rom_keys[0], 0x42, "f025"), ("b", rom_keys[1], 0x43, "f035")):
        generated_ram = directory / f"rom-{name}.generated.ram"
        execution = subprocess.run(
            [str(executable), "--frames=150", f"--key-file={key}",
             f"--snapshot-at={snapshot}", f"--snapshot-out={generated_ram}"],
            capture_output=True)
        assert execution.returncode == 0, execution.stderr
        assert generated_ram.read_bytes()[0x200] == expected
        assert (directory / f"rom-{name}.ram").read_bytes()[0x200] == expected
    subprocess.run(["cc", "-std=c11", "-I../include", "-c",
                    str(directory / "rom-keyed.c"), "-o", str(obj)], check=True)
    conflicting = json.loads(rom_records[0].read_text())
    next(item for item in conflicting["FirstInstructions"] if item[0] == 0xf000)[1] ^= 1
    rom_records[1].write_text(json.dumps(conflicting))
    conflict = subprocess.run(rom_command, capture_output=True)
    assert conflict.returncode != 0 and b"conflicts with the input ROM" in conflict.stderr

    dynamic_image = directory / "dynamic.b33"
    assembled = subprocess.run([str(tools / "a6502" / "a6502"),
                                "generation-local-multi-dynamic.s", str(dynamic_image)],
                               capture_output=True)
    assert assembled.returncode == 0, assembled.stderr
    inputs = []
    for name in ("a", "b"):
        recording, snapshot = directory / f"dynamic-{name}.json", directory / f"dynamic-{name}.ram"
        collected = subprocess.run(
            [str(tools / "a2run" / "a2run"), str(dynamic_image), "--collect", "--limit=20",
             "--frames=150", "--snapshot-at=0380", f"--snapshot-out={snapshot}",
             f"--out={recording}"], capture_output=True)
        assert collected.returncode == 0, collected.stderr
        assert snapshot.read_bytes()[0x200:0x202] == bytes([0x55, 0x66])
        instructions = json.loads(recording.read_text())["FirstInstructions"]
        assert next(item for item in instructions if item[0] == 0x600)[4] is True
        inputs.append(f"--run-data={recording}")
    generated = subprocess.run(
        [apple2tc, str(dynamic_image), "--simple-c", *inputs],
        capture_output=True)
    assert generated.returncode == 0, generated.stderr
    source = directory / "dynamic.c"
    source.write_bytes(generated.stdout)
    subprocess.run(["cc", "-std=c11", "-I../include", "-c", str(source),
                    "-o", str(obj)], check=True)
    subprocess.run(["c++", str(obj),
                    str(build / "lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o"),
                    str(build / "lib/a2host/liba2host.a"), str(build / "lib/a2io/liba2io.a"),
                    "-pthread", "-lm", "-o", str(executable)], check=True)
    generated_ram = directory / "dynamic-generated.ram"
    execution = subprocess.run([str(executable), "--frames=150", "--snapshot-at=0380",
                                f"--snapshot-out={generated_ram}"], capture_output=True)
    assert execution.returncode == 0, (execution.stderr, generated.stderr)
    assert generated_ram.read_bytes()[0x200:0x202] == bytes([0x55, 0x66])
PY
"$build/tools/a6502/a6502" generation-local-multi-variants.s "$tmp/variants.b33"
for name in a b; do
  "$build/tools/a2run/a2run" "$tmp/variants.b33" --collect --limit=20 --frames=150 --trace \
    --key-file="$tmp/$name.keys" --snapshot-at=0380 \
    --snapshot-out="$tmp/variants-$name.ram" --out="$tmp/variants-$name.json" \
    >"$tmp/variants-$name.collect.log" 2>&1
done
if ! "$apple2tc" "$tmp/variants.b33" --simple-c \
    --run-data="$tmp/variants-a.json" --run-data="$tmp/variants-b.json" \
    >"$tmp/variants.c" 2>"$tmp/generate.log"; then
  cat "$tmp/generate.log" >&2
  exit 1
fi
"$apple2tc" "$tmp/variants.b33" --simple-c \
  --run-data="$tmp/variants-b.json" --run-data="$tmp/variants-a.json" \
  >"$tmp/variants-reversed.c" 2>>"$tmp/generate.log"
cmp "$tmp/variants.c" "$tmp/variants-reversed.c"
"$apple2tc" "$tmp/variants.b33" --simple-c \
  --run-data="$tmp/variants-a.json" --run-data="$tmp/variants-b.json" >"$tmp/keyed.c"
"$apple2tc" "$tmp/variants.b33" --simple-c \
  --run-data="$tmp/variants-b.json" --run-data="$tmp/variants-a.json" \
  >"$tmp/variants-keyed-reversed.c"
cmp "$tmp/keyed.c" "$tmp/variants-keyed-reversed.c"
cp "$tmp/keyed.c" "$tmp/generation-switch-generated.c"
cc -std=c11 -I../include -I"$tmp" -c generation-switch-yield-driver.c \
  -o "$tmp/variants-driver.o"
c++ "$tmp/variants-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/variants-driver"
mkdir "$tmp/reversed-keyed-source"
cp "$tmp/variants-keyed-reversed.c" \
  "$tmp/reversed-keyed-source/generation-switch-generated.c"
cp generation-switch-yield-driver.c "$tmp/reversed-keyed-source/driver.c"
cc -std=c11 -I../include -I"$tmp/reversed-keyed-source" -c \
  "$tmp/reversed-keyed-source/driver.c" -o "$tmp/reversed-variants-driver.o"
c++ "$tmp/reversed-variants-driver.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/reversed-variants-driver"
cat >"$tmp/variants.probe" <<'PROBE'
probe finish() { stop }
install finish at $0380
PROBE
cc -std=c11 -I../include -I"$tmp" -c generation-local-keyed-unknown-driver.c \
  -o "$tmp/keyed-unknown.o"
c++ "$tmp/keyed-unknown.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
  -pthread -lm -o "$tmp/keyed-unknown-run"
if "$tmp/keyed-unknown-run" >"$tmp/keyed-unknown.log" 2>&1; then
  echo "Expected an unseen keyed variant at \$0600 to fail closed" >&2
  exit 1
fi
grep -q 'Invalid local code at \$0600' "$tmp/keyed-unknown.log"
cp generation-local-keyed-unknown-driver.c "$tmp/reversed-keyed-source/unknown-driver.c"
cp "$tmp/variants-keyed-reversed.c" "$tmp/reversed-keyed-source/keyed.c"
cc -std=c11 -I../include -I"$tmp/reversed-keyed-source" -c \
  "$tmp/reversed-keyed-source/unknown-driver.c" -o "$tmp/reversed-keyed-unknown.o"
c++ "$tmp/reversed-keyed-unknown.o" "$build/lib/a2host/liba2host.a" \
  "$build/lib/a2io/liba2io.a" -pthread -lm -o "$tmp/reversed-keyed-unknown-run"
if "$tmp/reversed-keyed-unknown-run" >"$tmp/reversed-keyed-unknown.log" 2>&1; then
  echo "Expected reversed keyed output to reject an unseen variant at \$0600" >&2
  exit 1
fi
grep -q 'Invalid local code at \$0600' "$tmp/reversed-keyed-unknown.log"
cc -std=c11 -I../include -c "$tmp/variants.c" -o "$tmp/variants.o"
c++ "$tmp/variants.o" "$build/lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o" \
  "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" -pthread -lm \
  -o "$tmp/variants-run"
for name in a b; do
  if ! "$tmp/variants-run" --frames=150 --key-file="$tmp/$name.keys" --snapshot-at=0380 \
      --snapshot-out="$tmp/variants-$name.generated.ram" >"$tmp/generated.log" 2>&1; then
    cat "$tmp/generated.log" "$tmp/generate.log" >&2
    exit 1
  fi
  start_cycle=$(awk '$2 == "D43C:" { print $1; exit }' \
    "$tmp/variants-$name.collect.log")
  if ! "$tmp/variants-driver" "$tmp/variants.probe" \
      "$tmp/variants-$name.keyed.probes" "$tmp/variants-$name.keyed.ram" 1 \
      "--key-file=$tmp/$name.keys" "--key-offset=$start_cycle" \
      >"$tmp/generated.log" 2>&1; then
    cat "$tmp/generated.log" "$tmp/generate.log" >&2
    exit 1
  fi
  if ! "$tmp/reversed-variants-driver" "$tmp/variants.probe" \
      "$tmp/variants-$name.keyed-reversed.probes" \
      "$tmp/variants-$name.keyed-reversed.ram" 1 \
      "--key-file=$tmp/$name.keys" "--key-offset=$start_cycle" \
      >"$tmp/generated.log" 2>&1; then
    cat "$tmp/generated.log" "$tmp/generate.log" >&2
    exit 1
  fi
  cmp "$tmp/variants-$name.keyed.probes" "$tmp/variants-$name.keyed-reversed.probes"
  cmp "$tmp/variants-$name.keyed.ram" "$tmp/variants-$name.keyed-reversed.ram"
  cmp "$tmp/variants-$name.keyed.ram.regs" \
    "$tmp/variants-$name.keyed-reversed.ram.regs"
done
# One recording holding both variants: A's first instructions, the union of
# branch data, both generations, and every address whose first opcode differs
# listed under InstructionVariants. The duplicate copy also repeats the shared
# generation, which must not change the generated code.
python3 - "$tmp" <<'PY'
import json
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
a = json.loads((tmp / "variants-a.json").read_text())
b = json.loads((tmp / "variants-b.json").read_text())
first = {}
opcodes = {}
for recording in (a, b):
    for item in recording["FirstInstructions"]:
        first.setdefault(item[0], item)
        opcodes.setdefault(item[0], set()).add(item[1])
merged = json.loads(json.dumps(a))
merged["FirstInstructions"] = [first[addr] for addr in sorted(first)]
merged["BranchTargets"] = sorted(set(a["BranchTargets"]) | set(b["BranchTargets"]))
origins = set(a["Branches"]) | set(b["Branches"])
merged["Branches"] = {
    origin: sorted(set(a["Branches"].get(origin, [])) | set(b["Branches"].get(origin, [])))
    for origin in sorted(origins, key=int)}
merged["InstructionVariants"] = [
    {"pc": addr, "opcodes": sorted(ops)}
    for addr, ops in sorted(opcodes.items()) if len(ops) > 1]
merged["generations"] = a["generations"] + b["generations"][1:]
(tmp / "synthetic.json").write_text(json.dumps(merged))
duplicate = dict(merged)
duplicate["generations"] = a["generations"] + b["generations"]
(tmp / "synthetic-dup.json").write_text(json.dumps(duplicate))
PY
for file in synthetic synthetic-dup; do
  "$apple2tc" "$tmp/variants.b33" --simple-c \
    --run-data="$tmp/$file.json" >"$tmp/$file.c" 2>"$tmp/generate.log" || {
      cat "$tmp/generate.log" >&2
      exit 1
    }
  # The header comments name the source recordings; the code must match {A,B}.
  diff <(grep -v '^//' "$tmp/variants.c") <(grep -v '^//' "$tmp/$file.c")
  cc -std=c11 -I../include -c "$tmp/$file.c" -o "$tmp/$file.o"
  c++ "$tmp/$file.o" "$build/lib/a2host/CMakeFiles/a2host_console.dir/console_main.c.o" \
    "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" -pthread -lm \
    -o "$tmp/$file-run"
  for name in a b; do
    "$tmp/$file-run" --frames=150 --key-file="$tmp/$name.keys" --snapshot-at=0380 \
      --snapshot-out="$tmp/$file-$name.ram" >"$tmp/generated.log" 2>&1 || {
        cat "$tmp/generated.log" "$tmp/generate.log" >&2
        exit 1
      }
    cmp "$tmp/variants-$name.generated.ram" "$tmp/$file-$name.ram"
    cmp "$tmp/variants-$name.generated.ram.regs" "$tmp/$file-$name.ram.regs"
  done
done
python3 - "$tmp" <<'PY'
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
for name in ("a", "b"):
    interpreter = (tmp / f"variants-{name}.ram").read_bytes()
    generated = (tmp / f"variants-{name}.generated.ram").read_bytes()
    keyed = (tmp / f"variants-{name}.keyed.ram").read_bytes()
    assert interpreter[0x200] == generated[0x200] == keyed[0x200] == 0x55
    regs = [dict(line.split(maxsplit=1) for line in
                 (tmp / f"variants-{name}{suffix}.ram.regs").read_text().splitlines())
            for suffix in ("", ".generated", ".keyed")]
    for key in ("pc", "a", "x", "y", "sp", "status"):
        assert regs[0][key] == regs[1][key], (name, key, regs)
        assert regs[0][key] == regs[2][key], (name, key, regs)
    collect_lines = (tmp / f"variants-{name}.collect.log").read_text().splitlines()
    start_cycles = next(
        int(line.split()[0]) for line in collect_lines
        if len(line.split()) >= 2 and line.split()[1] == "D43C:")
    expected_cycles = int(regs[0]["cycles"]) - start_cycles
    assert expected_cycles == int(regs[2]["cycles"]) - 3, (
        name, expected_cycles, regs[2]["cycles"])
PY
python3 - "$tmp" <<'PY'
import json
import pathlib
import sys

tmp = pathlib.Path(sys.argv[1])
recording = json.loads((tmp / "variants-a.json").read_text())
instruction = next(item for item in recording["FirstInstructions"] if item[0] == 0x600)
instruction[2] = 0x66
next(item for item in recording["FirstInstructions"] if item[0] == 0x602)[2] = 0x66
(tmp / "operand-b.json").write_text(json.dumps(recording))
PY
cp "$tmp/operand-b.json" "$tmp/operand-unmaterialized-b.json"
"$apple2tc" "$tmp/variants.b33" --simple-c \
  --run-data="$tmp/variants-a.json" --run-data="$tmp/operand-b.json" \
  >"$tmp/generated.c" 2>"$tmp/generate.log"
if grep -q 'Unsupported local generation at .*: ' "$tmp/generate.log"; then
  echo "Reason diagnostics should be silent without A2TC_VERBOSE=1" >&2
  exit 1
fi
A2TC_VERBOSE=1 "$apple2tc" "$tmp/variants.b33" --simple-c \
  --run-data="$tmp/variants-a.json" --run-data="$tmp/operand-b.json" \
  >/dev/null 2>"$tmp/generate.log"
grep -q 'Unsupported local generation at \$0600: unmaterialized first observation' \
  "$tmp/generate.log"
cc -std=c11 -I../include -I"$tmp" -c generation-local-multi-operand-driver.c \
  -o "$tmp/operand.o"
c++ "$tmp/operand.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
  -pthread -lm -o "$tmp/operand-run"
for value in 55 66 77; do
  if "$tmp/operand-run" "$value" "$value" >"$tmp/operand.log" 2>&1; then
    echo "Expected unmaterialized first-observation conflict to fail closed" >&2
    exit 1
  fi
  grep -q 'Unsupported local generation at \$0600' "$tmp/operand.log"
done
python3 - "$tmp/operand-b.json" <<'PY'
import json
import pathlib
import sys

path = pathlib.Path(sys.argv[1])
recording = json.loads(path.read_text())
recording["generations"][0]["code"].extend([
    {"addr": 0x601, "bytes": [0x66]},
    {"addr": 0x603, "bytes": [0x66]},
])
path.write_text(json.dumps(recording))
PY
A2TC_VERBOSE=1 "$apple2tc" "$tmp/variants.b33" --simple-c \
  --run-data="$tmp/variants-a.json" --run-data="$tmp/operand-b.json" \
  >"$tmp/generated.c" 2>"$tmp/generate.log"
grep -Fq 'Unsupported local generation at $0600: site bytes do not distinguish bodies' \
  "$tmp/generate.log"
cc -std=c11 -I../include -I"$tmp" -c generation-local-multi-operand-driver.c \
  -o "$tmp/operand.o"
c++ "$tmp/operand.o" "$build/lib/a2host/liba2host.a" "$build/lib/a2io/liba2io.a" \
  -pthread -lm -o "$tmp/operand-run"
for values in "55 55" "55 66" "66 55" "66 66"; do
  read -r first second <<<"$values"
  if "$tmp/operand-run" "$first" "$second" >"$tmp/operand.log" 2>&1; then
    echo "Expected unmaterialized operand observation to fail closed" >&2
    exit 1
  fi
  grep -q 'Unsupported local generation at \$0600' "$tmp/operand.log"
done

python3 - "$tmp/variants-b.json" "$tmp/base-mismatch-b.json" <<'PY'
import json
import pathlib
import sys

source, destination = map(pathlib.Path, sys.argv[1:])
recording = json.loads(source.read_text())
block = next(block for generation in recording["generations"]
             for block in generation["code"] if block["addr"] == 0x600)
block["bytes"] = [0x4c, 0x55]
instruction = next(item for item in recording["FirstInstructions"] if item[0] == 0x600)
instruction[1:] = [0x4c, 0x55, 0xa0, False]
recording["FirstInstructions"] = [
    item for item in recording["FirstInstructions"] if item[0] != 0x602]
destination.write_text(json.dumps(recording))
PY
A2TC_VERBOSE=1 "$apple2tc" "$tmp/variants.b33" --simple-c \
  --run-data="$tmp/variants-a.json" --run-data="$tmp/base-mismatch-b.json" \
  >"$tmp/base-mismatch-keyed.c" 2>"$tmp/base-mismatch-keyed.log"
"$apple2tc" "$tmp/variants.b33" --simple-c \
  --run-data="$tmp/variants-a.json" --run-data="$tmp/base-mismatch-b.json" \
  >"$tmp/base-mismatch-legacy.c"
if grep -Fq 'Unsupported local generation at $0600: base block mismatch' \
    "$tmp/base-mismatch-keyed.log"; then
  echo "Keyed generation rejected a materialized block-size variant" >&2
  exit 1
fi
grep -Fq 'case 0x0600: {' "$tmp/base-mismatch-keyed.c"
grep -Fq 'switch (select_variant(s_sites_0600' "$tmp/base-mismatch-keyed.c"
grep -Fq 'case 0x0600: {' "$tmp/base-mismatch-legacy.c"

A2TC_VERBOSE=1 "$apple2tc" "$tmp/variants.b33" --simple-c \
  --run-data="$tmp/variants-a.json" --run-data="$tmp/operand-unmaterialized-b.json" \
  >"$tmp/operand-keyed.c" 2>"$tmp/operand-keyed.log"
grep -Fq 'Unsupported local generation at $0600: unmaterialized first observation' \
  "$tmp/operand-keyed.log"
grep -A3 -F 'case 0x0600:' "$tmp/operand-keyed.c" |
  grep -Fq 'error_handler(s_pc);'

"$build/tools/a6502/a6502" generation-keyed-safety.s "$tmp/safety.b33"
for name in a b; do
  "$build/tools/a2run/a2run" "$tmp/safety.b33" --collect --limit=20 --frames=150 \
    --key-file="$tmp/$name.keys" --out="$tmp/safety-$name.json" \
    >"$tmp/safety-$name.log" 2>&1
done
A2TC_VERBOSE=1 "$apple2tc" "$tmp/safety.b33" --simple-c \
  --run-data="$tmp/safety-a.json" --run-data="$tmp/safety-b.json" \
  >"$tmp/safety-stable.c" 2>"$tmp/safety-stable.log"
if grep -Fq 'Unsupported local generation at $0710:' "$tmp/safety-stable.log"; then
  echo "Keyed generation rejected a stable introduced block" >&2
  exit 1
fi
grep -Fq 'case 0x0710:' "$tmp/safety-stable.c"
python3 - "$tmp/safety-b.json" "$tmp/safety-unstable-b.json" <<'PY'
import json
import pathlib
import sys

source, destination = map(pathlib.Path, sys.argv[1:])
recording = json.loads(source.read_text())
recording["generations"][0]["code"].append({"addr": 0x710, "bytes": [0x60]})
recording["FirstInstructions"] = [
    item for item in recording["FirstInstructions"] if item[0] not in (0x710, 0x712, 0x715)]
recording["FirstInstructions"].append([0x710, 0x60, 0, 0, False])
destination.write_text(json.dumps(recording))
PY
A2TC_VERBOSE=1 "$apple2tc" "$tmp/safety.b33" --simple-c \
  --run-data="$tmp/safety-a.json" --run-data="$tmp/safety-unstable-b.json" \
  >"$tmp/safety-unstable.c" 2>"$tmp/safety-unstable.log"
# The dropped state (LDA at $0710, never executed) is not a contradiction, so the
# entry stays plain; it must check the kept RTS byte before running (plan A4).
grep -Fq 'introduced block is not stable' "$tmp/safety-unstable.log" && exit 1
grep -Fq 'if (s_ram[0x0710] != 0x60) {' "$tmp/safety-unstable.c"
grep -A4 -F 'case 0x0710:' "$tmp/safety-unstable.c" |
  grep -Fq 'error_handler(s_pc);'
echo "Local multi-recording paths match the interpreter"
