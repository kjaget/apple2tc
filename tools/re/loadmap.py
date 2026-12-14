#!/usr/bin/env python3
"""Load map: which sectors a program read from disk, and where they ended up.

This script is general: it works on the disk logs of any program (written by
`a2run --disk-log=`), and on any knowledge base made by kb.py. The format
is the one in the load-map plan's section 3 (see docs/decompiling/reverse-engineering.md).

Subcommands:
  bursts     group the events of a disk log into bursts
  snapframes list the frames to take RAM snapshots at
  locate     find where each read sector is in the RAM snapshots
  apply      merge locate output into the knowledge base
  report     how much of each disk the recordings read
"""

import argparse
import bisect
import collections
import hashlib
import os
import re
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


# Bursts are split with this gap when locate gives them their group numbers.
LOCATE_GAP = 60
# A RAM snapshot is 64 KiB; the language-card file is 16 KiB (section 3.2).
SNAP_RAM_SIZE = 0x10000
SNAP_LC_SIZE = 0x4000
# locate stops counting matches of one sector at this many.
MAX_HITS = 16
SECTOR_SIZE = kb.SECTOR_SIZE


def read_disks(kb_dir):
    """Return the rows of DIR/disks.tsv; exit 2 if it is missing or malformed."""
    path = os.path.join(kb_dir, 'disks.tsv')
    if not os.path.exists(path):
        kb.die(f'error: {path}: missing', 2)
    header, rows = kb.read_tsv(path)
    if header != kb.DISKS_HEADER:
        kb.die(f'error: {path}: header is not the one in section 3.1', 2)
    return rows


def read_images(kb_dir, disk_rows, pairs):
    """Return {disk id: image bytes} for the ID=PATH arguments; exit 2 on any mismatch."""
    given = dict(kb.parse_disk_args(pairs))
    known = [row[0] for row in disk_rows]
    missing = [disk_id for disk_id in known if disk_id not in given]
    unknown = [disk_id for disk_id in given if disk_id not in known]
    if missing:
        kb.die(f'error: no ID=PATH given for: {" ".join(missing)}', 2)
    if unknown:
        kb.die(f'error: ID not in {os.path.join(kb_dir, "disks.tsv")}: {" ".join(unknown)}', 2)
    images = {}
    for disk_id, file_name, nbytes, sha, _fmt in disk_rows:
        path = given[disk_id]
        data = kb.read_file_or_none(path)
        if data is None:
            kb.die(f'error: {path}: cannot read', 2)
        if str(len(data)) != nbytes or hashlib.sha256(data).hexdigest() != sha:
            kb.die(f'error: {path}: is not the image {disk_id} ({file_name}) that '
                   f'{kb_dir} describes', 2)
        images[disk_id] = data
    return images


class Snapshots:
    """The RAM snapshots in one directory, read on demand (the last two kept in memory)."""

    def __init__(self, snap_dir):
        if not os.path.isdir(snap_dir):
            kb.die(f'error: {snap_dir}: not a directory', 2)
        self.dir = snap_dir
        self.frames = []
        for name in sorted(os.listdir(snap_dir)):
            match = re.fullmatch(r'(\d{8})\.ram', name)
            if not match:
                continue
            lc = os.path.join(snap_dir, match.group(1) + '.lc')
            if not os.path.exists(lc):
                kb.die(f'error: {os.path.join(snap_dir, name)} has no .lc file', 2)
            self.frames.append(int(match.group(1)))
        self.frames.sort()
        self._loaded = collections.OrderedDict()

    def at_or_after(self, frame):
        """The smallest snapshot frame >= frame, or None."""
        index = bisect.bisect_left(self.frames, frame)
        return self.frames[index] if index < len(self.frames) else None

    def frames_between(self, lo, hi):
        """The snapshot frames f with lo <= f <= hi, ascending."""
        return self.frames[bisect.bisect_left(self.frames, lo):bisect.bisect_right(self.frames, hi)]

    def regions(self, frame):
        """Return [(bank, base address, bytes)] for the searchable RAM of one snapshot."""
        if frame in self._loaded:
            self._loaded.move_to_end(frame)
            return self._loaded[frame]
        base = os.path.join(self.dir, f'{frame:08d}')
        ram = kb.read_file_or_none(base + '.ram')
        lc = kb.read_file_or_none(base + '.lc')
        if ram is None or len(ram) != SNAP_RAM_SIZE:
            kb.die(f'error: {base}.ram is not a {SNAP_RAM_SIZE}-byte snapshot', 2)
        if lc is None or len(lc) != SNAP_LC_SIZE:
            kb.die(f'error: {base}.lc is not a {SNAP_LC_SIZE}-byte snapshot', 2)
        regions = [
            ('main', 0x0000, ram[0x0000:0xC000]),
            ('lc1', 0xD000, lc[0x0000:0x1000]),
            ('lc2', 0xD000, lc[0x1000:0x2000]),
            ('hi', 0xE000, lc[0x2000:0x4000]),
        ]
        self._loaded[frame] = regions
        while len(self._loaded) > 2:
            self._loaded.popitem(last=False)
        return regions


