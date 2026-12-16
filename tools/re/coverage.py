#!/usr/bin/env python3
"""Coverage: what is known about the disk bytes of a program, from its memory images.

    coverage.py collect  --kb DIR --work WORK [--rebuild] [--image-strings] DISKID=IMAGE ...
    coverage.py classify --kb DIR [--rebuild]
    coverage.py report   --kb DIR [--list-unclaimed] [--top N]

collect: for each image in images.tsv that has WORK/<id>.acc or a reach file,
projects its access flags and claims onto disk bytes (through the sector hits of
provenance.find_sectors) and merges them into access.tsv and claims.tsv. The
inputs of an image, all optional, are in WORK:
    <id>.acc                    the access flags (images.py build with --access-map)
    <id>[.bN].reach.tsv         reach.py output: obs -> code-obs, static -> code-static
    <id>[.bN].tables.tsv        dispatch.py output: table rows -> table
    <id>[.bN].gaps.tsv          gaps.py output: claimed yes -> code-inferred
    <id>.strings.tsv            datafind.py strings: text (only with --image-strings)
    <id>.data.tsv               datafind.py tables: data-obs
A file with .bN is for the language-card bank N: its CPU addresses at
$D000-$DFFF are that bank's bytes. A file without it has none there.
Access flags also make operand bytes (x) from the opcode size. Rows of
<id>.tables.tsv whose note is ptrtab are not claimed (dispatch.py ptrtab is not
trusted; see notes/code-map.md).

The knowledge base adds claims on disk coordinates, not projected (absent file:
none): strings.tsv rows not refuted give text (tool textfind:<format>; a row whose
evidence ends in +crossdown continues into the next lower sector, stopping at
sector 0), tables.tsv
rows give record over stride*count bytes (tables:<table>), sigs.tsv rows give
sig over length bytes (sigscan:<sig>).

--rebuild: access.tsv and claims.tsv are written from this run's inputs only,
not merged with their old contents.

classify: sets class, confidence and evidence of sectors.tsv rows (see
classify_sector for the rule). --rebuild also sends a tool-owned row with fewer
than 64 claimed bytes back to loaded, if it has a loads.tsv row. report: the
counts per disk, optionally the largest unclaimed ranges.

Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md
(T11). Standard library only.
"""

import argparse
import collections
import bisect
import os
import re
import sys

import dispatch
import kb
import loadmap
import op6502
import provenance
import regions

FLAG_X = 1
FLAG_R = 2
FLAG_W = 4
FLAG_B = 8
FLAG_x = 16
LETTER_BITS = {'X': FLAG_X, 'x': FLAG_x, 'R': FLAG_R, 'B': FLAG_B, 'W': FLAG_W}
BIT_ORDER = (('X', FLAG_X), ('x', FLAG_x), ('R', FLAG_R), ('B', FLAG_B), ('W', FLAG_W))
CODE_KINDS = ('code-obs', 'code-static', 'code-inferred', 'oplist-obs', 'oplist-static')
DATA_KINDS = ('data-obs', 'table', 'record', 'sig')
OBS_KINDS = ('code-obs', 'data-obs', 'oplist-obs')
PROTECTED_CLASSES = ('boot', 'loader', 'rwts')
TOOL_EVIDENCE = ('loads.tsv', 'claims.tsv', 'fill=')
MIN_CLASS_BYTES = 64
CLASS_SHARE = 0.75
MIN_UNCLAIMED = 16
SECTOR = kb.SECTOR_SIZE
OPS = op6502.OPS
NOTE_KEYWORDS = ('rts-table', 'ptrtab')
KB_SOURCES = ('strings.tsv', 'tables.tsv', 'sigs.tsv')


def letters_of(bits):
    return ''.join(letter for letter, bit in BIT_ORDER if bits & bit)


def bits_of(letters):
    bits = 0
    for letter in letters:
        if letter not in LETTER_BITS:
            kb.die(f'error: unknown flag letter {letter!r}', 2)
        bits |= LETTER_BITS[letter]
    return bits


def note_keyword(note):
    for word in NOTE_KEYWORDS:
        if word in note:
            return word
    return ''


