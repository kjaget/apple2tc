#!/usr/bin/env python3
"""Where is each disk sector in a memory image, by content.

A sector that a program read from disk is usually copied to RAM, sometimes
unchanged. This module finds the copies: a full match of its 256 bytes, or,
for a sector with no full match, the 64-byte quarters that still match, which
show where a partly rewritten sector sat.

find_sectors() is the library function. The command prints the hits for one
image as TSV, with the image checked against the knowledge base first:

    provenance.py --kb DIR --image WORK/<id> DISKID=IMAGE ...

The subcommand ram turns disk coordinates into RAM addresses:

    provenance.py ram --kb DIR --image WORK/<id> --keys FILE DISKID=IMAGE ...

FILE has one coordinate (disk:track:sector:offset, hex) per line, optionally
followed by a tab, a length and a name. Each is looked up through its sector's
full hits (ordinary sectors and the decoded chunks of transforms.tsv); the
output columns are key addr region len name status, and status is ok (exactly
one full hit), none, quarter (only quarter hits) or ambiguous:N.

General: it works on any image and any disks in a knowledge base made by
kb.py. Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
(T5). Standard library only.
"""

import argparse
import collections
import os
import sys

import kb
import loadmap

SECTOR = kb.SECTOR_SIZE
QUARTER = SECTOR // 4
# A sector, and each quarter, stops counting matches at this many.
MAX_HITS = 16
REGION_ORDER = ('main', 'lc1', 'lc2', 'hi')

Hit = collections.namedtuple('Hit', 'region offset disk track sector kind q dups')


def occurrences(region, needle, limit):
    """Up to limit offsets where needle occurs in region, ascending, overlaps included."""
    found = []
    start = 0
    while len(found) < limit:
        pos = region.find(needle, start)
        if pos < 0:
            break
        found.append(pos)
        start = pos + 1
    return found


def find_sectors(image, sectors):
    """Return the hits of each sector in an image.

    image is {'main': bytes, 'lc1': bytes, 'lc2': bytes, 'hi': bytes}: the four
    regions of one snapshot (section 3.2 of the P2 plan). sectors is a list of
    (disk, track, sector, bytes), the 256 bytes of each sector; sectors with
    identical bytes are separate entries and get one hit each at every place
    their bytes occur.

    A full hit has kind 'full' and q None. A sector with no full hit anywhere
    gets quarter hits: each quarter (skipping one whose bytes are all equal)
    is searched for, at most MAX_HITS per quarter, and a hit's offset is that
    of the whole sector (quarter offset minus 64 * q), skipped if it would be
    negative or run past the end of the region. Each hit's dups is the number
    of the given sectors with the same bytes.
    """
    counts = collections.Counter(data for _disk, _track, _sector, data in sectors)
    hits = []
    for disk, track, sector, data in sectors:
        dups = counts[data]
        full = []
        for region in REGION_ORDER:
            room = MAX_HITS - len(full)
            if room <= 0:
                break
            for offset in occurrences(image[region], data, room):
                full.append(Hit(region, offset, disk, track, sector, 'full', None, dups))
        if full:
            hits.extend(full)
            continue
        for q in range(4):
            part = data[QUARTER * q:QUARTER * (q + 1)]
            if part == bytes([part[0]]) * QUARTER:
                continue
            matches = []
            for region in REGION_ORDER:
                room = MAX_HITS - len(matches)
                if room <= 0:
                    break
                matches.extend((region, offset)
                               for offset in occurrences(image[region], part, room))
            for region, offset in matches:
                start = offset - QUARTER * q
                if start < 0 or start + SECTOR > len(image[region]):
                    continue
                hits.append(Hit(region, start, disk, track, sector, 'quarter', q, dups))
    return hits


RUN = 16
MAX_PATCHED = 16
_BLOCK = 8


def code_runs(offsets):
    """Start offsets of the 16-byte runs of consecutive offsets in a page, ascending.

    Each maximal stretch of consecutive offsets is cut into runs from its start.
    """
    runs = []
    stretch = None
    for offset in sorted(set(offsets)) + [None]:
        if stretch is not None and offset == stretch[1]:
            stretch[1] += 1
            continue
        if stretch is not None:
            runs.extend(range(stretch[0], stretch[1] - RUN + 1, RUN))
        stretch = [offset, offset + 1] if offset is not None else None
    return tuple(runs)