def find_sector(content, regions):
    """Return [(bank, address)] for each place content occurs, up to MAX_HITS."""
    hits = []
    for bank, base, data in regions:
        start = 0
        while len(hits) < MAX_HITS:
            pos = data.find(content, start)
            if pos < 0:
                break
            hits.append((bank, base + pos))
            start = pos + 1
    return hits


def locate_sector(snaps, event_frame, content, window):
    """Return (bank, address, evidence) for one read sector (P1 T1 rules).

    With window 0 the one candidate is the first snapshot at or after the event,
    as before. With window W the candidates are every snapshot from the event's
    frame to the frame plus W, ascending: the first one with exactly one hit
    gives the location; if none has exactly one, the evidence is ambiguous:N
    from the first that had several, else absent.
    """
    first = snaps.at_or_after(event_frame)
    if first is None:
        return None, None, 'no-snapshot'
    if window == 0:
        frames = [first]
    else:
        frames = snaps.frames_between(event_frame, event_frame + window)
    ambiguous = None
    for frame in frames:
        hits = find_sector(content, snaps.regions(frame))
        if len(hits) == 1:
            bank, address = hits[0]
            return bank, address, f'snap:{frame}'
        if len(hits) > 1 and ambiguous is None:
            ambiguous = len(hits)
    if ambiguous is not None:
        return None, None, f'ambiguous:{ambiguous}'
    return None, None, 'absent'


def cmd_locate(args):
    disk_rows = read_disks(args.kb)
    images = read_images(args.kb, disk_rows, args.disks)
    file_to_disk = {row[1]: row[0] for row in disk_rows}
    events = read_disk_log(args.log)
    snaps = Snapshots(args.snap)

    groups = []
    for number, burst in enumerate(split_bursts(events, LOCATE_GAP), start=1):
        groups.extend([number] * len(burst))

    rows = []
    counts = collections.Counter()
    for event, group in zip(events, groups):
        if event.image not in file_to_disk:
            kb.die(f'error: log image {event.image!r} is not a file in disks.tsv', 2)
        disk_id = file_to_disk[event.image]
        if not (0 <= event.track < kb.TRACKS and 0 <= event.sector < kb.SECTORS_PER_TRACK):
            kb.die(f'error: log event at frame {event.frame} has a track or sector out of range',
                   2)
        offset = (event.track * kb.SECTORS_PER_TRACK + event.sector) * SECTOR_SIZE
        content = images[disk_id][offset:offset + SECTOR_SIZE]

        ram_lo = ram_hi = bank = '-'
        if content == bytes([content[0]]) * SECTOR_SIZE:
            evidence = 'uniform'
        else:
            found, address, evidence = locate_sector(snaps, event.frame, content, args.window)
            if address is not None:
                bank = found
                ram_lo = f'{address:04X}'
                ram_hi = f'{address + SECTOR_SIZE - 1:04X}'
        counts[evidence.split(':')[0]] += 1
        rows.append([args.recording, str(event.frame), str(event.cycle), f'b{group}', disk_id,
                     f'{event.track:02X}', f'{event.sector:02X}', ram_lo, ram_hi, bank, evidence])

    kb.write_tsv(args.out, kb.HEADER_ONLY_FILES['loads.tsv'], rows)
    located = sum(1 for row in rows if row[7] != '-')
    print(f'locate: {len(events)} events, {located} located, {counts["uniform"]} uniform, '
          f'{counts["absent"]} absent, {counts["ambiguous"]} ambiguous, '
          f'{counts["no-snapshot"]} no-snapshot', file=sys.stderr)
    return 0


OVERLAY_HEADER = kb.HEADER_ONLY_FILES['overlays.tsv']
LOADS_HEADER = kb.HEADER_ONLY_FILES['loads.tsv']


def refuse_comment_lines(path):
    """Exit 1 if a knowledge-base file has a # line: rewriting it would drop that line."""
    with open(path, encoding='utf-8') as f:
        for line in f:
            if line.startswith('#'):
                kb.die(f'error: {path}: has a line that starts with #; apply would drop it. '
                       'Remove that line first', 1)


def read_table(path, header):
    """Return the data rows of a knowledge-base TSV whose header must be `header`."""
    if not os.path.exists(path):
        kb.die(f'error: {path}: missing', 2)
    head, rows = kb.read_tsv(path)
    if head != header:
        kb.die(f'error: {path}: header is not the one in the knowledge base', 2)
    for row in rows:
        if len(row) != len(header):
            kb.die(f'error: {path}: malformed row {row!r}', 2)
    return rows


