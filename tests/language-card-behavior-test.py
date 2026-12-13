#!/usr/bin/env python3
"""Language-card behaviour fixtures (plan Stage L6).

Each case is assembled, collected with a2run (mapping-aware), generated with
apple2tc (store units), compiled with the stop-address driver,
and compared with the interpreter snapshot at the same PC: registers and the
memory ranges the case names. A case's ranges include $D000-$FFFF when the card
contents visible at the stop matter.

Usage: language-card-behavior-test.py <build-dir>
"""
import os
import pathlib
import re
import subprocess
import sys
import tempfile


build = pathlib.Path(sys.argv[1]).resolve()
# Optional "--backend=simple-c|irc1" and "--opt=-O0|-O1|..." (IR-C only).
backend = "simple-c"
ir_opt = "-O0"
for option in sys.argv[2:]:
    if option.startswith("--backend="):
        backend = option.split("=", 1)[1]
    elif option.startswith("--opt="):
        ir_opt = option.split("=", 1)[1]
    else:
        sys.exit(f"unknown option {option}")
if backend not in ("simple-c", "irc1"):
    sys.exit(f"unknown backend {backend}")
BACKEND_ARGS = ("--irc1", *ir_opt.split()) if backend == "irc1" else ("--simple-c",)
C_STD = "-std=gnu11" if backend == "irc1" else "-std=c11"
tests = pathlib.Path(__file__).resolve().parent
assembler = build / "tools/a6502/a6502"
runner = build / "tools/a2run/a2run"
apple2tc = build / "tools/apple2tc/apple2tc"
a2host = build / "lib/a2host/liba2host.a"
a2io = build / "lib/a2io/liba2io.a"

# (name, source, stop PC, [(start, end)) ranges, minimum store units or None)
cases = (
    # 1. Two banks at $D000; the BRK vector in HIGH RAM (legacy defect, Sec 3.5).
    ("lc-two-banks", "language-card.s", 0x039B,
     ((0x0200, 0x0210), (0xD000, 0xE010), (0xE000, 0xE010)), None),
    # 2. Write RAM under read ROM, execute ROM, switch to RAM and execute RAM.
    ("lc-rom-write-ram", "lc-rom-write-ram.s", 0x0380,
     ((0x0200, 0x0202), (0xFF58, 0xFF5B), (0xE000, 0x10000)), True),
    # 3. HIGH code called with bank 1 and bank 2 selected.
    ("lc-high-shared", "lc-high-shared.s", 0x0380,
     ((0x0200, 0x0202), (0xE100, 0xE102), (0xE000, 0x10000)), True),
    # 4. Writes while write-protected leave the bank code unchanged.
    ("lc-protect", "lc-protect.s", 0x0380,
     ((0x0200, 0x0201), (0xD000, 0xD003), (0xD000, 0xE000)), True),
    # 5. Switch to ROM from RAM code, and bank 1 to bank 2 from bank 1 code.
    ("lc-trampoline", "lc-trampoline.s", 0x0380,
     ((0x0200, 0x0202), (0x0201, 0x0202), (0xD100, 0xD106), (0xFF55, 0xFF5B)), True),
    # 6. Self-modifying operand in HIGH (local variant).
    ("lc-selfmod", "lc-selfmod.s", 0x0380,
     ((0x0200, 0x0202), (0xE300, 0xE303), (0xE000, 0x10000)), True),
    # T3. Opcode changes at one PC inside HIGH: a store-unit site table.
    ("lc-selfmod-opcode", "lc-selfmod-opcode.s", 0x0380,
     ((0x0200, 0x0203), (0xE300, 0xE303), (0xE000, 0x10000)), True),
    # T4. Fixed entry opcode, later opcode changes inside HIGH.
    ("lc-selfmod-tail", "lc-selfmod-tail.s", 0x0380,
     ((0x0200, 0x0203), (0xE310, 0xE314), (0xE000, 0x10000)), True),
    # T1. Code from bank 1, bank 2 and HIGH in one recording.
    ("lc-all-stores", "lc-all-stores.s", 0x0380,
     ((0x0200, 0x0204), (0xD000, 0xD003), (0xE000, 0x10000)), True),
    # 7. BRK through a vector in card RAM.
    ("lc-vector", "lc-vector.s", 0x0380,
     ((0x0200, 0x0204), (0x0300, 0x0310), (0xE400, 0xE406), (0xFFFE, 0x10000)), True),
    # 8. Latch: odd switches at different addresses enable writes; a routine in
    #    HIGH RAM changes the latch.
    ("lc-latch", "lc-latch.s", 0x0380,
     ((0x0200, 0x0202), (0xD000, 0xD003), (0xE500, 0xE506)), True),
)

# Text that a case's generated C must contain (the mechanism under test).
must_contain = {
    "lc-selfmod-opcode": ["select_variant_upper("],
    "lc-selfmod-tail": ["ram_peek(0xe310)"],
}

# Plan T2: the same PC holds different opcodes in different stores (BANK1 and
# BANK2; ROM and HIGH). Each store plans its own body and no site table.
must_not_contain = {
    "lc-two-banks": ["select_variant_upper("],
    "lc-rom-write-ram": ["select_variant_upper("],
    "lc-trampoline": ["select_variant_upper("],
    "lc-all-stores": ["select_variant_upper("],
}

failures = []


def fail(name, stage, detail):
    failures.append(f"{name}: {stage}: {detail.strip()[-800:]}")


