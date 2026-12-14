#!/usr/bin/env python3
"""Memory images: which snapshot frames to take, and what the snapshots show.

Two subcommands, both general (any program's disk log and snapshots):

  frames  choose the frames to take snapshots at, from a disk log
  build   turn snapshots taken at those frames into distinct memory images,
          with the access flags that the snapshots' .acc files carry

An image is the 64 KiB address-space layout a snapshot describes: main RAM
$0000-$BFFF, then the language card's bank 1, bank 2 and high RAM, the same
order as the .lc file. Two snapshots with the same content share one image
id (section 3.2 of the P2 plan). Flags are only kept where they are
trustworthy: a flag at an address is dropped if the byte changed since the
previous snapshot, and an X (opcode) flag is dropped if any byte of the
instruction changed (self-modifying code).

Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md.
Standard library only.
"""

import argparse
import collections
import hashlib
import os
import re
import sys

import kb
import loadmap
import op6502

# The frame kinds, in the order that wins when two kinds name one frame.
KIND_ORDER = ['start', 'pre', 'settle', 'steady', 'periodic', 'final']
# Access-flag bits, as in section 3.1.
FLAG_X, FLAG_R, FLAG_W, FLAG_B = 1, 2, 4, 8
MAIN_SIZE = 0xC000
LC_SIZE = 0x4000
ACC_SIZE = 0x10000
RAM_SIZE = 0x10000
# The id keeps this many recording:frame entries before the +N count (section 3.2).
SEEN_LIMIT = 20


def parse_int_list(text):
    try:
        return [int(part) for part in text.split(',') if part != '']
    except ValueError:
        kb.die(f'error: expected a comma-separated list of numbers, got {text!r}', 2)


def frame_kinds(events, total, gap, settle, steady, periodic):
    """Return {frame: kind} for the frames 1..total-1 (section 3.1 of the P2 plan, T3).

    The emulator numbers frames from 0 and takes the snapshot for frame k at the
    end of its (k+1)-th frame, so a run of `total` frames reaches snapshot frames
    up to total-1 only; frame `total` is never reached (the final frame is total-1).
    """
    limit = total - 1
    bursts = loadmap.split_bursts(events, gap)
    candidates = []
    if limit >= 1:
        candidates.append((1, 'start'))
    for number, burst in enumerate(bursts):
        first, last = burst[0].frame, burst[-1].frame
        candidates.append((first - 1, 'pre'))
        next_first = bursts[number + 1][0].frame if number + 1 < len(bursts) else None
        for offset in settle:
            frame = last + offset
            if next_first is None or frame < next_first:
                candidates.append((frame, 'settle'))
    if bursts:
        candidates.append((bursts[-1][-1].frame + steady, 'steady'))
    if periodic > 0:
        for frame in range(periodic, limit + 1, periodic):
            candidates.append((frame, 'periodic'))
    candidates.append((limit, 'final'))

    chosen = {}
    for frame, kind in candidates:
        if not 1 <= frame <= limit:
            continue
        if frame not in chosen or KIND_ORDER.index(kind) < KIND_ORDER.index(chosen[frame]):
            chosen[frame] = kind
    return chosen


def cmd_frames(args):
    events = loadmap.read_disk_log(args.log)
    chosen = frame_kinds(events, args.frames, args.gap, parse_int_list(args.settle),
                         args.steady, args.periodic)
    if len(chosen) > args.max:
        print(f'error: {len(chosen)} image frames; raise --max to allow', file=sys.stderr)
        return 1
    for frame in sorted(chosen):
        if args.kinds:
            print(f'{frame}\t{chosen[frame]}')
        else:
            print(frame)
    return 0


# ---- build -----------------------------------------------------------------

def physical(ram, lc):
    """The 65536-byte layout of one snapshot: main RAM, then bank 1, bank 2, high."""
    return bytes(ram[:MAIN_SIZE]) + bytes(lc)


class Layout:
    """Maps CPU addresses to indexes of the physical layout, for one opcode's bank.

    The bank argument is the language-card bank an opcode was fetched from
    (1 or 2), or None for main RAM and high RAM. $D000-$DFFF is bank 1 at index
    $C000 + offset, or bank 2 at $D000 + offset; $E000-$FFFF is high RAM at
    index = address; $0000-$BFFF is main RAM at index = address.
    """

    def __init__(self, bank):
        self.bank = bank

    def index(self, cpu):
        cpu &= 0xFFFF
        if cpu < 0xC000:
            return cpu
        if cpu < 0xD000:
            return None                       # I/O, not stored
        if cpu < 0xE000:
            if self.bank == 1:
                return 0xC000 + (cpu - 0xD000)
            if self.bank == 2:
                return 0xD000 + (cpu - 0xD000)
            return None
        return cpu


