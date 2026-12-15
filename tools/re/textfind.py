#!/usr/bin/env python3
"""Find text in disk images, in every encoding the programs use.

This script is general: it works on any 16-sector DOS 3.3 image set described
by a knowledge base made by kb.py. It scans each disk one track at a time
(16 logical sectors, 4096 bytes), so a string that crosses a sector boundary
is found. Formats, in order of priority (a byte belongs to at most one string):

  list    menu items separated by a delimiter (* | / \\ ^ ~ @ #)
  pascal  a length byte, then that many printable low-ASCII bytes
  hi      a run of high-bit text bytes ($A0-$FE or $8D)
  hiend   printable low-ASCII ending in one high-bit byte ($A1-$FE)
  cstr    printable low-ASCII followed by $00
  lo      a run of printable low-ASCII ($09 and $0D allowed inside)

A candidate is kept only if its decoded text passes the word test (the P3 plan,
section 5, T5). For hi, hiend and lo the test is stricter (T18b): at least 8
characters, and either a space between two letters or at least two words.
A pascal length byte inside a text run (a printable byte before it and a
printable byte after its last character) is not a length.

--loads: tracks whose sectors all load to RAM in descending sector order (from
loads.tsv) are scanned in descending logical sector order, so a string that
runs from a sector into the next lower one is found whole (evidence ends in
+crossdown). Sectors that are a source of a transforms.tsv row are skipped.

Subcommands:
  scan   print the strings found, one row per string (writes nothing)
  write  merge the strings found into DIR/strings.tsv (section 3.1); a row of
         the old file that this run does not produce is retired (refuted)
"""

import argparse
import os
import re
import sys

import kb
import loadmap

STRINGS_HEADER = ['disk', 'track', 'sector', 'offset', 'length', 'format', 'text',
                  'confidence', 'evidence']
LIST_DELIMITERS = '*|/\\^~@#'
BAD_CHARS = set('{}|\\^~`@[]_<>')
LETTER_RUN_RE = re.compile(r'[A-Za-z]{2,}')
CASE_RUN_RE = re.compile(r'([A-Z]+|[a-z]+|([A-Z][a-z]+)+)')
TRACK_BYTES = kb.SECTORS_PER_TRACK * kb.SECTOR_SIZE
SECTOR_BYTES = kb.SECTOR_SIZE
MAX_ITEM = 40
FORMAT_ORDER = ['list', 'pascal', 'hi', 'hiend', 'cstr', 'lo']


def printable(b):
    return 0x20 <= b <= 0x7E


def is_hi_class(b):
    return 0xA0 <= b <= 0xFE or b == 0x8D


def decode(data):
    """Return the 7-bit text of bytes data."""
    return ''.join(chr(b & 0x7F) for b in data)


def is_letter(c):
    return 'A' <= c <= 'Z' or 'a' <= c <= 'z'


def has_word(text):
    """True if text has a run of 3 or more letters that contains a vowel."""
    run = ''
    for c in text + ' ':
        if is_letter(c):
            run += c
            continue
        if len(run) >= 3 and any(v in 'AEIOUYaeiouy' for v in run):
            return True
        run = ''
    return False


def count_words(text):
    """Number of maximal letter runs of 3 or more that contain a vowel."""
    count = 0
    run = ''
    for c in text + ' ':
        if is_letter(c):
            run += c
            continue
        if len(run) >= 3 and any(v in 'AEIOUYaeiouy' for v in run):
            count += 1
        run = ''
    return count


def has_letter_space_letter(text):
    return any(is_letter(a) and b == ' ' and is_letter(c)
               for a, b, c in zip(text, text[1:], text[2:]))


def word_test(text, min_chars, strict=False):
    """True if text looks like words (section 5, T5 of the P3 plan).

    strict (hi, hiend, lo; T18b): at least 8 characters, and a space between two
    letters or at least two words.
    """
    if len(text) < min_chars:
        return False
    if strict and not (len(text) >= 8 and (has_letter_space_letter(text)
                                           or count_words(text) >= 2)):
        return False
    if any(c in BAD_CHARS for c in text):
        return False
    letters = [c for c in text if is_letter(c)]
    if len(letters) < 3 or len(set(letters)) < 3:
        return False
    if not has_word(text):
        return False
    odd = sum(1 for run in LETTER_RUN_RE.findall(text) if not CASE_RUN_RE.fullmatch(run))
    if odd > (1 if len(text) >= 16 else 0):
        return False
    run_char, run_len = None, 0
    for c in text:
        if c == run_char:
            run_len += 1
        else:
            run_char, run_len = c, 1
        if run_len > 4 and c not in ' .-=':
            return False
    if len(letters) >= 8:
        vowels = sum(1 for c in letters if c in 'AEIOUYaeiouy')
        if not 0.15 <= vowels / len(letters) <= 0.70:
            return False
    letters_or_spaces = sum(1 for c in text if is_letter(c) or c == ' ')
    if len(text) < 8 and 4 * letters_or_spaces < 3 * len(text):
        return False
    return 2 * letters_or_spaces >= len(text)