def source_sectors(burst_rows, disk_order):
    """The section 3.4 text for the distinct sectors of a burst, e.g. d1:01:00-0F,d1:02:09."""
    keys = sorted({(r[4], r[5], r[6]) for r in burst_rows},
                  key=lambda k: (disk_order.get(k[0], len(disk_order)), k[1], k[2]))
    for disk_id, _track, _sector in keys:
        if disk_id not in disk_order:
            kb.die(f'error: loads row names disk {disk_id!r}, which is not in disks.tsv', 2)
    parts = []
    i = 0
    while i < len(keys):
        disk_id, track, first = keys[i]
        j = i
        while (j + 1 < len(keys) and keys[j + 1][0] == disk_id and keys[j + 1][1] == track
               and int(keys[j + 1][2], 16) == int(keys[j][2], 16) + 1):
            j += 1
        last = keys[j][2]
        parts.append(f'{disk_id}:{track}:{first}' if j == i else f'{disk_id}:{track}:{first}-{last}')
        i = j + 1
    return ','.join(parts)


def bounding_range(located):
    """(bank, ram_lo, ram_hi) of the located rows in the bank holding most of them, or None.

    Ties go to the bank that appears first in the rows.
    """
    if not located:
        return None
    counts = collections.Counter(row[9] for row in located)
    banks = list(dict.fromkeys(row[9] for row in located))
    best = max(banks, key=lambda bank: counts[bank])
    in_bank = [row for row in located if row[9] == best]
    return best, min(row[7] for row in in_bank), max(row[8] for row in in_bank)


def range_text(rng):
    bank, lo, hi = rng
    return f'{bank}:{lo}-{hi}'


def cmd_apply(args):
    kb_dir = args.kb
    disk_order = {row[0]: i for i, row in enumerate(read_disks(kb_dir))}
    loads_path = os.path.join(kb_dir, 'loads.tsv')
    overlays_path = os.path.join(kb_dir, 'overlays.tsv')
    sectors_path = os.path.join(kb_dir, 'sectors.tsv')
    for path in (loads_path, overlays_path, sectors_path):
        refuse_comment_lines(path)

    loads = read_table(loads_path, LOADS_HEADER)
    overlays = read_table(overlays_path, OVERLAY_HEADER)
    sectors = read_table(sectors_path, kb.SECTORS_HEADER)

    # One loads row per read: keyed without the RAM address, so a later
    # location of the same read can replace an unlocated row (P1 T1).
    load_index = {}
    for index, r in enumerate(loads):
        load_index.setdefault((r[0], r[1], r[4], r[5], r[6]), index)
    overlay_by_source = {row[5]: row for row in overlays}
    next_number = max([int(row[0][1:]) for row in overlays] or [0]) + 1
    sector_index = {(r[0], r[1], r[2]): i for i, r in enumerate(sectors)}

    added = 0
    upgraded = 0
    new_overlays = 0
    for path in args.loads:
        rows = read_table(path, LOADS_HEADER)
        bursts = collections.OrderedDict()
        for row in rows:
            bursts.setdefault((row[0], row[3]), []).append(row)

        for (recording, _group), burst_rows in bursts.items():
            source = source_sectors(burst_rows, disk_order)
            rng = bounding_range([row for row in burst_rows if row[7] != '-'])
            overlay = overlay_by_source.get(source)
            if overlay is None:
                overlay_id = f'L{next_number:02d}'
                next_number += 1
                overlay = [overlay_id, '-', '-', '-', '-', source, f'P1:{recording}']
                if rng:
                    overlay[2], overlay[3], overlay[4] = rng[1], rng[2], rng[0]
                overlays.append(overlay)
                overlay_by_source[source] = overlay
                new_overlays += 1
            elif rng and overlay[2] != '-' and (overlay[4], overlay[2], overlay[3]) != rng:
                # A different range is a conflict: report it, and leave the row alone.
                print(f'CONFLICT overlay {overlay[0]}: range {range_text((overlay[4], overlay[2], overlay[3]))}'
                      f' differs from {range_text(rng)}', file=sys.stderr)
            else:
                if recording not in overlay[6].split(':', 1)[-1].split(','):
                    overlay[6] += ',' + recording
                if rng and overlay[2] == '-':
                    overlay[2], overlay[3], overlay[4] = rng[1], rng[2], rng[0]

            for row in burst_rows:
                new_row = row[:3] + [overlay[0]] + row[4:]
                key = (row[0], row[1], row[4], row[5], row[6])
                if key not in load_index:
                    load_index[key] = len(loads)
                    loads.append(new_row)
                    added += 1
                    continue
                index = load_index[key]
                old = loads[index]
                if old[7] == '-' and new_row[7] != '-':
                    # Learning where an unlocated read went: replace the row.
                    loads[index] = new_row
                    upgraded += 1
                elif new_row[7] != '-' and old[7] != '-' and old[7:10] != new_row[7:10]:
                    print(f'CONFLICT loads {key[0]} frame {key[1]} {key[2]} '
                          f'T{key[3]} S{key[4]}: {range_text((old[9], old[7], old[8]))} '
                          f'differs from {range_text((new_row[9], new_row[7], new_row[8]))}',
                          file=sys.stderr)

    changed = set()
    for row in loads:
        index = sector_index.get((row[4], row[5], row[6]))
        if index is None:
            kb.die(f'error: loads row for disk {row[4]} T{row[5]} S{row[6]} has no sectors.tsv row', 2)
        sector = sectors[index]
        if sector[7] == 'unread':
            sector[7], sector[9], sector[10] = 'loaded', 'observed', 'loads.tsv'
            changed.add(index)
        if sector[8] == '-':
            sector[8] = row[3]
            changed.add(index)

    kb.write_tsv(overlays_path, OVERLAY_HEADER, overlays)
    kb.write_tsv(loads_path, LOADS_HEADER, loads)
    kb.write_tsv(sectors_path, kb.SECTORS_HEADER, sectors)
    print(f'apply: {added} loads rows added, {upgraded} loads rows upgraded, '
          f'{new_overlays} overlays added, {len(changed)} sectors changed')
    return 0


