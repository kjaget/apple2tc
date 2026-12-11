#!/usr/bin/env python3
"""Generate bounded Bolo key recordings and collect matching run-data JSON."""

from __future__ import annotations

import argparse
from itertools import product
import json
import random
import subprocess
import sys
from datetime import datetime
from pathlib import Path


BOLO_DIR = Path(__file__).resolve().parent
REPO_ROOT = BOLO_DIR.parents[1]
FRAME_CYCLES = 17_050
STARTUP_KEY_COUNT = 3
GAMEPLAY_ACTION_KEYS = ' !*1:"-2=+;D,<Z.>X/?CAKEPIQLSOW'
GAMEPLAY_SPECIAL_KEYS = "\x12\x13\n\v\x1b"
ALL_GAMEPLAY_KEYS = GAMEPLAY_ACTION_KEYS + GAMEPLAY_SPECIAL_KEYS
DEFAULT_GAMEPLAY_WINDOW_FRAMES = 24
DEFAULT_KEY_SPACING_FRAMES = 4
DEFAULT_GAMEPLAY_KEY_COUNT = 3
DEFAULT_BLOCK_LIMIT = 0


def parse_key_file(path: Path) -> list[tuple[int, int]]:
    events: list[tuple[int, int]] = []
    for line_number, line in enumerate(path.read_text().splitlines(), start=1):
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        parts = stripped.split()
        if len(parts) != 2:
            raise ValueError(f"{path}:{line_number}: expected '<cycles> <key>'")
        try:
            cycles, key = map(int, parts)
        except ValueError as exc:
            raise ValueError(f"{path}:{line_number}: cycle and key must be integers") from exc
        if cycles < 0 or not 0 <= key <= 255:
            raise ValueError(f"{path}:{line_number}: out-of-range cycle or key code")
        events.append((cycles, key))

    if any(left[0] >= right[0] for left, right in zip(events, events[1:])):
        raise ValueError(f"{path}: key timestamps must be strictly increasing")
    if len(events) <= STARTUP_KEY_COUNT:
        raise ValueError(f"{path}: expected three startup keys and a gameplay-start key")
    if any(not ord("0") <= key <= ord("9") for _, key in events[1:3]):
        raise ValueError(f"{path}: expected the second and third keys to select difficulty digits")
    return events


def key_label(key: str) -> str:
    if key == " ":
        return "space"
    if key.isalnum():
        return key
    return f"key-{ord(key):02X}"


def digit_pairs(mode: str, run_count: int, rng: random.Random) -> list[tuple[str, str]]:
    all_pairs = list(product("0123456789", repeat=2))
    if mode == "all":
        return all_pairs
    return rng.sample(all_pairs, run_count)


def select_gameplay_keys(
    mode: str,
    controls: str,
    key_count: int,
    rng: random.Random,
) -> list[str]:
    if mode == "all":
        return list(ALL_GAMEPLAY_KEYS)
    return rng.sample(controls, key_count)


def build_key_events(
    template_events: list[tuple[int, int]],
    digits: tuple[str, str],
    gameplay_keys: list[str],
    spacing_frames: int,
) -> list[tuple[int, int]]:
    events = [
        template_events[0],
        (template_events[1][0], ord(digits[0])),
        (template_events[2][0], ord(digits[1])),
    ]
    gameplay_start_cycle = template_events[STARTUP_KEY_COUNT][0]
    events.extend(
        (
            gameplay_start_cycle + index * spacing_frames * FRAME_CYCLES,
            ord(key),
        )
        for index, key in enumerate(gameplay_keys, start=1)
    )
    return events