def escape(text):
    """Write text as section 3.1 wants it: \\ as \\\\, tab as \\t, others outside $20-$7E as \\xNN."""
    out = []
    for c in text:
        code = ord(c)
        if c == '\\':
            out.append('\\\\')
        elif c == '\t':
            out.append('\\t')
        elif 0x20 <= code <= 0x7E:
            out.append(c)
        else:
            out.append(f'\\x{code:02X}')
    return ''.join(out)


class Track:
    """One track (16 logical sectors) with the bytes already claimed by a string."""

    def __init__(self, data, min_chars, skip=()):
        """skip: positions (sector indexes in scan order) whose bytes are not read."""
        data = bytearray(data)
        self.buf = data
        self.min_chars = min_chars
        self.used = [False] * TRACK_BYTES
        for index in skip:
            for i in range(index * SECTOR_BYTES, (index + 1) * SECTOR_BYTES):
                data[i] = 0
                self.used[i] = True
        self.found = []  # (start, length, format, text, items or None)

    def claim(self, start, length, fmt, text, items=None):
        for i in range(start, start + length):
            self.used[i] = True
        self.found.append((start, length, fmt, text, items))

    def free(self, i):
        return not self.used[i]

    def free_printable(self, i):
        return self.free(i) and printable(self.buf[i])

    def runs(self, pred):
        """Maximal runs [a, b) of free positions where pred holds, ascending."""
        out = []
        i = 0
        while i < TRACK_BYTES:
            if self.free(i) and pred(self.buf[i]):
                a = i
                while i < TRACK_BYTES and self.free(i) and pred(self.buf[i]):
                    i += 1
                out.append((a, i))
            else:
                i += 1
        return out

    def find_lists(self):
        for a, b in self.runs(printable):
            candidates = []
            for delim in LIST_DELIMITERS:
                d = ord(delim)
                cuts = [i for i in range(a, b) if self.buf[i] == d]
                segments = []  # (start, end) of the bytes before each delimiter
                prev = a
                for cut in cuts:
                    segments.append((prev, cut))
                    prev = cut + 1
                k = 0
                while k < len(segments):
                    if not 1 <= segments[k][1] - segments[k][0] <= MAX_ITEM:
                        k += 1
                        continue
                    j = k
                    while j < len(segments) and 1 <= segments[j][1] - segments[j][0] <= MAX_ITEM:
                        j += 1
                    if j - k >= 3:
                        start, end = segments[k][0], segments[j - 1][1] + 1
                        items = ''.join(decode(self.buf[s:e])
                                        for s, e in segments[k:j])
                        if word_test(items, self.min_chars):
                            candidates.append((start, end, j - k, items))
                    k = j
            # Overlapping lists over the same bytes: keep the one with the most items.
            candidates.sort(key=lambda c: (-c[2], c[0]))
            chosen = []
            for start, end, count, items in candidates:
                if all(end <= s or start >= e for s, e, _, _ in chosen):
                    chosen.append((start, end, count, items))
            for start, end, count, items in chosen:
                text = decode(self.buf[start:end])
                self.claim(start, end - start, 'list', text, count)

    def find_pascal(self):
        for i in range(TRACK_BYTES):
            if not self.free(i):
                continue
            n = self.buf[i]
            if not 3 <= n <= 250 or i + n >= TRACK_BYTES:
                continue
            if printable(n) and i > 0 and printable(self.buf[i - 1]):
                continue  # a character inside a text run, not a length
            end = i + 1 + n
            if (printable(self.buf[i - 1]) if i > 0 else False) and \
                    end < TRACK_BYTES and printable(self.buf[end]):
                continue  # a length byte inside text: text on both sides
            body = range(i + 1, i + 1 + n)
            if not all(self.free_printable(j) for j in body):
                continue
            text = decode(self.buf[i + 1:i + 1 + n])
            if word_test(text, self.min_chars):
                self.claim(i, n + 1, 'pascal', text)

    def find_hi(self):
        for a, b in self.runs(is_hi_class):
            text = decode(self.buf[a:b])
            if word_test(text, self.min_chars, True):
                self.claim(a, b - a, 'hi', text)

    def find_hiend(self):
        for j in range(TRACK_BYTES):
            if not self.free(j) or not 0xA1 <= self.buf[j] <= 0xFE:
                continue
            k = j
            while k > 0 and self.free_printable(k - 1):
                k -= 1
            if k == j:
                continue
            text = decode(self.buf[k:j + 1])
            if word_test(text, self.min_chars, True):
                self.claim(k, j + 1 - k, 'hiend', text)

    def find_cstr(self):
        for a, b in self.runs(printable):
            if b < TRACK_BYTES and self.free(b) and self.buf[b] == 0:
                text = decode(self.buf[a:b])
                if word_test(text, self.min_chars):
                    self.claim(a, b + 1 - a, 'cstr', text)

    def find_lo(self):
        for a, b in self.runs(lambda x: printable(x) or x in (0x09, 0x0D)):
            while a < b and not printable(self.buf[a]):
                a += 1
            while b > a and not printable(self.buf[b - 1]):
                b -= 1
            if a == b:
                continue
            text = decode(self.buf[a:b])
            if word_test(text, self.min_chars, True):
                self.claim(a, b - a, 'lo', text)

    def strings(self):
        """Return the candidates of this track, in FORMAT_ORDER then position order."""
        self.find_lists()
        self.find_pascal()
        self.find_hi()
        self.find_hiend()
        self.find_cstr()
        self.find_lo()
        return sorted(self.found, key=lambda f: (FORMAT_ORDER.index(f[2]), f[0]))