def rows_as_dicts(path):
    """The rows of a TSV as dicts keyed by its header; [] if the file does not exist."""
    if not os.path.exists(path):
        return []
    header, rows = kb.read_tsv(path)
    return [dict(zip(header, row)) for row in rows if len(row) == len(header)]


def image_sources(work, image_id, image_strings):
    """(path, name, bank) for each TSV of an image; bank is None for untagged files."""
    found = []
    names = ('reach', 'tables', 'gaps', 'data') + (('strings',) if image_strings else ())
    for name in names:
        for bank in (None, 1, 2):
            tag = f'b{bank}.' if bank else ''
            path = os.path.join(work, f'{image_id}.{tag}{name}.tsv')
            if os.path.exists(path):
                found.append((path, name, bank))
    return found


def cpu_region(addr, bank):
    if bank is None and 0xD000 <= addr < 0xE000:
        return None
    return regions.from_cpu(addr, bank)


def image_claims(sources, flags=None):
    """{(region, offset): set of (kind, tool, note)} from the TSVs of one image.

    flags is image_flags of the image: an oplist row (a list after a BRK, from
    reach.py --oplists) is oplist-obs if the BRK byte has an X flag, else oplist-static.
    """
    claims = collections.defaultdict(set)

    def add_cpu(start, end, bank, label):
        for addr in range(start, end + 1):
            mapped = cpu_region(addr, bank)
            if mapped is not None:
                claims[mapped].add(label)

    for path, name, bank in sources:
        for row in rows_as_dicts(path):
            if name == 'reach' and row['kind'] in ('obs', 'static'):
                kind = 'code-obs' if row['kind'] == 'obs' else 'code-static'
                tool = 'access' if row['kind'] == 'obs' else 'reach'
                add_cpu(int(row['start'], 16), int(row['end'], 16), bank, (kind, tool, ''))
            elif name == 'reach' and row['kind'] == 'oplist':
                start = int(row['start'], 16)
                brk = cpu_region(start - 1, bank)
                observed = (brk is not None and flags is not None
                            and bool(flags[brk[0]][brk[1]] & FLAG_X))
                kind, tool = ('oplist-obs', 'access') if observed else ('oplist-static', 'reach')
                add_cpu(start, int(row['end'], 16), bank, (kind, tool, ''))
            elif name == 'tables' and row['kind'] == 'table':
                if note_keyword(row['note']) == 'ptrtab':
                    continue
                add_cpu(int(row['start'], 16), int(row['end'], 16), bank,
                        ('table', 'dispatch', note_keyword(row['note'])))
            elif name == 'gaps' and row['claimed'] == 'yes':
                add_cpu(int(row['start'], 16), int(row['end'], 16), bank,
                        ('code-inferred', 'gaps', ''))
            elif name == 'strings':
                for offset in range(int(row['start'], 16), int(row['end'], 16) + 1):
                    claims[(row['region'], offset)].add(('text', 'datafind', ''))
            elif name == 'data' and row['kind'] == 'data-obs':
                for offset in range(int(row['start'], 16), int(row['end'], 16) + 1):
                    claims[(row['region'], offset)].add(('data-obs', 'datafind', ''))
    return claims


def image_flags(regions_data, acc):
    """{region: bytearray of flags}: the access flags, plus x on the operand bytes of each X."""
    flags = {}
    for name in regions.REGION_ORDER:
        f = bytearray(regions.flags_of(acc, name))
        data = regions_data[name]
        for offset in range(len(f)):
            if f[offset] & FLAG_X:
                size = OPS[data[offset]].size
                for k in range(1, size):
                    if offset + k < len(f):
                        f[offset + k] |= FLAG_x
        flags[name] = f
    return flags


