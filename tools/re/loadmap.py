#!/usr/bin/env python3
"""Load map: which sectors a program read from disk, and where they ended up.

This script is general: it works on the disk logs of any program (written by
`a2run --disk-log=`), and on any knowledge base made by kb.py. The format
is section 3 of docs/plans/2026-12-14-eos-p1-load-map-plan.md.

Subcommands:
  bursts     group the events of a disk log into bursts
  snapframes list the frames to take RAM snapshots at
"""

import argparse
import collections
import sys

import kb

LOG_MAGIC = '# a2host disk log v1'
LOG_HEADER = 'frame\tcycle\tdrive\timage\ttrack\tsector\tphys'
Event = collections.namedtuple('Event', 'frame cycle drive image track sector phys')


def read_disk_log(path):
    """Return the events of a disk log; exit 2 if the file is not one."""
    try:
        with open(path, encoding='utf-8') as f:
            lines = f.read().split('\n')
    except OSError as err:
        kb.die(f'error: {path}: {err.strerror}', 2)
    if not lines or lines[0] != LOG_MAGIC:
        kb.die(f'error: {path}: first line is not {LOG_MAGIC!r}', 2)
    body = [line for line in lines[1:] if line and not line.startswith('#')]
    if not body or body[0] != LOG_HEADER:
        kb.die(f'error: {path}: the header line is not {LOG_HEADER!r}', 2)

    events = []
    for number, line in enumerate(body[1:], start=1):
        fields = line.split('\t')
        if len(fields) != 7:
            kb.die(f'error: {path}: event {number} has {len(fields)} fields, expected 7', 2)
        frame, cycle, drive, image, track, sector, phys = fields
        try:
            events.append(Event(int(frame), int(cycle), int(drive), image,
                                int(track, 16), int(sector, 16), int(phys, 16)))
        except ValueError:
            kb.die(f'error: {path}: event {number} has a field that is not a number', 2)
    return events


def split_bursts(events, gap):
    """Split events into bursts: a new burst starts when the frame is more than gap later."""
    bursts = []
    for event in events:
        if bursts and event.frame - bursts[-1][-1].frame <= gap:
            bursts[-1].append(event)
        else:
            bursts.append([event])
    return bursts


def cmd_bursts(args):
    events = read_disk_log(args.log)
    print('burst\tfirst\tlast\tevents\timages')
    for number, burst in enumerate(split_bursts(events, args.gap), start=1):
        images = ','.join(sorted({event.image for event in burst}))
        print(f'{number}\t{burst[0].frame}\t{burst[-1].frame}\t{len(burst)}\t{images}')
    return 0


def snapshot_frames(events, gap, margin, every):
    """Return the sorted frames to snapshot (section 4 of the P1 plan, T4)."""
    frames = set()
    for burst in split_bursts(events, gap):
        for position, event in enumerate(burst, start=1):
            if position % every == 0:
                frames.add(event.frame + margin)
        frames.add(burst[-1].frame + margin)
    return sorted(frames)


def cmd_snapframes(args):
    events = read_disk_log(args.log)
    frames = snapshot_frames(events, args.gap, args.margin, args.every)
    if len(frames) > args.max:
        print(f'error: {len(frames)} snapshot frames; raise --max to allow', file=sys.stderr)
        return 1
    for frame in frames:
        print(frame)
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Load map: bursts of disk reads, snapshot frames, and where sectors landed.')
    sub = parser.add_subparsers(dest='command', required=True)

    p_bursts = sub.add_parser('bursts', help='group the events of a disk log into bursts')
    p_bursts.add_argument('log', metavar='LOG', help='disk log from a2run --disk-log')
    p_bursts.add_argument('--gap', type=int, default=60, metavar='N',
                          help='a new burst starts after more than N frames (default 60)')
    p_bursts.set_defaults(func=cmd_bursts)

    p_snap = sub.add_parser('snapframes', help='list the frames to take RAM snapshots at')
    p_snap.add_argument('log', metavar='LOG', help='disk log from a2run --disk-log')
    p_snap.add_argument('--gap', type=int, default=60, metavar='N',
                        help='burst gap in frames (default 60)')
    p_snap.add_argument('--margin', type=int, default=2, metavar='M',
                        help='frames after an event to snapshot (default 2)')
    p_snap.add_argument('--every', type=int, default=16, metavar='K',
                        help='snapshot after every K-th event of a burst (default 16)')
    p_snap.add_argument('--max', type=int, default=2000, metavar='N',
                        help='refuse to print more than N frames (default 2000)')
    p_snap.set_defaults(func=cmd_snapframes)
    return parser


def main():
    args = build_parser().parse_args()
    if args.command == 'snapframes' and args.every < 1:
        kb.die('error: --every must be at least 1', 2)
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