class NearPlacer:
    """Places a RAM page that is a disk sector with a few bytes changed.

    sectors is a list of (disk, track, sector, bytes), as find_sectors takes;
    sources maps the key of a derived chunk (disk '@name') to its source
    (disk, track, sector), as coverage.offset_map does. place() takes the 256
    bytes of a page and the start offsets of its 16-byte runs of code-set bytes
    (code_runs). A run is looked up in all sectors at the same offset; runs
    with no place or two places are passed over. At the first run with exactly
    one place the page is compared with that sector: with at most 16 bytes
    different the page is placed there and the differing offsets are returned;
    with more, it is not placed (and later runs are not tried). Results are
    cached by the bytes of the page and its runs.
    """

    def __init__(self, sectors, sources=None):
        self.sectors = sectors
        self.sources = sources or {}
        self.index = None
        self.cache = {}

    def _build(self):
        self.index = collections.defaultdict(list)
        for number, (_disk, _track, _sector, data) in enumerate(self.sectors):
            if len(data) != SECTOR:
                continue
            for offset in range(0, SECTOR, _BLOCK):
                self.index[(offset, data[offset:offset + _BLOCK])].append(number)

    def place(self, page, runs):
        """((disk, track, sector), patched offsets) or None."""
        key = (bytes(page), tuple(runs))
        if key not in self.cache:
            self.cache[key] = self._place(key[0], key[1])
        return self.cache[key]

    def _place(self, page, runs):
        if len(page) != SECTOR:
            return None
        if self.index is None:
            self._build()
        for start in runs:
            run = page[start:start + RUN]
            block = start + (-start) % _BLOCK
            found = set()
            for number in self.index.get((block, page[block:block + _BLOCK]), ()):
                disk, track, sector, data = self.sectors[number]
                if data[start:start + RUN] != run:
                    continue
                place = self.sources.get((disk, track, sector), (disk, track, sector))
                found.add((place, data))
            if len(found) != 1:
                continue
            (place, data), = found
            patched = tuple(i for i in range(SECTOR) if data[i] != page[i])
            return (place, patched) if len(patched) <= MAX_PATCHED else None
        return None


def read_regions(prefix):
    """The four regions of the snapshot named by prefix (prefix.ram and prefix.lc)."""
    ram = kb.read_file_or_none(prefix + '.ram')
    lc = kb.read_file_or_none(prefix + '.lc')
    if ram is None or len(ram) != 0x10000:
        kb.die(f'error: {prefix}.ram is not a 65536-byte snapshot', 2)
    if lc is None or len(lc) != 0x4000:
        kb.die(f'error: {prefix}.lc is not a 16384-byte snapshot', 2)
    return {
        'main': ram[0x0000:0xC000],
        'lc1': lc[0x0000:0x1000],
        'lc2': lc[0x1000:0x2000],
        'hi': lc[0x2000:0x4000],
    }


def disk_sectors(kb_dir, pairs):
    """(disk, track, sector, bytes) for every non-uniform sector of the given images."""
    disk_rows = loadmap.read_disks(kb_dir)
    images = loadmap.read_images(kb_dir, disk_rows, pairs)
    sectors = []
    for disk_id, _file, _nbytes, _sha, _fmt in disk_rows:
        data = images[disk_id]
        for track in range(kb.TRACKS):
            for sector in range(kb.SECTORS_PER_TRACK):
                offset = (track * kb.SECTORS_PER_TRACK + sector) * SECTOR
                chunk = data[offset:offset + SECTOR]
                if chunk != bytes([chunk[0]]) * SECTOR:
                    sectors.append((disk_id, track, sector, chunk))
    return sectors


def parse_params(text):
    """{name: int} from params such as k=1F,L=27 (hex values)."""
    out = {}
    for part in text.split(','):
        name, _, value = part.partition('=')
        out[name] = int(value, 16)
    return out


def xor_even_counter(stream, params):
    """Decode a stream: even offsets XORed with a counter, odd offsets copied.

    The counter k starts at params k, with limit params L. After each even byte k
    grows by one; when k passes L it restarts at 1 and L grows by one.
    """
    k, limit = params['k'], params['L']
    out = bytearray(stream)
    for i in range(0, len(out), 2):
        out[i] ^= k & 0xFF
        k += 1
        if k > limit:
            k = 1
            limit += 1
    return bytes(out)


TRANSFORMS = {'xor-even-counter': xor_even_counter}
TRANSFORM_HEADER = ['transform', 'kind', 'sources', 'ram_lo', 'params', 'evidence']

DerivedChunk = collections.namedtuple('DerivedChunk', 'name index data source')


def derived_sectors(kb_dir, dsk_bytes_by_disk):
    """The decoded streams of DIR/transforms.tsv, cut into 256-byte chunks.

    Returns a list of DerivedChunk(name, index, data, source), in file order. Chunk
    index i comes from the i-th source sector, source = (disk, track, sector), and
    byte o of the chunk is byte o of that sector (the map is the identity within a
    chunk). A kind that is not known exits with status 2. No transforms.tsv: [].
    """
    path = os.path.join(kb_dir, 'transforms.tsv')
    if not os.path.exists(path):
        return []
    header, rows = kb.read_tsv(path)
    if header != TRANSFORM_HEADER:
        kb.die(f'error: {path}: header is not the one in section 3.7', 2)
    chunks = []
    for row in rows:
        name, kind, sources, _ram_lo, params, _evidence = row
        if kind not in TRANSFORMS:
            kb.die(f'error: {path}: unknown transform kind {kind!r}', 2)
        coords = []
        stream = bytearray()
        for item in sources.split(','):
            disk, track, sector = item.split(':')
            track, sector = int(track, 16), int(sector, 16)
            data = dsk_bytes_by_disk[disk]
            offset = (track * kb.SECTORS_PER_TRACK + sector) * SECTOR
            stream += data[offset:offset + SECTOR]
            coords.append((disk, track, sector))
        decoded = TRANSFORMS[kind](bytes(stream), parse_params(params))
        for i, source in enumerate(coords):
            chunks.append(DerivedChunk(name, i, decoded[i * SECTOR:(i + 1) * SECTOR], source))
    return chunks