def parse_regs(text):
    return dict(line.split(maxsplit=1) for line in text.splitlines() if line.strip())


def run_case(name, source, stop, ranges, expect_stores, tmp):
    binary = tmp / f"{name}.b33"
    recording = tmp / f"{name}.json"
    generated = tmp / "lc-behavior-generated.c"
    interpreter_ram = tmp / f"{name}-interpreter.ram"
    result = subprocess.run([assembler, tests / source, binary], capture_output=True, text=True)
    if result.returncode:
        return fail(name, "assembly", result.stderr)
    result = subprocess.run(
        [runner, binary, "--collect", "--limit=200", "--frames=150", f"--out={recording}"],
        capture_output=True, text=True)
    if result.returncode:
        return fail(name, "collection", result.stderr)
    result = subprocess.run(
        [apple2tc, binary, *BACKEND_ARGS, "--generation-local-validity",
         f"--run-data={recording}"], capture_output=True,
        env={**os.environ, "A2TC_VERBOSE": "1"})
    if result.returncode:
        return fail(name, "generation", result.stderr.decode(errors="replace"))
    generated.write_bytes(result.stdout)
    text = result.stdout.decode(errors="replace")
    # The textual checks look for Simple C constructs.
    for needle in (must_contain.get(name, []) if backend == "simple-c" else []):
        if needle not in text:
            return fail(name, "generated code", f"missing {needle!r}")
    for needle in (must_not_contain.get(name, []) if backend == "simple-c" else []):
        if needle in text:
            return fail(name, "generated code", f"unexpected {needle!r}")
    # The HIGH unit plans one view per representative (plan T1).
    verbose = result.stderr.decode(errors="replace")
    reps = re.search(r"Representatives for .*: (\d+) of", verbose)
    high = re.search(r"Store high: states=(\d+)", verbose)
    if reps and high and reps.group(1) != high.group(1):
        return fail(name, "high unit", f"representatives={reps.group(1)} high states={high.group(1)}")
    summary = [line for line in result.stdout.decode(errors="replace").splitlines()
               if line.startswith("// Generation-aware summary")]
    if expect_stores is not None:
        stores = summary and "lc_stores=" in summary[0]
        if expect_stores and not stores:
            return fail(name, "store units", "no lc_stores in the summary")
    driver_object = tmp / f"{name}-driver.o"
    driver = tmp / f"{name}-driver"
    result = subprocess.run(
        ["cc", C_STD, "-pthread", "-Wall", "-Wno-unused-function", "-Wno-unused-variable",
         f"-I{tests.parent / 'include'}", f"-I{tmp}",
         *(["-DA2TC_LC_COUNTERS"] if expect_stores else []), "-c",
         tests / "language-card-behavior-driver.c", "-o", driver_object],
        capture_output=True, text=True)
    if result.returncode:
        return fail(name, "driver compilation", result.stderr)
    result = subprocess.run(["c++", driver_object, a2host, a2io, "-pthread", "-lm", "-o", driver],
                            capture_output=True, text=True)
    if result.returncode:
        return fail(name, "link", result.stderr)
    generated_ram = tmp / f"{name}-generated.ram"
    generated_regs = tmp / f"{name}-generated.regs"
    result = subprocess.run([driver, f"{stop:04x}", generated_ram, generated_regs],
                            capture_output=True, text=True)
    if result.returncode:
        return fail(name, "generated replay", result.stderr)

    result = subprocess.run(
        [runner, binary, "--frames=150", f"--snapshot-at={stop:04x}",
         f"--snapshot-out={interpreter_ram}"], capture_output=True, text=True)
    if result.returncode:
        return fail(name, "interpreter replay", result.stderr)
    interpreter = interpreter_ram.read_bytes()
    generated_bytes = generated_ram.read_bytes()
    for start, end in ranges:
        if interpreter[start:end] != generated_bytes[start:end]:
            failures.append(
                f"{name}: memory [{start:#06x}, {end:#06x}) differs: "
                f"interpreter={interpreter[start:end].hex()} "
                f"generated={generated_bytes[start:end].hex()}")
    expected = parse_regs(pathlib.Path(str(interpreter_ram) + ".regs").read_text())
    actual = parse_regs(generated_regs.read_text())
    for key in ("pc", "a", "x", "y", "sp", "status"):
        if backend == "irc1" and ir_opt.split()[0] != "-O0" and key != "pc":
            continue  # dead register values are dropped above -O0
        mask = 0xDF if backend == "irc1" and key == "status" else 0xFF
        if int(actual[key], 16) & mask != int(expected[key], 16) & mask:
            failures.append(
                f"{name}: {key} differs: interpreter={expected[key]} generated={actual[key]}")
    if expect_stores:
        counters = dict(line.split() for line in generated_regs.read_text().splitlines()
                        if line.split()[0].startswith(("upper_", "switch_", "mapping_")))
        counters = {key: int(value) for key, value in counters.items()}
        if counters["upper_dispatches"] == 0 or counters["switch_accesses"] == 0:
            failures.append(f"{name}: counters not counted: {counters}")
    if not any(f.startswith(f"{name}:") for f in failures):
        print(f"PASS: {name}")


with tempfile.TemporaryDirectory(prefix="apple2tc-lc-behavior-") as directory:
    temp = pathlib.Path(directory)
    for case in cases:
        run_case(*case, temp)

if failures:
    for failure in failures:
        print(f"FAIL: {failure}", file=sys.stderr)
    sys.exit(1)
