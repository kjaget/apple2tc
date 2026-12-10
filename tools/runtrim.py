#!/usr/bin/env python3
"""Compact or trim an apple2tc run-data JSON file.

Usage: runtrim.py INPUT.json OUTPUT.json [--compact] [--generations N]
"""
import argparse
import json
import sys


def trim(data, count):
    data["generations"] = data["generations"][:count]
    return data


def _sample_bytes(site, name):
    sample = site.get(name)
    if not isinstance(sample, dict):
        raise ValueError(f"invalid {name} sample")
    values = sample.get("bytes")
    if (not isinstance(values, list) or len(values) != 3 or
            any(type(value) is not int or not 0 <= value <= 0xFF for value in values)):
        raise ValueError(f"invalid {name} sample bytes")
    return values


def instruction_variants_from_evidence(evidence):
    if (not isinstance(evidence, dict) or evidence.get("version") != 1 or
            not isinstance(evidence.get("generations"), list)):
        raise ValueError("invalid GenerationInstructionEvidence")

    variants = {}
    for generation in evidence["generations"]:
        if not isinstance(generation, dict) or not isinstance(generation.get("sites"), list):
            raise ValueError("invalid GenerationInstructionEvidence generation")
        for site in generation["sites"]:
            if not isinstance(site, dict):
                raise ValueError("invalid GenerationInstructionEvidence site")
            pc = site.get("pc")
            if type(pc) is not int or not 0 <= pc <= 0xFFFF:
                raise ValueError("invalid GenerationInstructionEvidence PC")
            variant = variants.setdefault(pc, {"opcodes": set(), "operands": set()})
            for name in ("differentOpcode", "ambiguousLegacyOperandChange"):
                if name in site:
                    variant["opcodes"].add(_sample_bytes(site, name)[0])
            if "sameOpcodeDifferentOperands" in site:
                sample = _sample_bytes(site, "sameOpcodeDifferentOperands")
                first = site.get("firstBytes")
                if (not isinstance(first, list) or len(first) != 3 or
                        any(type(value) is not int or not 0 <= value <= 0xFF
                            for value in first)):
                    raise ValueError("invalid GenerationInstructionEvidence firstBytes")
                variant["operands"].update(
                    offset for offset in (1, 2) if sample[offset] != first[offset])

    result = []
    for pc, variant in sorted(variants.items()):
        item = {"pc": pc}
        if variant["opcodes"]:
            item["opcodes"] = sorted(variant["opcodes"])
        if variant["operands"]:
            item["operands"] = sorted(variant["operands"])
        if len(item) > 1:
            result.append(item)
    return result


def compact_generations(generations):
    last_saved = {}
    compacted = []
    for generation in generations:
        if not isinstance(generation, dict) or not isinstance(generation.get("code"), list):
            raise ValueError("invalid generation while compacting")
        code = []
        for segment in generation["code"]:
            if not isinstance(segment, dict):
                raise ValueError("invalid code segment while compacting")
            addr = segment.get("addr")
            values = segment.get("bytes")
            if (type(addr) is not int or not 0 <= addr <= 0xFFFF or
                    not isinstance(values, list) or not values or
                    len(values) > 0x10000 - addr or
                    any(type(value) is not int or not 0 <= value <= 0xFF for value in values)):
                raise ValueError("invalid code segment while compacting")

            run_start = None
            run_bytes = []

            def finish_run():
                nonlocal run_start, run_bytes
                if run_start is not None:
                    code.append({"addr": run_start, "bytes": run_bytes})
                    run_start = None
                    run_bytes = []

            for offset, value in enumerate(values):
                address = addr + offset
                if address in last_saved and last_saved[address] == value:
                    finish_run()
                    continue
                if run_start is None:
                    run_start = address
                run_bytes.append(value)
                last_saved[address] = value
            finish_run()

        if code:
            compacted_generation = dict(generation)
            compacted_generation["code"] = code
            compacted.append(compacted_generation)
    return compacted


def compact(data, disk2_mounted):
    if not isinstance(data, dict):
        raise ValueError("input must be a JSON object")
    if "Disk2Mounted" not in data:
        if disk2_mounted is None:
            raise ValueError("input lacks Disk2Mounted; specify --disk2-mounted=true|false")
        data["Disk2Mounted"] = disk2_mounted
    elif not isinstance(data["Disk2Mounted"], bool):
        raise ValueError("invalid Disk2Mounted")
    elif disk2_mounted is not None and data["Disk2Mounted"] != disk2_mounted:
        raise ValueError("--disk2-mounted conflicts with Disk2Mounted in input")

    if "GenerationInstructionEvidence" in data:
        if "InstructionVariants" in data:
            raise ValueError("input contains both GenerationInstructionEvidence and InstructionVariants")
        data["InstructionVariants"] = instruction_variants_from_evidence(
            data["GenerationInstructionEvidence"])
    else:
        data.setdefault("InstructionVariants", [])
    data.pop("GenerationInstructionEvidence", None)
    data.pop("ExecutedInstructionVariants", None)
    data["generations"] = compact_generations(data["generations"])
    return data


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("input")
    ap.add_argument("output")
    ap.add_argument("-n", "--generations", type=int,
                    help="number of leading generations to keep")
    ap.add_argument("--compact", action="store_true",
                    help="convert per-generation evidence and remove duplicate code bytes")
    ap.add_argument("--disk2-mounted", choices=("true", "false"),
                    help="Disk II state for compacting legacy input without Disk2Mounted")
    args = ap.parse_args()
    if args.generations is None and not args.compact:
        ap.error("--generations is required unless --compact is specified")
    if args.generations is not None and args.generations < 1:
        ap.error("--generations must be >= 1")
    if args.disk2_mounted is not None and not args.compact:
        ap.error("--disk2-mounted requires --compact")

    with open(args.input) as f:
        data = json.load(f)
    total = len(data.get("generations", []))
    if total == 0:
        sys.exit("input has no 'generations' array")
    if args.compact:
        disk2_mounted = (None if args.disk2_mounted is None else
                         args.disk2_mounted == "true")
        try:
            compact(data, disk2_mounted)
        except ValueError as error:
            ap.error(str(error))
        print(f"compacted {total} to {len(data['generations'])} generations",
              file=sys.stderr)
    if args.generations is not None:
        trim(data, args.generations)
    with open(args.output, "w") as f:
        json.dump(data, f, separators=(",", ":"), sort_keys=True)
        f.write("\n")
    if args.generations is not None:
        print(f"kept {len(data['generations'])} of {total} generations", file=sys.stderr)


if __name__ == "__main__":
    main()