def cmd_provenance(args):
    regions = read_regions(args.image)
    sectors = disk_sectors(args.kb, args.disks)
    hits = find_sectors(regions, sectors)
    print('\t'.join(['region', 'offset', 'disk', 'track', 'sector', 'kind', 'q', 'dups']))
    for hit in hits:
        print('\t'.join([
            hit.region, f'{hit.offset:04X}', hit.disk, f'{hit.track:02X}',
            f'{hit.sector:02X}', hit.kind, '-' if hit.q is None else str(hit.q),
            str(hit.dups)]))
    return 0


def read_keys(path):
    """[(key, disk, track, sector, offset, length, name)] from a keys file."""
    keys = []
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, start=1):
            line = line.rstrip('\n')
            if not line or line.startswith('#'):
                continue
            parts = line.split('\t')
            parts += ['-'] * (3 - len(parts))
            coord = parts[0].split(':')
            try:
                if len(coord) != 4:
                    raise ValueError(parts[0])
                disk, track, sector, offset = coord[0], int(coord[1], 16), int(coord[2], 16), \
                    int(coord[3], 16)
                if track >= kb.TRACKS or sector >= kb.SECTORS_PER_TRACK or offset >= SECTOR:
                    raise ValueError(parts[0])
            except ValueError:
                kb.die(f'error: {path}:{number}: bad disk coordinate {parts[0]!r}', 2)
            keys.append((parts[0], disk, track, sector, offset, parts[1], parts[2]))
    return keys


def cmd_ram(args):
    from regions import CPU_BASE
    regions = read_regions(args.image)
    disk_rows = loadmap.read_disks(args.kb)
    images = loadmap.read_images(args.kb, disk_rows, args.disks)
    keys = read_keys(args.keys)
    for key in keys:
        if key[1] not in images:
            kb.die(f'error: {args.keys}: disk {key[1]!r} is not in {args.kb}/disks.tsv', 2)
    chunks = derived_sectors(args.kb, images)
    # A sector's bytes can be in RAM as they are, or (when it is a source of a
    # transform) as the decoded chunk, which has the same offsets.
    decoded = {}
    for chunk in chunks:
        decoded.setdefault(chunk.source, []).append(chunk.data)
    out = []
    cache = {}
    for key, disk, track, sector, offset, length, name in keys:
        if (disk, track, sector) not in cache:
            start = (track * kb.SECTORS_PER_TRACK + sector) * SECTOR
            variants = [images[disk][start:start + SECTOR]]
            variants += [d for d in decoded.get((disk, track, sector), []) if d not in variants]
            entries = [(disk, track, sector, data) for data in variants]
            places = set()
            quarters = False
            for hit in find_sectors(regions, entries):
                if hit.kind == 'full':
                    places.add((hit.region, hit.offset))
                else:
                    quarters = True
            cache[(disk, track, sector)] = (sorted(places), quarters)
        places, quarters = cache[(disk, track, sector)]
        if len(places) == 1:
            region, base = places[0]
            out.append([key, f'{CPU_BASE[region] + base + offset:04X}', region, length, name, 'ok'])
        else:
            if places:
                status = f'ambiguous:{len(places)}'
            else:
                status = 'quarter' if quarters else 'none'
            out.append([key, '-', '-', length, name, status])
    print('\t'.join(['key', 'addr', 'region', 'len', 'name', 'status']))
    for row in out:
        print('\t'.join(row))
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Find where disk sectors are in a memory image, by content.')
    parser.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    parser.add_argument('--image', required=True, metavar='PREFIX',
                        help='image prefix: PREFIX.ram and PREFIX.lc (for example WORK/<id>)')
    parser.add_argument('disks', nargs='+', metavar='ID=IMAGE', help='disk id and image path')
    parser.set_defaults(func=cmd_provenance)
    return parser


def build_ram_parser():
    parser = argparse.ArgumentParser(
        prog='provenance.py ram',
        description='Turn disk coordinates into RAM addresses of one image.')
    parser.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    parser.add_argument('--image', required=True, metavar='PREFIX',
                        help='image prefix: PREFIX.ram and PREFIX.lc (for example WORK/<id>)')
    parser.add_argument('--keys', required=True, metavar='FILE',
                        help='disk coordinates, optionally with a tab, a length and a name')
    parser.add_argument('disks', nargs='+', metavar='ID=IMAGE', help='disk id and image path')
    parser.set_defaults(func=cmd_ram)
    return parser


def main():
    if len(sys.argv) > 1 and sys.argv[1] == 'ram':
        args = build_ram_parser().parse_args(sys.argv[2:])
    else:
        args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