def cmd_report(args):
    disks = read_disks(args.kb)
    sectors = read_table(os.path.join(args.kb, 'sectors.tsv'), kb.SECTORS_HEADER)
    loads = read_table(os.path.join(args.kb, 'loads.tsv'), LOADS_HEADER)

    evidence = collections.defaultdict(list)
    located = set()
    for row in loads:
        key = (row[4], row[5], row[6])
        evidence[key].append(row[10])
        if row[7] != '-':
            located.add(key)

    unlocated_lines = []
    for disk_row in disks:
        disk_id = disk_row[0]
        rows = [s for s in sectors if s[0] == disk_id]
        read_rows = [s for s in rows if (s[0], s[1], s[2]) in evidence]
        uniform = sum(1 for s in rows if s[6] != '-')
        read_located = sum(1 for s in read_rows if (s[0], s[1], s[2]) in located)
        unlocated = [s for s in read_rows if s[6] == '-' and (s[0], s[1], s[2]) not in located]
        unread_nonuniform = sum(1 for s in rows
                                if (s[0], s[1], s[2]) not in evidence and s[6] == '-')
        print(f'{disk_id}: sectors={len(rows)} uniform={uniform} read={len(read_rows)} '
              f'read_located={read_located} read_unlocated_nonuniform={len(unlocated)} '
              f'unread_nonuniform={unread_nonuniform}')
        for s in unlocated:
            unlocated_lines.append(f'{s[0]}\t{s[1]}\t{s[2]}\t'
                                   + '/'.join(evidence[(s[0], s[1], s[2])]))

    if args.list_unlocated:
        for line in unlocated_lines:
            print(line)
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

    p_locate = sub.add_parser('locate', help='find where each read sector is in RAM')
    p_locate.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    p_locate.add_argument('--recording', required=True, metavar='ID', help='recording id')
    p_locate.add_argument('--log', required=True, metavar='LOG', help='disk log of the recording')
    p_locate.add_argument('--snap', required=True, metavar='SNAPDIR',
                          help='directory of the recording\'s RAM snapshots')
    p_locate.add_argument('--out', required=True, metavar='FILE', help='loads.tsv-format output')
    p_locate.add_argument('--window', type=int, default=0, metavar='W',
                          help='also try the snapshots up to W frames after each read '
                               '(default 0: only the first snapshot at or after the read)')
    p_locate.add_argument('disks', nargs='+', metavar='ID=IMAGE', help='disk id and image path')
    p_locate.set_defaults(func=cmd_locate)

    p_apply = sub.add_parser('apply', help='merge locate output into the knowledge base')
    p_apply.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    p_apply.add_argument('loads', nargs='+', metavar='LOADS_FILE',
                         help='locate output, applied in the order given')
    p_apply.set_defaults(func=cmd_apply)

    p_report = sub.add_parser('report', help='how much of each disk the recordings read')
    p_report.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    p_report.add_argument('--list-unlocated', action='store_true',
                          help='also list the read, non-uniform sectors that have no location')
    p_report.set_defaults(func=cmd_report)
    return parser


def main():
    args = build_parser().parse_args()
    if args.command == 'snapframes' and args.every < 1:
        kb.die('error: --every must be at least 1', 2)
    if args.command == 'locate' and args.window < 0:
        kb.die('error: --window must not be negative', 2)
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