def offset_map(hits, sources=None):
    """{(region, offset): [(disk, track, sector, sector offset), ...]} for every hit.

    sources maps the (disk, track, sector) of a derived chunk (disk '@name') to the
    real source sector; a hit on such a chunk is a transformed hit.
    """
    mapping = collections.defaultdict(list)
    for hit in hits:
        if sources and (hit.disk, hit.track, hit.sector) in sources:
            hit = hit._replace(
                disk=sources[(hit.disk, hit.track, hit.sector)][0],
                track=sources[(hit.disk, hit.track, hit.sector)][1],
                sector=sources[(hit.disk, hit.track, hit.sector)][2])
        if hit.kind == 'full':
            span = range(SECTOR)
        else:
            span = range(64 * hit.q, 64 * hit.q + 64)
        for o in span:
            mapping[(hit.region, hit.offset + o)].append((hit.disk, hit.track, hit.sector, o))
    return mapping


_NONZERO_RUN = re.compile(rb'[^\x00]+')


def needed_offsets(flags, claims):
    """{region: sorted offsets}: the bytes with a nonzero flag and the claimed places."""
    wanted = {}
    for name, f in flags.items():
        wanted[name] = set()
        for run in _NONZERO_RUN.finditer(f):
            wanted[name].update(range(run.start(), run.end()))
    for name, offset in claims:
        wanted.setdefault(name, set()).add(offset)
    return {name: sorted(offsets) for name, offsets in wanted.items()}


def offset_map_for(hits, needed, sources=None):
    """(mapping, transformed_places): offset_map and the places of derived hits,
    both restricted to the offsets in needed ({region: sorted offsets})."""
    mapping = collections.defaultdict(list)
    transformed_places = set()
    for hit in hits:
        derived = bool(sources) and (hit.disk, hit.track, hit.sector) in sources
        if derived:
            disk, track, sector = sources[(hit.disk, hit.track, hit.sector)]
            hit = hit._replace(disk=disk, track=track, sector=sector)
        lo_o, hi_o = (0, SECTOR) if hit.kind == 'full' else (64 * hit.q, 64 * hit.q + 64)
        offsets = needed.get(hit.region, ())
        lo = bisect.bisect_left(offsets, hit.offset + lo_o)
        hi = bisect.bisect_left(offsets, hit.offset + hi_o)
        for offset in offsets[lo:hi]:
            mapping[(hit.region, offset)].append(
                (hit.disk, hit.track, hit.sector, offset - hit.offset))
            if derived:
                transformed_places.add((hit.region, offset))
    return mapping, transformed_places


def read_access_state(path):
    """{(disk, track, sector, offset): [bits, n]} from an existing access.tsv."""
    state = {}
    for row in kb.read_table_or_empty(path, kb.ACCESS_HEADER):
        disk, track, sector, start, end, letters, evidence = row
        n = int(evidence.split(':', 1)[1])
        bits = bits_of(letters)
        for o in range(int(start, 16), int(end, 16) + 1):
            state[(disk, int(track, 16), int(sector, 16), o)] = [bits, n]
    return state


def split_evidence(evidence):
    """(tool, note, n) of a claims.tsv evidence. n is None for an evidence without a count.

    P2 evidence is tool:n, optionally followed by a space and a note. Knowledge-base
    claims have no count: their evidence is the whole string (textfind:hi), kept as
    the tool.
    """
    head, _, note = evidence.partition(' ')
    tool, _, n = head.rpartition(':')
    if n.isdigit():
        return tool, note, int(n)
    return evidence, '', None


def read_claims_state(path):
    """{(disk, track, sector, offset, kind, tool, note): n} from an existing claims.tsv."""
    state = {}
    for row in kb.read_table_or_empty(path, kb.CLAIMS_HEADER):
        disk, track, sector, start, end, kind, evidence = row
        tool, note, n = split_evidence(evidence)
        for o in range(int(start, 16), int(end, 16) + 1):
            state[(disk, int(track, 16), int(sector, 16), o, kind, tool, note)] = n
    return state


def sector_order(disk_order):
    for disk in disk_order:
        for track in range(kb.TRACKS):
            for sector in range(kb.SECTORS_PER_TRACK):
                yield disk, track, sector


def access_rows(state, disk_order):
    rows = []
    for disk, track, sector in sector_order(disk_order):
        cur = None
        start = 0
        for o in range(SECTOR + 1):
            value = None
            if o < SECTOR and (disk, track, sector, o) in state:
                bits, n = state[(disk, track, sector, o)]
                if bits:
                    value = (letters_of(bits), n)
            if value != cur:
                if cur is not None:
                    rows.append([disk, f'{track:02X}', f'{sector:02X}', f'{start:02X}',
                                 f'{o - 1:02X}', cur[0], f'P2:{cur[1]}'])
                cur = value
                start = o
    return rows


