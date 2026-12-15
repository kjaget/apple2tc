#!/usr/bin/env python3
"""Fingerprint of each disk sector: what its bytes look like, and how much is claimed.

    fingerprint.py --kb DIR DISKID=IMAGE ... [--only-unexplained]

Writes one TSV row per sector of the disks named (in sectors.tsv order), with
the columns

    disk track sector class claimed entropy distinct top top_pct lo_pct hi_pct
    legal_pct longest_run even_entropy odd_entropy

class: from sectors.tsv. claimed: the number of the sector's bytes with any row
in claims.tsv (missing files count as empty). entropy: Shannon entropy of the 256
bytes in bits per byte, 2 decimals; even_entropy and odd_entropy the same over
the 128 even and the 128 odd offsets. distinct: the number of distinct byte
values. top: the most common byte (lowest value on a tie), top_pct its share in
percent. lo_pct: share of bytes in $20-$7E; hi_pct: share in $A0-$FE; legal_pct:
share of bytes that are legal opcodes (op6502). Percentages are integers,
rounded down. longest_run: the longest run of one byte value.

--only-unexplained keeps only the sectors that have a loads.tsv row, fill `-`
in sectors.tsv, and claimed < 64.

The images are checked against disks.tsv first, as loadmap.py locate does.
Output is deterministic. Standard library only.
"""

import argparse
import collections
import math
import os
import sys

import kb
import loadmap
import op6502

SECTOR_SIZE = kb.SECTOR_SIZE
UNEXPLAINED_CLAIM_LIMIT = 64
HEADER = ['disk', 'track', 'sector', 'class', 'claimed', 'entropy', 'distinct', 'top',
          'top_pct', 'lo_pct', 'hi_pct', 'legal_pct', 'longest_run', 'even_entropy',
          'odd_entropy']
LEGAL_BYTE = [op6502.OPS[b].legal for b in range(256)]


def entropy(values):
    """Shannon entropy in bits per byte, as a float (0.0 for one repeated value)."""
    counts = collections.Counter(values)
    total = len(values)
    result = 0.0
    for count in counts.values():
        p = count / total
        result -= p * math.log2(p)
    return result


def percent(count, total):
    return count * 100 // total


def longest_run(data):
    best = run = 0
    previous = None
    for b in data:
        run = run + 1 if b == previous else 1
        previous = b
        best = max(best, run)
    return best


def sector_stats(data):
    """The fingerprint columns of one 256-byte sector (in HEADER order after the keys)."""
    counts = collections.Counter(data)
    top_value, top_count = min(counts.items(), key=lambda item: (-item[1], item[0]))
    lo = sum(1 for b in data if 0x20 <= b <= 0x7E)
    hi = sum(1 for b in data if 0xA0 <= b <= 0xFE)
    legal = sum(1 for b in data if LEGAL_BYTE[b])
    return [
        f'{entropy(data):.2f}',
        str(len(counts)),
        f'{top_value:02X}',
        str(percent(top_count, len(data))),
        str(percent(lo, len(data))),
        str(percent(hi, len(data))),
        str(percent(legal, len(data))),
        str(longest_run(data)),
        f'{entropy(data[0::2]):.2f}',
        f'{entropy(data[1::2]):.2f}',
    ]


def read_sectors_tsv(kb_dir):
    """The data rows of DIR/sectors.tsv (section 3.2); exit 2 if missing or malformed."""
    path = os.path.join(kb_dir, 'sectors.tsv')
    if not os.path.exists(path):
        kb.die(f'error: {path}: missing', 2)
    header, rows = kb.read_tsv(path)
    if header != kb.SECTORS_HEADER:
        kb.die(f'error: {path}: header is not the one in section 3.2', 2)
    for row in rows:
        if len(row) != len(kb.SECTORS_HEADER):
            kb.die(f'error: {path}: malformed row {row!r}', 2)
    return rows


def claimed_offsets(kb_dir):
    """{(disk, track, sector): set of offsets in the sector with any claim}."""
    claimed = collections.defaultdict(set)
    rows = kb.read_table_or_empty(os.path.join(kb_dir, 'claims.tsv'), kb.CLAIMS_HEADER)
    for disk, track, sector, start, end, _kind, _evidence in rows:
        key = (disk, int(track, 16), int(sector, 16))
        lo = max(int(start, 16), 0)
        hi = min(int(end, 16), SECTOR_SIZE - 1)
        claimed[key].update(range(lo, hi + 1))
    return claimed


def loaded_sectors(kb_dir):
    """The (disk, track, sector) keys that have a loads.tsv row."""
    rows = kb.read_table_or_empty(os.path.join(kb_dir, 'loads.tsv'),
                                  kb.HEADER_ONLY_FILES['loads.tsv'])
    return {(row[4], int(row[5], 16), int(row[6], 16)) for row in rows}


def cmd_fingerprint(args):
    disk_rows = loadmap.read_disks(args.kb)
    images = loadmap.read_images(args.kb, disk_rows, args.disks)
    sector_rows = read_sectors_tsv(args.kb)
    claimed = claimed_offsets(args.kb)
    loaded = loaded_sectors(args.kb)

    print('\t'.join(HEADER))
    for row in sector_rows:
        disk_id = row[0]
        if disk_id not in images:
            continue
        track, sector = int(row[1], 16), int(row[2], 16)
        if not (0 <= track < kb.TRACKS and 0 <= sector < kb.SECTORS_PER_TRACK):
            kb.die(f'error: sectors.tsv row {row!r} has a track or sector out of range', 2)
        key = (disk_id, track, sector)
        claim_count = len(claimed.get(key, ()))
        fill = row[6]
        if args.only_unexplained and not (
                key in loaded and fill == '-' and claim_count < UNEXPLAINED_CLAIM_LIMIT):
            continue
        offset = (track * kb.SECTORS_PER_TRACK + sector) * SECTOR_SIZE
        data = images[disk_id][offset:offset + SECTOR_SIZE]
        stats = sector_stats(data)
        out = [disk_id, f'{track:02X}', f'{sector:02X}', row[7], str(claim_count)] + stats
        print('\t'.join(out))
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Fingerprint each sector of the disk images: byte statistics and claims.')
    parser.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    parser.add_argument('--only-unexplained', action='store_true',
                        help='only loaded sectors with no fill and fewer than 64 claimed bytes')
    parser.add_argument('disks', nargs='+', metavar='ID=IMAGE', help='disk id and image path')
    parser.set_defaults(func=cmd_fingerprint)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
