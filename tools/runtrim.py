#!/usr/bin/env python3
"""Trim an apple2tc run-data JSON file to its first N generations.

Usage: runtrim.py INPUT.json OUTPUT.json --generations N
"""
import argparse
import json
import sys


def recompute_totals(evidence):
    totals = evidence.get("totals")
    if not isinstance(totals, dict):
        return
    for key, total in totals.items():
        executions = 0
        pc_generations = 0
        for gen in evidence["generations"]:
            for site in gen.get("sites", []):
                item = site.get(key)
                if isinstance(item, dict):
                    executions += item.get("executions", 0)
                    pc_generations += 1
        total["executions"] = executions
        total["pcGenerations"] = pc_generations


def trim(data, count):
    data["generations"] = data["generations"][:count]
    for name in ("GenerationInstructionEvidence", "ExecutedInstructionVariants"):
        section = data.get(name)
        if isinstance(section, dict) and "generations" in section:
            section["generations"] = [
                g for g in section["generations"] if g.get("generation", 0) < count
            ]
    evidence = data.get("GenerationInstructionEvidence")
    if isinstance(evidence, dict):
        recompute_totals(evidence)
    return data


def main():
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("input")
    ap.add_argument("output")
    ap.add_argument("-n", "--generations", type=int, required=True,
                    help="number of leading generations to keep")
    args = ap.parse_args()
    if args.generations < 1:
        ap.error("--generations must be >= 1")

    with open(args.input) as f:
        data = json.load(f)
    total = len(data.get("generations", []))
    if total == 0:
        sys.exit("input has no 'generations' array")
    trim(data, args.generations)
    with open(args.output, "w") as f:
        json.dump(data, f, separators=(",", ":"), sort_keys=True)
        f.write("\n")
    print(f"kept {len(data['generations'])} of {total} generations", file=sys.stderr)


if __name__ == "__main__":
    main()