def claims_rows(state, disk_order):
    """TSV rows of the claims: one per run of consecutive bytes with the same kind, tool, note and n."""
    order = {disk: i for i, disk in enumerate(disk_order)}
    labelled = collections.defaultdict(dict)
    for (disk, track, sector, o, kind, tool, note), n in state.items():
        labelled[(disk, track, sector, kind, tool, note)][o] = n
    runs = []
    for (disk, track, sector, kind, tool, note), offsets in labelled.items():
        start = prev = n_run = None
        for o in sorted(offsets):
            n = offsets[o]
            if prev is not None and o == prev + 1 and n == n_run:
                prev = o
                continue
            if start is not None:
                runs.append((order[disk], disk, track, sector, start, prev, kind, tool, note, n_run))
            start, prev, n_run = o, o, n
        if start is not None:
            runs.append((order[disk], disk, track, sector, start, prev, kind, tool, note, n_run))
    runs.sort(key=lambda r: (r[0], r[2], r[3], r[4], r[6]))
    out = []
    for _i, disk, track, sector, start, end, kind, tool, note, n in runs:
        evidence = (tool if n is None else f'{tool}:{n}') + (f' {note}' if note else '')
        out.append([disk, f'{track:02X}', f'{sector:02X}', f'{start:02X}', f'{end:02X}',
                    kind, evidence])
    return out


def kb_claim_keys(kb_dir):
    """{(disk, track, sector, offset, kind, tool, note): None} from strings, tables and sigs.

    Positions are linear over a disk (track, then sector, then offset). A string stops
    at the end of its track; a record or sig claim runs on to the end of the disk.
    """
    track_bytes = kb.SECTORS_PER_TRACK * SECTOR
    disk_bytes = kb.TRACKS * track_bytes
    keys = {}

    def add(disk, track, sector, offset, length, limit, kind, tool):
        start = (int(track, 16) * kb.SECTORS_PER_TRACK + int(sector, 16)) * SECTOR + int(offset, 16)
        for index in range(start, min(start + length, limit)):
            t, rest = divmod(index, track_bytes)
            s_, o = divmod(rest, SECTOR)
            keys[(disk, t, s_, o, kind, tool, '')] = None

    for row in rows_as_dicts(os.path.join(kb_dir, 'strings.tsv')):
        if row['confidence'] == 'refuted':
            continue
        if row['evidence'].endswith('+crossdown'):
            # Continues into the next lower logical sector of the track; stops at sector 0.
            sector, offset = int(row['sector'], 16), int(row['offset'], 16)
            for k in range(int(row['length'])):
                sec, o = sector - (offset + k) // SECTOR, (offset + k) % SECTOR
                if sec < 0:
                    break
                keys[(row['disk'], int(row['track'], 16), sec, o, 'text',
                      f"textfind:{row['format']}", '')] = None
            continue
        track_end = (int(row['track'], 16) + 1) * track_bytes
        add(row['disk'], row['track'], row['sector'], row['offset'], int(row['length']),
            track_end, 'text', f"textfind:{row['format']}")
    for row in rows_as_dicts(os.path.join(kb_dir, 'tables.tsv')):
        add(row['disk'], row['track'], row['sector'], row['offset'],
            int(row['stride']) * int(row['count']), disk_bytes, 'record', f"tables:{row['table']}")
    for row in rows_as_dicts(os.path.join(kb_dir, 'sigs.tsv')):
        add(row['disk'], row['track'], row['sector'], row['offset'], int(row['length']),
            disk_bytes, 'sig', f"sigscan:{row['sig']}")
    return keys


_CONTEXT = None


def _worker_init(context):
    global _CONTEXT
    _CONTEXT = context


def _worker_project(image_id):
    return project_image(image_id, *_CONTEXT)