class CpuView:
    """A read-only mem[cpu] over one image, for op6502.decode."""

    def __init__(self, image, bank):
        self.image = image
        self.layout = Layout(bank)

    def __getitem__(self, cpu):
        index = self.layout.index(cpu)
        return 0 if index is None else self.image[index]


def opcode_location(index):
    """(cpu address, bank) of the byte at physical index, for an opcode fetched there."""
    if index < MAIN_SIZE:
        return index, None
    if index < 0xD000:
        return 0xD000 + (index - 0xC000), 1
    if index < 0xE000:
        return 0xD000 + (index - 0xD000), 2
    return index, None


def instruction_indexes(image, index):
    """The physical indexes of the bytes of the instruction whose opcode is at index.

    Returns None if the opcode is illegal or a byte is not stored.
    """
    cpu, bank = opcode_location(index)
    view = CpuView(image, bank)
    inst = op6502.decode(view, cpu)
    if not inst.legal:
        return None
    layout = Layout(bank)
    indexes = []
    for k in range(inst.size):
        at = layout.index(cpu + k)
        if at is None:
            return None
        indexes.append(at)
    return indexes


def accepted_flags(acc, prev, cur):
    """Return (kept, smc_dropped): the flags of one interval that survive the rules.

    kept is a 65536-byte array; smc_dropped counts X flags dropped for a changed
    instruction. prev and cur are physical layouts of the previous and the
    current snapshot.
    """
    kept = bytearray(ACC_SIZE)
    smc_dropped = 0
    for index in range(ACC_SIZE):
        flags = acc[index]
        if not flags:
            continue
        if flags & FLAG_X:
            # The opcode is one of the instruction's bytes, so a changed opcode
            # is caught here too.
            indexes = instruction_indexes(cur, index)
            if indexes is None or any(prev[i] != cur[i] for i in indexes):
                flags &= ~FLAG_X
                smc_dropped += 1
        if prev[index] != cur[index]:
            continue
        kept[index] = flags
    return kept, smc_dropped


def read_snapshot_dir(snap_dir):
    """Return [(frame, base path, has_acc)] for the snapshots in snap_dir, ascending."""
    if not os.path.isdir(snap_dir):
        kb.die(f'error: {snap_dir}: not a directory', 2)
    found = []
    for name in sorted(os.listdir(snap_dir)):
        match = re.fullmatch(r'(\d{8})\.ram', name)
        if not match:
            continue
        frame = int(match.group(1))
        base = os.path.join(snap_dir, match.group(1))
        for ext in ('lc', 'regs'):
            if not os.path.exists(f'{base}.{ext}'):
                kb.die(f'error: {base}.{ext}: missing', 2)
        found.append((frame, base, os.path.exists(base + '.acc')))
    found.sort()
    return found


def load_kinds(path):
    """Return {frame: kind} from a frames --kinds file; {} if path is None."""
    if path is None:
        return {}
    kinds = {}
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, start=1):
            line = line.rstrip('\n')
            if not line or line.startswith('#'):
                continue
            parts = line.split('\t')
            if len(parts) != 2 or not parts[0].isdigit():
                kb.die(f'error: {path}:{number}: expected frame<TAB>kind', 2)
            kinds[int(parts[0])] = parts[1]
    return kinds


def add_seen(work, image_id, entry):
    """Record entry in WORK/<id>.seen (all entries, for idempotence). True if new."""
    path = os.path.join(work, image_id + '.seen')
    existing = set()
    if os.path.exists(path):
        with open(path, encoding='utf-8') as f:
            existing = {line.rstrip('\n') for line in f if line.strip()}
    if entry in existing:
        return False
    with open(path, 'a', encoding='utf-8', newline='\n') as f:
        f.write(entry + '\n')
    return True


def merge_seen(seen_field, entry):
    """Add entry to a seen field (up to SEEN_LIMIT entries, then +N)."""
    parts = seen_field.split(',') if seen_field not in ('', '-') else []
    extra = 0
    if parts and parts[-1].startswith('+'):
        extra = int(parts.pop()[1:])
    if len(parts) < SEEN_LIMIT:
        parts.append(entry)
    else:
        extra += 1
    if extra:
        parts.append(f'+{extra}')
    return ','.join(parts)


