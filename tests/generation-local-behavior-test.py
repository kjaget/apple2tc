#!/usr/bin/env python3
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
REGION_ARGS = ("--replacement-regions", "--replacement-min-bytes=16")
cases = (
    ("same-length-swap", "generation-switch.s",
     ((0x200, 0x203), (0x300, 0x383), (0x900, 0x903)), (0x300, 0x900), ()),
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
    ("site-composition", "generation-site-composition.s",
     ((0x200, 0x202), (0x300, 0x306), (0x380, 0x383), (0x400, 0x40b)),
     (0x300, 0x400), ()),
    ("later-opcode", "generation-variant-later-opcode.s",
     ((0x200, 0x201), (0x300, 0x313), (0x400, 0x408)), (0x300, 0x400), ()),
    ("two-sites", "generation-two-sites.s",
     ((0x200, 0x202), (0x300, 0x383), (0x400, 0x40b)),
     (0x300, 0x303, 0x30b, 0x313, 0x400), ()),
    ("timing", "generation-local-timing.s",
     ((0x200, 0x202), (0x220, 0x222), (0x320, 0x331)), (0x300, 0x320), ()),
    ("validity-rmw", "generation-validity-rmw.s",
     ((0x200, 0x201), (0x300, 0x30a), (0x380, 0x383)), (0x300,), ()),
    # $030A is inside the uninterrupted block following the $0400 patch, not
    # a keyed entry/yield boundary; $0312 remains an observable entry.
    ("overlay", "generation-local-overlay.s",
     ((0x200, 0x203), (0x400, 0x40b)), (0x300, 0x312, 0x400, 0x900), ()),
    ("site-control-flow", "generation-site-control-flow.s",
     ((0x200, 0x202), (0x400, 0x409)), (0x300, 0x308, 0x400), ()),
    ("multi-store-code-write", "generation-shadow-writes.s",
     ((0x340, 0x343),), (0x300, 0x340, 0x350, 0x360, 0x370), ()),
    ("stack-written-code", "generation-stack-written-code.s",
     ((0x13c, 0x141), (0x300, 0x31d), (0x380, 0x383)), (0x300, 0x13c), ()),
    ("operand-only", "generation-local-multi-dynamic.s",
     ((0x200, 0x202), (0x300, 0x316), (0x600, 0x603)), (0x300, 0x600), ()),
    ("semantic-overlap", "generation-semantic-overlap.s",
     ((0x300, 0x310), (0x340, 0x343), (0x380, 0x383)),
     (0x300, 0x304, 0x340), ()),
    ("dynamic-jump", "generation-dynamic-jmp.s",
     ((0x200, 0x201), (0x300, 0x313), (0x310, 0x313),
      (0x380, 0x383), (0x400, 0x403), (0x500, 0x508)),
     (0x300, 0x310, 0x500), ()),
    ("dynamic-call", "generation-dynamic-jsr.s",
     ((0x200, 0x202), (0x300, 0x316), (0x330, 0x334),
      (0x400, 0x401), (0x500, 0x504)),
     (0x300, 0x330, 0x500), ()),
    # A block stores a new opcode at the next entry and falls into it.
    ("ir-order", "generation-ir-order.s", ((0x200, 0x202),), (0x300,), ()),
    # Replacement regions: small thresholds keep the fixtures small.
    ("region-relocate", "generation-region-relocate.s",
     ((0x200, 0x207), (0x500, 0x501), (0x6000, 0x6040)),
     (0x300, 0x6000, 0x6020, 0x6030), REGION_ARGS),
    # The common block at $5FF8 falls into the region entry at $6000 (plan A6).
    ("region-fallin", "generation-region-fallin.s",
     ((0x200, 0x202), (0x5ff8, 0x6000), (0x6000, 0x6040)),
     (0x300, 0x5ff8, 0x6000, 0x6030), REGION_ARGS),
    ("region-overlay", "generation-region-overlay.s",
     ((0x200, 0x202), (0x6000, 0x6040)), (0x300, 0x6000), REGION_ARGS),
    ("region-self-store", "generation-region-self-store.s",
     ((0x200, 0x203), (0x6000, 0x6018)), (0x300, 0x6000), REGION_ARGS),
)
# Fixtures with more than the default 20 basic blocks (for example copy loops).
collect_limits = {"region-relocate": 200, "region-fallin": 200, "region-overlay": 400,
                   "region-self-store": 200}