def project_image(image_id, work, image_strings, sectors, derived_source):
    """Project one image: None if it has no files, else
    (flags {key: bits}, claims {key: set of labels}, transformed, projected, unprojected)."""
    prefix = os.path.join(work, image_id)
    sources = image_sources(work, image_id, image_strings)
    if not os.path.exists(prefix + '.acc') and not sources:
        return None
    regions_data, acc = regions.read_image(prefix)
    flags = image_flags(regions_data, acc)
    claims = image_claims(sources, flags)
    hits = provenance.find_sectors(regions_data, sectors)
    mapping, transformed_places = offset_map_for(
        hits, needed_offsets(flags, claims), derived_source)
    transformed = projected = unprojected = 0
    out_flags = {}
    out_claims = {}
    for name in regions.REGION_ORDER:
        for offset, bits in enumerate(flags[name]):
            if not bits:
                continue
            transformed += (name, offset) in transformed_places
            for key in mapping.get((name, offset), ()):
                out_flags[key] = out_flags.get(key, 0) | bits
    for place, labels in claims.items():
        targets = mapping.get(place)
        if not targets:
            unprojected += 1
            continue
        projected += 1
        transformed += place in transformed_places
        for key in targets:
            out_claims.setdefault(key, set()).update(labels)
    return out_flags, out_claims, transformed, projected, unprojected


def cmd_collect(args):
    disk_rows = loadmap.read_disks(args.kb)
    disk_order = [row[0] for row in disk_rows]
    image_rows = kb.read_table_or_empty(os.path.join(args.kb, 'images.tsv'), kb.IMAGES_HEADER)
    sectors = provenance.disk_sectors(args.kb, args.disks)
    images_by_disk = loadmap.read_images(args.kb, disk_rows, args.disks)
    derived = provenance.derived_sectors(args.kb, images_by_disk)
    derived_source = {}
    for chunk in derived:
        if chunk.data == bytes([chunk.data[0]]) * SECTOR:
            continue
        key = ('@' + chunk.name, chunk.index, 0)
        derived_source[key] = chunk.source
        sectors.append(key + (chunk.data,))

    context = (args.work, args.image_strings, sectors, derived_source)
    wanted = [row[0] for row in image_rows]
    transformed = 0
    proj_flags = {}
    proj_claims = collections.defaultdict(lambda: collections.defaultdict(int))
    images_used = projected = unprojected = 0
    jobs = max(1, getattr(args, 'jobs', 1))
    if jobs > 1 and wanted:
        import multiprocessing
        pool = multiprocessing.Pool(min(jobs, len(wanted)), _worker_init, (context,))
        results = pool.imap(_worker_project, wanted, chunksize=8)
    else:
        pool = None
        results = (project_image(image_id, *context) for image_id in wanted)
    try:
        for image_id, result in zip(wanted, results):
            if result is None:
                continue
            image_flags_map, image_claims_map, n_transformed, n_projected, n_unprojected = result
            images_used += 1
            transformed += n_transformed
            projected += n_projected
            unprojected += n_unprojected
            for key, bits in image_flags_map.items():
                entry = proj_flags.setdefault(key, [0, 0])
                entry[0] |= bits
                entry[1] += 1
            for key, labels in image_claims_map.items():
                for label in labels:
                    proj_claims[key][label] += 1
    finally:
        if pool is not None:
            pool.close()
            pool.join()

    access_path = os.path.join(args.kb, 'access.tsv')
    state = {} if args.rebuild else read_access_state(access_path)
    for key, (bits, images) in proj_flags.items():
        old_bits, old_n = state.get(key, [0, 0])
        state[key] = [old_bits | bits, max(old_n, images)]
    kb.write_tsv(access_path, kb.ACCESS_HEADER, access_rows(state, disk_order))

    claims_path = os.path.join(args.kb, 'claims.tsv')
    claim_state = {} if args.rebuild else read_claims_state(claims_path)
    for (disk, track, sector, offset), labels in proj_claims.items():
        for (kind, tool, note), images in labels.items():
            key = (disk, track, sector, offset, kind, tool, note)
            old = claim_state.get(key)
            claim_state[key] = images if old is None else max(old, images)
    claim_state.update(kb_claim_keys(args.kb))
    kb.write_tsv(claims_path, kb.CLAIMS_HEADER, claims_rows(claim_state, disk_order))

    print(f'collect: {images_used} images, {projected} projected bytes, '
          f'{unprojected} unprojected claimed bytes, {transformed} transformed bytes')
    return 0