def cmd_build(args):
    kinds = load_kinds(args.kinds)
    snaps = read_snapshot_dir(args.snap)
    if not snaps:
        kb.die(f'error: {args.snap}: no snapshots', 2)
    os.makedirs(args.out, exist_ok=True)
    images_path = os.path.join(args.kb, 'images.tsv')
    rows = kb.read_table_or_empty(images_path, kb.IMAGES_HEADER)
    by_id = {row[0]: row for row in rows}

    new_images = 0
    kept_total = 0
    smc_total = 0
    prev = None
    for frame, base, has_acc in snaps:
        with open(base + '.ram', 'rb') as f:
            ram = f.read()
        with open(base + '.lc', 'rb') as f:
            lc = f.read()
        if len(ram) != RAM_SIZE or len(lc) != LC_SIZE:
            kb.die(f'error: {base}: .ram or .lc has the wrong size', 2)

        cur = physical(ram, lc)
        main_hash = hashlib.sha256(ram[:MAIN_SIZE]).hexdigest()[:16]
        lc_hash = hashlib.sha256(lc).hexdigest()[:16]
        image_id = 'I' + hashlib.sha256(cur).hexdigest()[:8]
        base_id = os.path.join(args.out, image_id)

        if image_id in by_id:
            row = by_id[image_id]
            if row[1] != main_hash or row[2] != lc_hash:
                kb.die(f'error: {image_id}: id collision between two different images; '
                       'use a longer id', 1)
        else:
            row = [image_id, main_hash, lc_hash, kinds.get(frame, '-'), args.recording,
                   str(frame), '-']
            by_id[image_id] = row
            rows.append(row)
            new_images += 1

        entry = f'{args.recording}:{frame}'
        added = add_seen(args.out, image_id, entry)
        if added and entry not in row[6].split(','):
            row[6] = merge_seen(row[6], entry)

        if not os.path.exists(base_id + '.ram'):
            with open(base_id + '.ram', 'wb') as f:
                f.write(ram)
            with open(base_id + '.lc', 'wb') as f:
                f.write(lc)

        if prev is not None and has_acc:
            with open(base + '.acc', 'rb') as f:
                acc = f.read()
            if len(acc) != ACC_SIZE:
                kb.die(f'error: {base}.acc is not {ACC_SIZE} bytes', 2)
            kept, smc = accepted_flags(acc, prev, cur)
            smc_total += smc
            kept_total += sum(1 for value in kept if value)
            acc_path = base_id + '.acc'
            merged = bytearray(ACC_SIZE)
            if os.path.exists(acc_path):
                with open(acc_path, 'rb') as f:
                    merged = bytearray(f.read())
            for index, value in enumerate(kept):
                if value:
                    merged[index] |= value
            with open(acc_path, 'wb') as f:
                f.write(bytes(merged))
        prev = cur

    kb.write_tsv(images_path, kb.IMAGES_HEADER, rows)
    print(f'build: {len(snaps)} snapshots, {new_images} new images, '
          f'{kept_total} flag bytes kept, {smc_total} smc_dropped')
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Choose snapshot frames, and build memory images from snapshots.')
    sub = parser.add_subparsers(dest='command', required=True)

    p_frames = sub.add_parser('frames', help='list the frames to take snapshots at')
    p_frames.add_argument('log', metavar='LOG', help='disk log from a2run --disk-log')
    p_frames.add_argument('--frames', type=int, required=True, metavar='N',
                          help='the number of frames the run has')
    p_frames.add_argument('--gap', type=int, default=60, metavar='N',
                          help='burst gap in frames (default 60)')
    p_frames.add_argument('--settle', default='30,150,600', metavar='LIST',
                          help='frames after a burst to snapshot (default 30,150,600)')
    p_frames.add_argument('--steady', type=int, default=2000, metavar='N',
                          help='frames after the last burst (default 2000)')
    p_frames.add_argument('--periodic', type=int, default=50000, metavar='N',
                          help='every N frames; 0 for none (default 50000)')
    p_frames.add_argument('--max', type=int, default=400, metavar='N',
                          help='refuse to print more than N frames (default 400)')
    p_frames.add_argument('--kinds', action='store_true',
                          help='print frame<TAB>kind instead of the frames only')
    p_frames.set_defaults(func=cmd_frames)

    p_build = sub.add_parser('build', help='build memory images from snapshots')
    p_build.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    p_build.add_argument('--recording', required=True, metavar='ID', help='recording id')
    p_build.add_argument('--snap', required=True, metavar='SNAPDIR',
                         help='snapshots of the run (NNNNNNNN.ram, .lc, .regs, .acc)')
    p_build.add_argument('--kinds', metavar='FILE',
                         help='frame<TAB>kind lines from frames --kinds')
    p_build.add_argument('--out', required=True, metavar='WORK', help='work directory')
    p_build.set_defaults(func=cmd_build)
    return parser


def main():
    args = build_parser().parse_args()
    if args.command == 'frames' and args.periodic < 0:
        kb.die('error: --periodic must not be negative', 2)
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