def main() -> int:
    parser = argparse.ArgumentParser(
        description=(
            "Create separate Bolo .keys/.json pairs with varied difficulty digits "
            "and random or exhaustive gameplay keys based on decoded/bolo/keys.txt."
        )
    )
    parser.add_argument(
        "--binary",
        type=Path,
        default=BOLO_DIR / "bolo-patched.b33",
        help="Bolo disk binary (default: bolo-patched.b33)",
    )
    parser.add_argument(
        "--template-keys",
        type=Path,
        default=BOLO_DIR / "keys.txt",
        help="Existing key file to read startup timings from; never modified",
    )
    parser.add_argument(
        "--a2run",
        type=Path,
        default=REPO_ROOT / "build/tools/a2run/a2run",
        help="Console emulator executable",
    )
    parser.add_argument(
        "--output-dir",
        type=Path,
        help="Output directory (default: a new timestamped directory under decoded/bolo)",
    )
    parser.add_argument(
        "--digit-pairs",
        choices=("random", "all"),
        default="random",
        help="Choose unique random digit pairs or all 100 ordered pairs (default: random)",
    )
    parser.add_argument(
        "--runs",
        type=int,
        default=10,
        help="Number of random digit pairs (default: 10; ignored with --digit-pairs=all)",
    )
    parser.add_argument(
        "--seed",
        type=int,
        help="Seed random digit-pair and gameplay-key selection for reproducibility",
    )
    parser.add_argument(
        "--gameplay-key-mode",
        choices=("random", "all"),
        default="random",
        help=(
            "Choose a random sample or all mapped gameplay action/control keys once "
            "(default: random)"
        ),
    )
    parser.add_argument(
        "--gameplay-keys",
        default=GAMEPLAY_ACTION_KEYS,
        help="Pool for random selection; ignored in all mode (default: mapped gameplay action keys)",
    )
    parser.add_argument(
        "--gameplay-key-count",
        type=int,
        default=DEFAULT_GAMEPLAY_KEY_COUNT,
        help="Distinct random gameplay keys per run; ignored in all mode (default: 3)",
    )
    parser.add_argument(
        "--spacing-frames",
        type=int,
        default=DEFAULT_KEY_SPACING_FRAMES,
        help="Frames between gameplay keys (default: 4)",
    )
    parser.add_argument(
        "--gameplay-window-frames",
        type=int,
        help=(
            "Frames to run after the gameplay-start event (default: 24 in random mode; "
            "enough for all keys in all mode)"
        ),
    )
    parser.add_argument(
        "--block-limit",
        type=int,
        default=DEFAULT_BLOCK_LIMIT,
        help="Optional basic-block cap; 0 disables it (default: 0)",
    )
    args = parser.parse_args()

    controls = "".join(dict.fromkeys(args.gameplay_keys))
    if args.gameplay_key_mode == "random":
        if not controls:
            parser.error("--gameplay-keys must contain at least one key")
        if any(not 0x20 <= ord(key) <= 0x7E for key in controls):
            parser.error("--gameplay-keys accepts printable ASCII characters only")
    if args.digit_pairs == "random" and not 1 <= args.runs <= 100:
        parser.error("--runs must be between 1 and 100")
    if args.gameplay_key_mode == "random" and (
        args.gameplay_key_count < 1 or args.gameplay_key_count > len(controls)
    ):
        parser.error("--gameplay-key-count must fit the distinct gameplay-key pool")
    if args.spacing_frames < 1:
        parser.error("--spacing-frames must be positive")
    gameplay_key_count = (
        len(ALL_GAMEPLAY_KEYS)
        if args.gameplay_key_mode == "all"
        else args.gameplay_key_count
    )
    gameplay_window_frames = args.gameplay_window_frames
    if gameplay_window_frames is None:
        gameplay_window_frames = (
            DEFAULT_GAMEPLAY_WINDOW_FRAMES
            if args.gameplay_key_mode == "random"
            else gameplay_key_count * args.spacing_frames + 1
        )
    if gameplay_window_frames < 1:
        parser.error("--gameplay-window-frames must be positive")
    if gameplay_key_count * args.spacing_frames >= gameplay_window_frames:
        parser.error("all gameplay key events must fit inside the gameplay window")
    if args.block_limit < 0:
        parser.error("--block-limit cannot be negative")

    for path in (args.binary, args.template_keys, args.a2run):
        if not path.is_file():
            parser.error(f"file not found: {path}")

    try:
        template_events = parse_key_file(args.template_keys)
    except (OSError, ValueError) as exc:
        parser.error(str(exc))

    gameplay_start_cycle = template_events[STARTUP_KEY_COUNT][0]
    start_frame = (gameplay_start_cycle + FRAME_CYCLES - 1) // FRAME_CYCLES
    frame_limit = start_frame + gameplay_window_frames
    output_dir = args.output_dir
    if output_dir is None:
        stamp = datetime.now().strftime("%Y%m%d-%H%M%S-%f")
        output_dir = BOLO_DIR / f"exploration-{stamp}"
    elif not output_dir.is_absolute():
        output_dir = BOLO_DIR / output_dir

    try:
        output_dir.mkdir(parents=True, exist_ok=False)
    except OSError as exc:
        parser.error(f"cannot create output directory {output_dir}: {exc}")

    rng = random.Random(args.seed)
    pairs = digit_pairs(args.digit_pairs, args.runs, rng)
    print(
        f"Gameplay starts at cycle {gameplay_start_cycle} (frame {start_frame}); "
        f"first extra key is scheduled {args.spacing_frames} frames later, "
        f"stopping at frame {frame_limit}."
    )
    print(f"Writing {len(pairs)} runs to {output_dir}")
    for run_index, digits in enumerate(pairs):
        gameplay_keys = select_gameplay_keys(
            args.gameplay_key_mode,
            controls,
            args.gameplay_key_count,
            rng,
        )
        key_labels = [key_label(key) for key in gameplay_keys]
        key_names = (
            "all-keys"
            if args.gameplay_key_mode == "all"
            else "-".join(key_labels)
        )
        digit_label = "".join(digits)
        stem = f"run-{run_index:03d}-digits-{digit_label}-{key_names}"
        key_path = output_dir / f"{stem}.keys"
        json_path = output_dir / f"{stem}.json"
        log_path = output_dir / f"{stem}.log"
        events = build_key_events(
            template_events,
            digits,
            gameplay_keys,
            args.spacing_frames,
        )
        key_path.write_text("".join(f"{cycles} {key}\n" for cycles, key in events))

        command = [
            str(args.a2run),
            str(args.binary),
            "--collect",
            f"--out={json_path}",
            f"--key-file={key_path}",
            f"--frames={frame_limit}",
        ]
        if args.block_limit:
            command.append(f"--limit={args.block_limit}")

        gameplay_summary = (
            f"all {len(gameplay_keys)} valid keys"
            if args.gameplay_key_mode == "all"
            else f"random keys: {', '.join(key_labels)}"
        )
        print(f"[{run_index + 1}/{len(pairs)}] digits {digit_label}; {gameplay_summary}")
        with log_path.open("w") as log:
            result = subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, check=False)
        if result.returncode:
            raise RuntimeError(
                f"collection failed for {key_path} (exit {result.returncode}); see {log_path}"
            )
        try:
            run_data = json.loads(json_path.read_text())
        except (OSError, json.JSONDecodeError) as exc:
            raise RuntimeError(f"invalid or missing run-data file {json_path}: {exc}") from exc

        collected_blocks = run_data.get("BaseStats", {}).get("limit")
        branch_targets = len(run_data.get("BranchTargets", []))
        generations = len(run_data.get("generations", []))
        print(
            f"  {json_path.name}: {collected_blocks} block events, "
            f"{branch_targets} branch targets, {generations} generations"
        )
        if args.block_limit and collected_blocks >= args.block_limit:
            print(
                f"  WARNING: hit --block-limit={args.block_limit}; this run may have "
                "stopped before the gameplay time window.",
                file=sys.stderr,
            )

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
