#!/usr/bin/env python3
import pathlib
import re
import subprocess
import sys
import tempfile


build = pathlib.Path(sys.argv[1]).resolve()
tests = pathlib.Path(__file__).resolve().parent
assembler = build / "tools/a6502/a6502"
runner = build / "tools/a2run/a2run"
apple2tc = build / "tools/apple2tc/apple2tc"
a2host = build / "lib/a2host/liba2host.a"
a2io = build / "lib/a2io/liba2io.a"
cases = (
    ("unrelated", "generation-local-unrelated-store.s",
     ((0x200, 0x203),), (0x300,), ()),
    ("indirect", "generation-validity-indirect-hit.s",
     ((0x200, 0x201), (0x300, 0x316)), (0x300,), ()),
    ("indexed", "generation-local-indexed-store.s",
     ((0x200, 0x201), (0x320, 0x32b)), (0x300, 0x320), ()),
    ("terminal-suffix", "generation-local-terminal-continuation.s",
     ((0x200, 0x202), (0x320, 0x32f)), (0x300, 0x30a, 0x312, 0x320), ()),
    ("generic-layout", "generation-local-generic-layout.s",
     ((0x200, 0x202), (0x340, 0x351)), (0x300, 0x340, 0x350), ()),
    ("timing", "generation-local-timing.s",
     ((0x200, 0x202), (0x220, 0x222), (0x320, 0x331)), (0x300, 0x320), ()),
    ("overlay", "generation-local-overlay.s",
     ((0x200, 0x203), (0x400, 0x40b)), (0x300, 0x30a, 0x312, 0x400), ()),
    ("site-control-flow", "generation-site-control-flow.s",
     ((0x200, 0x202), (0x400, 0x409)), (0x300, 0x305, 0x400), ("--disk2-rom=absent",)),
    ("multi-store-code-write", "generation-shadow-writes.s",
     ((0x340, 0x343),), (0x300, 0x340, 0x350, 0x360, 0x370), ()),
)
failures = []


def fail(name, stage, result):
    detail = result.stderr.decode(errors="replace") if isinstance(result.stderr, bytes) \
        else result.stderr
    failures.append(f"{name}: {stage}: {detail[-800:].strip()}")


