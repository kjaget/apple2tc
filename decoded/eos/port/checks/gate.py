#!/usr/bin/env python3
"""Verify the closed P8 baseline required by the modern EOS port."""

import csv
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[4]
KB = ROOT / "decoded" / "eos" / "kb"


def read_tsv(name):
    with (KB / name).open(encoding="utf-8", newline="") as source:
        return list(csv.DictReader(source, delimiter="\t"))


def require(condition, message):
    if not condition:
        print(f"P9 gate mismatch: {message}", file=sys.stderr)
        raise SystemExit(2)


def exact_rows(name, expected, description):
    rows = read_tsv(name)
    require(len(rows) == expected, f"{name}: expected {expected} {description}, got {len(rows)}")
    return rows


recordings = read_tsv("recordings.tsv")
poll_stamped = sum("poll-stamped keys:" in row["notes"] for row in recordings)
require(poll_stamped == 8, f"recordings.tsv: expected 8 poll-stamped recordings, got {poll_stamped}")

exact_rows("scene-paths.tsv", 12, "forced routes")
exact_rows("drawops.tsv", 85, "draw ops")
screens = exact_rows("screens.tsv", 44, "screen rows")
scenes = exact_rows("scenes.tsv", 945, "scene signatures")

require(
    len({row["sig"] for row in scenes}) == len(scenes),
    "scenes.tsv: duplicate scene signature",
)
for row in screens:
    require(
        row["confidence"] != "-" and row["confidence"] != "" and row["evidence"] != "-"
        and row["evidence"] != "",
        f"screens.tsv: op {row['op']} lacks confidence/evidence",
    )
require(
    not any(row["reached"] == "no" for row in screens),
    "screens.tsv: at least one screen has reached = no",
)
require(
    {row["op"] for row in screens}
    == {
        row["op"]
        for row in read_tsv("ops.tsv")
        if row["class"] == "menu" and row["name"].startswith("screen_")
    }
    | {"39"},
    "screens.tsv: operations do not match the 44 screen operations",
)

tables = {row["table"]: row for row in read_tsv("tables.tsv")}
record_counts = {
    "planets-d3": ("planets", 9),
    "modules-d3": ("modules", 40),
    "technologies-d3": ("technologies", 16),
    "shuttles-d3": ("shuttle/SD-HLV vehicle records", 32),
    "players-d3": ("players", 4),
}
for table, (label, expected) in record_counts.items():
    require(table in tables, f"tables.tsv: missing {table}")
    actual = int(tables[table]["count"])
    require(actual == expected, f"tables.tsv: expected {expected} {label}, got {actual}")

print("P9 gate OK: 8 recordings, 12 routes, 85 draw ops, 44 screens, 945 scenes; "
      "9 planets, 40 modules, 16 technologies, 32 shuttle/SD-HLV vehicle records, 4 players")