def scan_disk(data, min_chars, down_tracks=(), skip_sectors=()):
    """Return the rows (section 3.1, without the disk column) for one disk image.

    down_tracks: tracks scanned in descending logical sector order.
    skip_sectors: (track, sector) pairs whose bytes are not read.
    """
    rows = []
    for track_no in range(kb.TRACKS):
        down = track_no in down_tracks
        base = track_no * TRACK_BYTES
        order = list(range(kb.SECTORS_PER_TRACK))
        if down:
            order.reverse()
        buf = b''.join(data[base + s * SECTOR_BYTES:base + (s + 1) * SECTOR_BYTES]
                       for s in order)
        skip = [i for i, s in enumerate(order) if (track_no, s) in skip_sectors]
        track = Track(buf, min_chars, skip)
        found = []
        for start, length, fmt, text, items in track.strings():
            index, offset = divmod(start, SECTOR_BYTES)
            sector = order[index]
            evidence = f'textfind:{fmt}'
            if fmt == 'list':
                evidence += f',items={items}'
            if (start + length - 1) // SECTOR_BYTES != index:
                evidence += '+crossdown' if down else '+cross'
            found.append((sector, offset, [f'{track_no:02X}', f'{sector:02X}', f'{offset:02X}',
                                           str(length), fmt, escape(text), 'inferred',
                                           evidence]))
        rows.extend(row for _s, _o, row in sorted(found, key=lambda f: (f[0], f[1])))
    return rows


def descending_tracks(kb_dir):
    """{disk: set of tracks} whose loads.tsv rows put higher sectors at lower addresses.

    Rows without a RAM address are ignored. A track needs at least two distinct
    sectors with an address, and every pair of different sectors in it, over all
    rows, must be descending (the higher sector at the lower address).
    """
    path = os.path.join(kb_dir, 'loads.tsv')
    if not os.path.exists(path):
        return {}
    header, table = kb.read_tsv(path)
    places = {}
    for row in table:
        rec = dict(zip(header, row))
        if rec.get('ram_lo', '-') == '-':
            continue
        key = (rec['disk'], int(rec['track'], 16))
        places.setdefault(key, set()).add((int(rec['sector'], 16), int(rec['ram_lo'], 16)))
    result = {}
    for (disk, track), pairs in places.items():
        if len({s for s, _ in pairs}) < 2:
            continue
        if all(ra != rb and (sa > sb) == (ra < rb)
               for sa, ra in pairs for sb, rb in pairs if sa != sb):
            result.setdefault(disk, set()).add(track)
    return result