def run_case(name, source, ranges, probe_sites, extra_args, tmp):
    failure_count = len(failures)
    binary = tmp / f"{name}.b33"
    recording = tmp / f"{name}.json"
    interpreter_ram = tmp / f"{name}-interpreter.ram"
    interpreter_probes = tmp / f"{name}-interpreter.probes"
    generated_source = tmp / "generation-switch-generated.c"
    generated_object = tmp / "generation-switch-generated.o"
    generated_program = tmp / "generation-switch-generated"

    result = subprocess.run([assembler, tests / source, binary], capture_output=True, text=True)
    if result.returncode:
        fail(name, "assembly", result)
        return
    result = subprocess.run(
        [runner, binary, "--collect", "--limit=20", "--frames=150",
         f"--out={recording}"], capture_output=True, text=True)
    if result.returncode:
        fail(name, "collection", result)
        return
    result = subprocess.run(
        [apple2tc, binary, "--generation-local-validity", f"--run-data={recording}",
         *extra_args],
        capture_output=True)
    if result.returncode:
        fail(name, "local generation", result)
        return
    generated_source.write_bytes(result.stdout)
    probe = tmp / f"{name}.probe"
    sites = ", ".join(f"${pc:04X}" for pc in probe_sites)
    probe.write_text(
        'probe visit(site = pc) { printf("%04X\\n", site) }\n'
        'probe finish() { stop }\n'
        f"install visit at {sites}\ninstall finish at $0380\n")
    result = subprocess.run(
        [runner, binary, "--from-rom", "--frames=150", "--trace", f"--probe={probe}",
         f"--probe-out={interpreter_probes}", "--snapshot-at=0380",
         f"--snapshot-out={interpreter_ram}"], capture_output=True, text=True)
    if result.returncode:
        fail(name, "interpreter replay", result)
        return
    interpreter_trace = result.stdout
    driver_object = tmp / "generation-switch-yield-driver.o"
    result = subprocess.run(
        ["cc", "-std=c11", "-I../include", f"-I{tmp}", "-c",
         tests / "generation-switch-yield-driver.c", "-o", driver_object],
        capture_output=True, text=True)
    if result.returncode:
        fail(name, "driver compilation", result)
        return
    result = subprocess.run(
        ["c++", driver_object, a2host, a2io, "-pthread", "-lm",
         "-o", generated_program], capture_output=True, text=True)
    if result.returncode:
        fail(name, "link", result)
        return

    interpreter = interpreter_ram.read_bytes()
    parse_regs = lambda text: dict(line.split(maxsplit=1) for line in text.splitlines())
    expected = parse_regs(pathlib.Path(str(interpreter_ram) + ".regs").read_text())

    cost_samples = {}
    for pc, cycles in re.findall(
            r"CYCLES\(0x([0-9a-fA-F]+),\s*(\d+)\)", generated_source.read_text()):
        cost_samples.setdefault(int(pc, 16), set()).add(int(cycles))
    costs = {pc: next(iter(samples)) for pc, samples in cost_samples.items()
             if len(samples) == 1}

    def trace_events(text):
        events = []
        started = False
        for line in text.splitlines():
            fields = line.split()
            if len(fields) >= 2 and fields[0].isdigit() and len(fields[1]) >= 5 and \
                    fields[1][4] == ":":
                try:
                    event = (int(fields[0]), int(fields[1][:4], 16))
                except ValueError:
                    continue
                if event[1] == 0x0300:
                    started = True
                if started and event[1] in cost_samples:
                    events.append(event)
                if started and event[1] == 0x0380:
                    break
        return events

    for budget in (1, 1000):
        generated_ram = tmp / f"{name}-{budget}.ram"
        generated_probes = tmp / f"{name}-{budget}.probes"
        result = subprocess.run(
            [generated_program, probe, generated_probes, generated_ram, str(budget),
             expected["y"], expected["sp"]], capture_output=True, text=True)
        if result.returncode:
            fail(name, f"generated replay (budget {budget})", result)
            return
        if 0x0300 not in cost_samples or 0x0380 not in costs:
            failures.append(f"{name}: generated source lacks entry/stop cycle markers")
            return
        interpreter_events = trace_events(interpreter_trace)
        if not interpreter_events:
            failures.append(f"{name}: interpreter trace lacks entry/stop events")
            return
        generated = generated_ram.read_bytes()
        for start, end in ranges:
            if interpreter[start:end] != generated[start:end]:
                failures.append(
                    f"{name}: RAM [{start:#06x}, {end:#06x}) differs at budget {budget}: "
                    f"interpreter={interpreter[start:end].hex()} "
                    f"generated={generated[start:end].hex()}")
        actual = parse_regs(pathlib.Path(str(generated_ram) + ".regs").read_text())
        for key in ("pc", "a", "x", "y", "sp", "status"):
            if actual[key] != expected[key]:
                failures.append(
                    f"{name}: {key} differs at budget {budget}: "
                    f"interpreter={expected[key]} generated={actual[key]}")
        generated_events = trace_events(result.stdout)
        if not generated_events:
            failures.append(f"{name}: generated trace lacks entry/stop events at budget {budget}")
            continue
        expected_pcs = [pc for _, pc in interpreter_events]
        actual_pcs = [pc for _, pc in generated_events]
        if actual_pcs != expected_pcs:
            difference = next(
                (index for index, (expected_pc, generated_pc) in enumerate(
                    zip(expected_pcs, actual_pcs)) if expected_pc != generated_pc),
                min(len(expected_pcs), len(actual_pcs)))
            expected_event = expected_pcs[difference] if difference < len(expected_pcs) \
                else "<end>"
            generated_event = actual_pcs[difference] if difference < len(actual_pcs) \
                else "<end>"
            format_pc = lambda pc: f"${pc:04X}" if isinstance(pc, int) else pc
            failures.append(
                f"{name}: instruction PC sequence differs at budget {budget}: "
                f"interpreter={len(expected_pcs)} generated={len(actual_pcs)} events, "
                f"first difference #{difference}: interpreter={format_pc(expected_event)} "
                f"generated={format_pc(generated_event)}")
        elif all(len(cost_samples[pc]) == 1 for pc in actual_pcs):
            generated_events = [(cycles - costs[pc], pc) for cycles, pc in generated_events]
            expected_events = [
                (cycles - interpreter_events[0][0], pc) for cycles, pc in interpreter_events]
            actual_events = [
                (cycles - generated_events[0][0], pc) for cycles, pc in generated_events]
            if actual_events != expected_events:
                failures.append(
                    f"{name}: normalized instruction timing differs at budget {budget}")
        expected_probes = interpreter_probes.read_text().splitlines()
        actual_probes = generated_probes.read_text().splitlines()
        if actual_probes != expected_probes:
            difference = next(
                (index for index, (expected_site, actual_site) in enumerate(
                    zip(expected_probes, actual_probes)) if expected_site != actual_site),
                min(len(expected_probes), len(actual_probes)))
            expected_site = expected_probes[difference] if difference < len(expected_probes) \
                else "<end>"
            actual_site = actual_probes[difference] if difference < len(actual_probes) \
                else "<end>"
            failures.append(
                f"{name}: probe output differs at budget {budget}: "
                f"interpreter={len(expected_probes)} generated={len(actual_probes)} sites, "
                f"first difference #{difference}: interpreter={expected_site} "
                f"generated={actual_site}")
        if 0x0380 in costs and interpreter_events and generated_events:
            offset = interpreter_events[0][0]
            expected_cycles = int(expected["cycles"])
            actual_cycles = int(actual["cycles"]) - costs[0x0380] + offset
            if actual_cycles != expected_cycles:
                failures.append(
                    f"{name}: elapsed cycles differ at budget {budget}: "
                    f"interpreter={expected_cycles} generated={actual_cycles}")

    if name == "site-control-flow":
        (tmp / "generation-site-control-flow-generated.c").write_bytes(
            generated_source.read_bytes())
        driver_object = tmp / "site-control-flow-driver.o"
        driver = tmp / "site-control-flow-driver"
        result = subprocess.run(
            ["cc", "-std=c11", "-I../include", f"-I{tmp}", "-c",
             tests / "generation-site-control-flow-driver.c", "-o", driver_object],
            capture_output=True, text=True)
        if result.returncode:
            fail(name, "driver compilation", result)
            return
        result = subprocess.run(
            ["c++", driver_object, a2host, a2io, "-pthread", "-lm", "-o", driver],
            capture_output=True, text=True)
        if result.returncode:
            fail(name, "driver link", result)
            return
        for mode in ((), ("patched",)):
            result = subprocess.run([driver, *mode], capture_output=True, text=True)
            if result.returncode:
                fail(name, f"control-flow replay {mode}", result)
                continue

    if len(failures) == failure_count:
        print(f"PASS: {name} local replay matches interpreter RAM and registers")


with tempfile.TemporaryDirectory(prefix="apple2tc-local-behavior-") as directory:
    temp = pathlib.Path(directory)
    for case in cases:
        run_case(*case, temp)

if failures:
    for failure in failures:
        print(f"FAIL: {failure}", file=sys.stderr)
    sys.exit(1)