# ---- classify ---------------------------------------------------------------

def read_sectors(kb_dir):
    path = os.path.join(kb_dir, 'sectors.tsv')
    if not os.path.exists(path):
        kb.die(f'error: {path}: missing', 2)
    header, rows = kb.read_tsv(path)
    if header != kb.SECTORS_HEADER:
        kb.die(f'error: {path}: header is not the one in section 3.1', 2)
    return rows


def read_loaded(kb_dir):
    """The (disk, track, sector) of every sector with a loads.tsv row."""
    loaded = set()
    for row in rows_as_dicts(os.path.join(kb_dir, 'loads.tsv')):
        loaded.add((row['disk'], int(row['track'], 16), int(row['sector'], 16)))
    return loaded


def claim_kinds_by_sector(kb_dir):
    """{(disk, track, sector): {offset: set of kinds}} from claims.tsv."""
    kinds = collections.defaultdict(lambda: collections.defaultdict(set))
    for row in kb.read_table_or_empty(os.path.join(kb_dir, 'claims.tsv'), kb.CLAIMS_HEADER):
        disk, track, sector, start, end, kind, _evidence = row
        key = (disk, int(track, 16), int(sector, 16))
        for o in range(int(start, 16), int(end, 16) + 1):
            kinds[key][o].add(kind)
    return kinds


def byte_class(kinds):
    if kinds & set(CODE_KINDS):
        return 'code'
    if 'text' in kinds:
        return 'text'
    if kinds & set(DATA_KINDS):
        return 'data'
    return None


def classify_sector(by_offset):
    """(class, confidence, evidence) for a sector with claims, or None if it has fewer than 64.

    Each claimed byte counts once with the priority code > text > data. The class is
    the kind with at least 75% of the claimed bytes, else mixed. Confidence is
    observed if at least 75% of the bytes of that kind (all claimed bytes, for
    mixed) are code-obs or data-obs, else inferred.
    """
    counts = collections.Counter()
    obs = collections.Counter()
    for kinds in by_offset.values():
        klass = byte_class(kinds)
        if klass is None:
            continue
        counts[klass] += 1
        if kinds & set(OBS_KINDS):
            obs[klass] += 1
    claimed = sum(counts.values())
    if claimed < MIN_CLASS_BYTES:
        return None
    winner = None
    for klass in ('code', 'data', 'text'):
        if counts[klass] >= CLASS_SHARE * claimed:
            winner = klass
    if winner is None:
        observed = sum(obs.values())
        mixed_conf = 'observed' if observed >= CLASS_SHARE * claimed else 'inferred'
        return 'mixed', mixed_conf, 'claims.tsv'
    observed = obs[winner]
    conf = 'observed' if observed >= CLASS_SHARE * counts[winner] else 'inferred'
    return winner, conf, 'claims.tsv'


def cmd_classify(args):
    path = os.path.join(args.kb, 'sectors.tsv')
    rows = read_sectors(args.kb)
    loaded = read_loaded(args.kb)
    kinds = claim_kinds_by_sector(args.kb)
    changed = 0
    for row in rows:
        disk, track, sector = row[0], int(row[1], 16), int(row[2], 16)
        fill, klass, evidence = row[6], row[7], row[10]
        if klass in PROTECTED_CLASSES:
            continue
        if not (klass == 'unread' or evidence.startswith(TOOL_EVIDENCE)):
            continue
        if (disk, track, sector) in loaded and fill != '-':
            new = ('empty', 'observed', f'fill={fill}')
        else:
            result = classify_sector(kinds.get((disk, track, sector), {}))
            if result is None:
                if not (args.rebuild and (disk, track, sector) in loaded):
                    continue
                new = ('loaded', 'observed', 'loads.tsv')
            else:
                new = result
        if (klass, row[9], evidence) != new:
            row[7], row[9], row[10] = new
            changed += 1
    kb.write_tsv(path, kb.SECTORS_HEADER, rows)
    print(f'classify: {changed} sectors changed')
    return 0