# Region fixtures: expected number of version functions and summary text.
region_expectations = {
    "region-relocate": (1, "replacement_regions=1 region_versions=1"),
    "region-overlay": (2, "replacement_regions=1 region_versions=2"),
    "region-self-store": (1, "replacement_regions=1 region_versions=1"),
}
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
        [runner, binary, "--collect", f"--limit={collect_limits.get(name, 20)}",
         "--frames=150",
         f"--out={recording}"], capture_output=True, text=True)
    if result.returncode:
        fail(name, "collection", result)
        return
    result = subprocess.run(
        [apple2tc, binary, *BACKEND_ARGS,
         f"--run-data={recording}", *extra_args],
        capture_output=True)
    if result.returncode:
        fail(name, "local generation", result)
        return
    generated_source.write_bytes(result.stdout)
    # Text order is only meaningful for IR-C at -O3, where the routines are
    # emitted in call order; the replay below checks the behaviour everywhere.
    if name == "ir-order" and backend == "irc1" and "-O3" in ir_opt:
        text = result.stdout.decode()
        store = text.find("0x0325, 0xa0")
        select = text.find("select_variant(s_sites_0325")
        if store < 0 or select < 0 or store > select:
            failures.append(f"{name}: the opcode store is not before the body selection")
            return
    if name in region_expectations:
        versions, summary = region_expectations[name]
        text = result.stdout.decode()
        if backend == "irc1":
            if "s_sites_region_6000" not in text or summary not in text:
                failures.append(f"{name}: unexpected region emission")
                return
        elif text.count("static bool region_6000_v") != versions or summary not in text:
            failures.append(f"{name}: unexpected region emission")
            return
        if backend == "simple-c" and name == "region-self-store" and \
                "recheck = true;" not in text:
            failures.append(f"{name}: signature store did not request a recheck")
            return
        compiled = subprocess.run(
            ["cc", C_STD, "-pthread", *(() if backend == "irc1" else ("-Wall", "-Werror")), "-Wno-unused-function", "-Wno-unused-variable",
             f"-I{tests.parent / 'include'}", "-fsyntax-only", "-x", "c", "-"],
            input=text, capture_output=True, text=True)
        if compiled.returncode:
            fail(name, "region compile check", compiled)
            return
        if name == "region-overlay":
            # Below the threshold the same recording produces no region and the
            # same output as with regions turned off (they are on by default).
            plain = subprocess.run(
                [apple2tc, binary, "--simple-c", f"--run-data={recording}",
                 "--no-replacement-regions"], capture_output=True)
            default = subprocess.run(
                [apple2tc, binary, "--simple-c", f"--run-data={recording}"],
                capture_output=True)
            if plain.returncode or default.returncode or plain.stdout != default.stdout \
                    or b"region_" in default.stdout:
                failures.append(f"{name}: sub-threshold run differs from the flag-off output")
                return
    probe = tmp / f"{name}.probe"
    sites = ", ".join(f"${pc:04X}" for pc in probe_sites if pc != 0x0300)
    probe.write_text(
        'probe visit(site = pc) { printf("%04X\\n", site) }\n'
        'probe finish() { stop }\n'
        f"{f'install visit at {sites}' if sites else ''}\ninstall finish at $0380\n")
    result = subprocess.run(
        [runner, binary, "--frames=150", "--trace", f"--probe={probe}",
         f"--probe-out={interpreter_probes}", "--snapshot-at=0380",
         f"--snapshot-out={interpreter_ram}"], capture_output=True, text=True)
    if result.returncode:
        fail(name, "interpreter replay", result)
        return
    interpreter_trace = result.stdout
    driver_object = tmp / "generation-switch-yield-driver.o"
    result = subprocess.run(
        ["cc", C_STD, "-pthread", f"-I{tests.parent / 'include'}", f"-I{tmp}", "-c",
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
        for line in text.splitlines():
            fields = line.split()
            if len(fields) >= 2 and fields[0].isdigit() and len(fields[1]) >= 5 and \
                    fields[1][4] == ":":
                try:
                    event = (int(fields[0]), int(fields[1][:4], 16))
                except ValueError:
                    continue
                if event[1] in cost_samples:
                    events.append(event)
                if event[1] == 0x0380:
                    break
        return events

    cycle_comparisons = 0
    timing_comparisons = 0
    for budget in (1, 1000):
        generated_ram = tmp / f"{name}-{budget}.ram"
        generated_probes = tmp / f"{name}-{budget}.probes"
        result = subprocess.run(
            [generated_program, probe, generated_probes, generated_ram, str(budget),
             expected["y"], expected["sp"]], capture_output=True, text=True)
        if result.returncode:
            fail(name, f"generated replay (budget {budget})", result)
            return
        if not cost_samples or 0x0380 not in costs:
            failures.append(f"{name}: generated source lacks stop cycle marker")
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
            if backend == "irc1" and ir_opt.split()[0] != "-O0" and key != "pc":
                # Above -O0 register liveness has no consumer at the snapshot
                # probe, so dead register values are legitimately dropped.
                continue
            want = expected[key]
            if key == "status" and backend == "irc1":
                # The IR-C runtime rebuilds the status from its flag variables
                # and never reports the always-set bit 5.
                want = f"{int(want, 16) & ~0x20:02X}"
            if actual[key] != want:
                failures.append(
                    f"{name}: {key} differs at budget {budget}: "
                    f"interpreter={want} generated={actual[key]}")
        generated_events = trace_events(result.stdout)
        if not generated_events:
            failures.append(f"{name}: generated trace lacks entry/stop events at budget {budget}")
            continue
        common_start = next(
            ((interpreter_index, generated_index)
             for interpreter_index, (_, interpreter_pc) in enumerate(interpreter_events)
            if interpreter_pc in cost_samples
             for generated_index, (_, generated_pc) in enumerate(generated_events)
             if generated_pc == interpreter_pc),
            None)
        if common_start is None:
            failures.append(
                f"{name}: interpreter and generated traces have no common timed event "
                f"at budget {budget}")
            continue
        interpreter_events = interpreter_events[common_start[0]:]
        generated_events = generated_events[common_start[1]:]
        start_pc = interpreter_events[0][1]
        expected_cycles = int(expected["cycles"]) - interpreter_events[0][0]
        actual_cycle_candidates = {
            int(actual["cycles"]) - costs[0x0380] -
            (generated_events[0][0] - start_cost)
            for start_cost in cost_samples[start_pc]
        }
        if expected_cycles not in actual_cycle_candidates:
            failures.append(
                f"{name}: elapsed cycles differ at budget {budget}: "
                f"interpreter={expected_cycles} generated="
                f"{sorted(actual_cycle_candidates)}")
        cycle_comparisons += 1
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
        else:
            interpreter_origin = interpreter_events[0][0]
            expected_deltas = [
                event_cycles - interpreter_origin for event_cycles, _ in interpreter_events
            ]
            timing_matches = False
            for start_cost in cost_samples[start_pc]:
                generated_origin = generated_events[0][0] - start_cost
                if all(
                    expected_delta in {
                        generated_events[index][0] - event_cost - generated_origin
                        for event_cost in cost_samples[generated_events[index][1]]
                    }
                    for index, expected_delta in enumerate(expected_deltas)
                ):
                    timing_matches = True
                    break
            if not timing_matches:
                failures.append(
                    f"{name}: normalized instruction timing differs at budget {budget}")
            timing_comparisons += 1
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
                f"generated={actual_site}; expected={expected_probes} actual={actual_probes}")

    if name == "site-control-flow":
        (tmp / "generation-site-control-flow-generated.c").write_bytes(
            generated_source.read_bytes())
        driver_object = tmp / "site-control-flow-driver.o"
        driver = tmp / "site-control-flow-driver"
        result = subprocess.run(
            ["cc", C_STD, "-pthread", f"-I{tests.parent / 'include'}", f"-I{tmp}", "-c",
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
        # Both modes must run the recorded body (the driver asserts the stores).
        # The "patched" poke at $0400 is not in any recording, and the generator
        # does not guard that entry, so it does not fail closed here: see the
        # driver's comment and generation remaining-work plan A4, option 1.
        for mode in ((), ("patched",)):
            result = subprocess.run([driver, *mode], capture_output=True, text=True)
            if result.returncode:
                fail(name, f"control-flow replay {mode}", result)

    if cycle_comparisons != 2:
        failures.append(f"{name}: total-cycle comparison did not run for both budgets")
    if timing_comparisons != 2:
        failures.append(f"{name}: normalized timing comparison did not run for both budgets")
    if len(failures) == failure_count:
        print(
            f"PASS: {name} local replay matches interpreter RAM, registers, cycles, and timing")


with tempfile.TemporaryDirectory(prefix="apple2tc-local-behavior-") as directory:
    temp = pathlib.Path(directory)
    for case in cases:
        run_case(*case, temp)

if failures:
    for failure in failures:
        print(f"FAIL: {failure}", file=sys.stderr)
    sys.exit(1)