def transform_sources(kb_dir):
    """{disk: set of (track, sector)} named in the sources of transforms.tsv rows."""
    path = os.path.join(kb_dir, 'transforms.tsv')
    result = {}
    if not os.path.exists(path):
        return result
    header, table = kb.read_tsv(path)
    for row in table:
        rec = dict(zip(header, row))
        for source in rec.get('sources', '').split(','):
            parts = source.split(':')
            if len(parts) == 3:
                result.setdefault(parts[0], set()).add((int(parts[1], 16), int(parts[2], 16)))
    return result


def check_images(kb_dir, pairs):
    """Return (disk_rows, {disk id: image bytes}) after checking the images (exit 2 on error)."""
    disk_rows = loadmap.read_disks(kb_dir)
    images = loadmap.read_images(kb_dir, disk_rows, pairs)
    return disk_rows, images


def scan_all(kb_dir, pairs, min_chars, use_loads=False):
    """Return the full rows (disk first), in disks.tsv order."""
    disk_rows, images = check_images(kb_dir, pairs)
    down = descending_tracks(kb_dir) if use_loads else {}
    skip = transform_sources(kb_dir) if use_loads else {}
    rows = []
    for disk_row in disk_rows:
        disk_id = disk_row[0]
        for row in scan_disk(images[disk_id], min_chars, down.get(disk_id, ()),
                             skip.get(disk_id, ())):
            rows.append([disk_id] + row)
    return disk_rows, rows


def cmd_scan(args):
    _disk_rows, rows = scan_all(args.kb, args.disks, args.min, args.loads)
    for row in rows:
        print('\t'.join(row))
    return 0


def row_key(row, disk_order):
    disk, track, sector, offset, fmt = row[0], row[1], row[2], row[3], row[5]
    return (disk_order[disk], int(track, 16), int(sector, 16), int(offset, 16), fmt)


def cmd_write(args):
    strings_path = os.path.join(args.kb, 'strings.tsv')
    disk_rows, rows = scan_all(args.kb, args.disks, args.min, args.loads)
    disk_order = {row[0]: i for i, row in enumerate(disk_rows)}

    existing = kb.read_table_or_empty(strings_path, STRINGS_HEADER)
    produced = {(row[0], row[1], row[2], row[3], row[5]) for row in rows}
    kept_count = len(existing)
    retired = 0
    for row in existing:
        if (row[7] == 'inferred' and row[8].startswith('textfind:')
                and (row[0], row[1], row[2], row[3], row[5]) not in produced):
            row[7] = 'refuted'
            row[8] += ',retired'
            retired += 1
    keys = {(row[0], row[1], row[2], row[3], row[5]) for row in existing}
    added = []
    for row in rows:
        key = (row[0], row[1], row[2], row[3], row[5])
        if key not in keys:
            keys.add(key)
            added.append(row)
    merged = sorted(existing + added, key=lambda r: row_key(r, disk_order))
    kb.write_tsv(strings_path, STRINGS_HEADER, merged)
    print(f'textfind: {len(rows)} strings found, {len(added)} added, {kept_count} kept, '
          f'{retired} retired')
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Find text in disk images in every encoding the programs use.')
    sub = parser.add_subparsers(dest='command', required=True)

    p_scan = sub.add_parser('scan', help='print the strings found (writes nothing)')
    p_scan.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    p_scan.add_argument('--min', type=int, default=4, metavar='N',
                        help='fewest characters in a kept string (default 4)')
    p_scan.add_argument('--loads', action='store_true',
                        help='scan tracks that load downward in descending sector order; '
                        'skip transform source sectors')
    p_scan.add_argument('disks', nargs='+', metavar='ID=IMAGE', help='disk id and image path')
    p_scan.set_defaults(func=cmd_scan)

    p_write = sub.add_parser('write', help='merge the strings found into strings.tsv')
    p_write.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    p_write.add_argument('--min', type=int, default=4, metavar='N',
                         help='fewest characters in a kept string (default 4)')
    p_write.add_argument('--loads', action='store_true',
                        help='scan tracks that load downward in descending sector order; '
                        'skip transform source sectors')
    p_write.add_argument('disks', nargs='+', metavar='ID=IMAGE', help='disk id and image path')
    p_write.set_defaults(func=cmd_write)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