# ---- report -----------------------------------------------------------------

def read_sector_rows(kb_dir):
    """The read, non-uniform sectors: (disk, track, sector) keys, in sectors.tsv order."""
    loaded = read_loaded(kb_dir)
    out = []
    for row in read_sectors(kb_dir):
        disk, track, sector = row[0], int(row[1], 16), int(row[2], 16)
        if (disk, track, sector) in loaded and row[6] == '-':
            out.append((disk, track, sector))
    return out


def cmd_report(args):
    disk_rows = loadmap.read_disks(args.kb)
    kinds = claim_kinds_by_sector(args.kb)
    keys = read_sector_rows(args.kb)
    for disk_row in disk_rows:
        disk = disk_row[0]
        sectors = [key for key in keys if key[0] == disk]
        counts = collections.Counter()
        for key in sectors:
            for kinds_here in kinds.get(key, {}).values():
                klass = byte_class(kinds_here)
                if klass:
                    counts[klass] += 1
                if klass == 'data':
                    counts['record'] += 'record' in kinds_here
                    counts['sig'] += 'sig' in kinds_here
                if klass == 'code':
                    counts['oplist'] += bool(kinds_here & {'oplist-obs', 'oplist-static'})
        claimed = counts['code'] + counts['data'] + counts['text']
        total = SECTOR * len(sectors)
        print(f'{disk}: read_nonuniform={total} claimed={claimed} code={counts["code"]} '
              f'oplist={counts["oplist"]} '
              f'data={counts["data"]} text={counts["text"]} record={counts["record"]} '
              f'sig={counts["sig"]} unclaimed={total - claimed}')
    if args.list_unclaimed:
        ranges = []
        for disk, track, sector in keys:
            by_offset = kinds.get((disk, track, sector), {})
            start = None
            for o in range(SECTOR + 1):
                free = o < SECTOR and not by_offset.get(o)
                if free and start is None:
                    start = o
                elif not free and start is not None:
                    if o - start >= MIN_UNCLAIMED:
                        ranges.append((disk, track, sector, start, o - 1))
                    start = None
        ranges.sort(key=lambda r: (-(r[4] - r[3]), r[0], r[1], r[2], r[3]))
        print('disk\ttrack\tsector\tstart\tend')
        for disk, track, sector, start, end in ranges[:args.top]:
            print(f'{disk}\t{track:02X}\t{sector:02X}\t{start:02X}\t{end:02X}')
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Project image knowledge onto disk bytes; classify sectors; report.')
    sub = parser.add_subparsers(dest='command', required=True)
    p_col = sub.add_parser('collect', help='project flags and claims onto disk bytes')
    p_col.add_argument('--kb', required=True, metavar='DIR')
    p_col.add_argument('--work', required=True, metavar='WORK', help='work directory')
    p_col.add_argument('--rebuild', action='store_true',
                       help='write access.tsv and claims.tsv from this run only')
    p_col.add_argument('--image-strings', action='store_true',
                       help='also claim WORK/<id>.strings.tsv (datafind strings)')
    p_col.add_argument('-j', '--jobs', type=int, default=1, metavar='N',
                       help='project images in N processes (default 1); same output')
    p_col.add_argument('disks', nargs='+', metavar='ID=IMAGE')
    p_col.set_defaults(func=cmd_collect)
    p_cls = sub.add_parser('classify', help='set the class of sectors from their claims')
    p_cls.add_argument('--kb', required=True, metavar='DIR')
    p_cls.add_argument('--rebuild', action='store_true',
                       help='a tool-owned sector with under 64 claimed bytes goes back to loaded')
    p_cls.set_defaults(func=cmd_classify)
    p_rep = sub.add_parser('report', help='counts per disk; the unclaimed ranges')
    p_rep.add_argument('--kb', required=True, metavar='DIR')
    p_rep.add_argument('--list-unclaimed', action='store_true')
    p_rep.add_argument('--top', type=int, default=40, help='ranges to list (default 40)')
    p_rep.set_defaults(func=cmd_report)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
