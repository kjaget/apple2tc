#!/usr/bin/env python3
"""Routines and the call graph of a program, from its memory images.

    routines.py scan --image PREFIX [--oplists OPS.tsv] [--dispatch FILE]
                     [--entries FILE] [--static]
    routines.py collect --work DIR --kb KB [--images FILE] [--static-images FILE]
                        [--oplists OPS.tsv] [--dispatch FILE] [--entries FILE]
                        [-j N] ID=IMAGE...

An image is PREFIX.ram, .lc and .acc (images.py build writes them; read as
zpuse.py and reach.py read them). The code set of an image is its opcodes with
the X flag (legal ones). With --static (collect: the images of --static-images),
also the instructions that reach.py's tracer claims from the X flags and the
entries: a routine that never ran, but is called from code that did.

Entries, each with a kind: jsr (target of a JSR of the code set), dispatch (an
address of the --dispatch file, columns op addr bank check evidence, whose first
4 bytes equal check and that is in the code set), vector (the words at $FFFA,
$FFFC and $FFFE, if in the code set), given (--entries: one ADDR[:BANK] per line,
# starts a comment), then orphan: while an opcode of the code set is in no body,
the lowest becomes an entry. In $D000-$DFFF an address is in bank 1 or 2; a JSR
target there is in each bank whose opcode is in the code set (none: the caller's
bank if it is in $D000-$DFFF, else 2). Inside a routine the bank is the
instruction's.

The body of an entry floods the code set by fall-through, both branch arms and
JMP abs. A transfer to another entry ends the path with a jmp edge. JSR gives a
jsr edge and goes on after it. RTS, RTI, JMP (ind) and BRK end the path. With
--oplists (an ops.tsv: op, len_min, optional class), a BRK followed by a list
that oplist.walk decodes (end FF) gives a list edge, an op:XX edge for each op,
an opr edge to the dispatch entry of the op (when --dispatch resolves it in this
image), and the path goes on after the FF.

Own tags of a routine come from its body: the iosites kind of each absolute
operand in $C000-$C0FF, hgr (a write to $2000-$5FFF), txt (a write to
$0400-$07FF), ind (a store through (zp),Y or (zp,X)) and op:CLASS for each op of
its lists. Memory edges: r, w, rw to the base address of each absolute or
zero-page operand outside $C000-$CFFF, io to C0XX, ind to zp:XX.

scan prints, with no header, the R rows then the E rows, each sorted:

  R ram bank seen entry bytes hash own        (seen: obs or static)
  E ram bank kind to

bank is 1, 2 or -; to is ADDR:BANK for a routine or a list, op:XX, an address.
bytes counts the instruction bytes of the body; hash is the first 8 hex digits
of the SHA-256 of those bytes in address order.

collect scans every image of --images (default: every .acc in DIR), in -j
workers, maps each RAM address to a disk coordinate as coverage.py collect does
(sector hits and the derived chunks of transforms.tsv; an address that maps to
more than one place has none) and writes KB/routines.tsv and KB/calls.tsv. A
routine's key is the coordinate of its entry byte, found by a full or quarter hit
or else by near placement (below), else ram:ADDR:BANK:HASH. A page of an image
region with no hit on its entry byte that is a disk sector with at most 16 bytes
changed at run time is placed by provenance.NearPlacer, from the first 16-byte run
of code-set bytes that occurs in one sector only. The key of a list is the
key of the oplists.tsv row (if KB has one) with the list's address and the
same ops (its coordinate, or ram:RAM for a RAM-only row), else its near-placed coordinate, else ram:ADDR[:BANK]. The
tags of a routine are its own tags plus those of every routine reachable over
jsr, jmp and opr edges. The hand columns (subsys, confidence, evidence, comment)
of an existing row are kept; a row with hand content whose key is no longer
produced is kept and counted as stale on stderr. A second run with the same
inputs changes nothing; the output does not depend on -j.

collect merges the code set over images, in two passes. An image's X flags cover
only the code that ran in its window, so a routine already running when the window
began shows only its tail (an orphan entry) and other images show other pieces of
the same code. Pass 1: each page of each region (main, lc1, lc2, hi) holding X flags
(legal opcodes) gets an identity: its disk placement (full or quarter map, else
near placement, as the keys use) or else the SHA-256 of its 256 bytes. The union of
the flags over all images with one identity is kept (a 256-bit set each). Pass 2:
each image is scanned with its own flags plus the union of each of its pages'
identities, where the union's opcode is a legal opcode in this image's bytes. scan
(one image) is not changed. After the merge a routine row with 0 bytes whose ram
and bank also have a row with bytes (exactly one) is dropped, and its edges go to
that row.

Standard library only; uses reach (view and tracer), iosites (kinds), oplist
(lists), op6502, coverage and provenance (disk coordinates), zpuse, loadmap, kb.
"""

import array
import argparse
import collections
import hashlib
import pickle
import os
import sys
import zlib

import coverage
import iosites
import kb
import loadmap
import op6502
import oplist
import provenance
import reach
import regions
import zpuse

D_START, D_END = 0xD000, 0xE000
IO_START, IO_END = 0xC000, 0xD000
ABS_MODES = ('abs', 'abx', 'aby')
ZP_MODES = ('zp', 'zpx', 'zpy')
POINTER_MODES = ('izy', 'izx')
STORES = ('STA', 'STX', 'STY')
EDGE_ORDER = ('jsr', 'jmp', 'opr', 'op', 'list', 'r', 'w', 'rw', 'io', 'ind')
NODE_KINDS = ('jsr', 'jmp', 'opr', 'list')
CLOSURE_KINDS = ('jsr', 'jmp', 'opr')
ENTRY_KINDS = ('jsr', 'dispatch', 'vector', 'given', 'orphan')
ROUTINES_HEADER = ['key', 'ram', 'bank', 'seen', 'entry', 'bytes', 'variants', 'images',
                   'image', 'own', 'tags', 'subsys', 'confidence', 'evidence', 'comment']
HAND_COLUMNS = ('subsys', 'confidence', 'evidence', 'comment')
CALLS_HEADER = ['from', 'kind', 'to', 'images']
DISPATCH_HEADER = ['op', 'addr', 'bank', 'check', 'evidence']
VECTORS = (0xFFFA, 0xFFFC, 0xFFFE)


# ---- images and the code set -------------------------------------------------

def bank_of(addr, bank):
    """The bank of a node: 1 or 2 in $D000-$DFFF, else 0."""
    return bank if D_START <= addr < D_END and bank in (1, 2) else 0


def fmt_node(node):
    addr, bank = node
    return f'{addr:04X}:{bank or "-"}'


def fmt_bank(bank):
    return str(bank) if bank else '-'


def read_views(prefix):
    """{1: View, 2: View} of one image (reach.View, one per language-card bank)."""
    return {1: reach.read_image(prefix, 1), 2: reach.read_image(prefix, 2)}


def view_for(views, bank):
    return views[1] if bank == 1 else views[2]


def legal_at(view, addr):
    """True if a legal instruction lies wholly inside the view at addr."""
    if not view.can_read(addr):
        return False
    op = op6502.OPS[view.mem[addr]]
    return op.legal and addr + op.size - 1 <= 0xFFFF and all(
        view.can_read(addr + k) for k in range(op.size))


def parse_addr_bank(text, what):
    """(addr, bank or None) from ADDR[:BANK]."""
    parts = text.split(':')
    try:
        addr = int(parts[0], 16)
        bank = int(parts[1]) if len(parts) > 1 else None
    except ValueError:
        kb.die(f'error: {what}: expected ADDR[:BANK], got {text!r}', 2)
    if len(parts) > 2 or not 0 <= addr <= 0xFFFF or bank not in (None, 1, 2):
        kb.die(f'error: {what}: expected ADDR[:BANK], got {text!r}', 2)
    return addr, bank


def read_entries(path):
    """[(addr, bank or None)] from a file of ADDR[:BANK] lines."""
    found = []
    with open(path, encoding='utf-8') as f:
        for number, line in enumerate(f, start=1):
            text = line.split('#', 1)[0].strip()
            if text:
                found.append(parse_addr_bank(text, f'{path}:{number}'))
    return found


def read_dispatch(path):
    """[(op, addr, bank or None, check bytes)] from a dispatch.tsv."""
    header, rows = kb.read_tsv(path)
    for name in DISPATCH_HEADER:
        if name not in header:
            kb.die(f'error: {path} has no {name} column', 2)
    col = {name: header.index(name) for name in DISPATCH_HEADER}
    found = []
    for row in rows:
        if len(row) < len(header):
            kb.die(f'error: short row in {path}: {row!r}', 2)
        try:
            op = int(row[col['op']], 16)
            addr = int(row[col['addr']], 16)
            check = bytes.fromhex(row[col['check']])
        except ValueError:
            kb.die(f'error: bad op, addr or check in {path}: {row!r}', 2)
        bank = None if row[col['bank']] == '-' else int(row[col['bank']])
        found.append((op, addr, bank, check))
    return found


def read_class_map(path):
    header, _rows = kb.read_tsv(path)
    return oplist.read_classes(path) if 'class' in header else {}


class Options:
    """What scan needs besides the image (picklable, shared by the workers)."""

    def __init__(self, oplists=None, dispatch=None, entries=None):
        self.lens = oplist.read_ops(oplists) if oplists else None
        self.classes = read_class_map(oplists) if oplists else {}
        self.dispatch = read_dispatch(dispatch) if dispatch else []
        self.entries = read_entries(entries) if entries else []


def trace_static(view, seeds, opts):
    """Instruction starts claimed (obs or static) by reach's tracer, with the known flags."""
    oplists = (opts.lens, 0xFF) if opts.lens else None
    first = reach.Tracer(view, set(), {}, oplists=oplists)
    first.run(seeds)
    fresh = set(seeds) | first.targets
    second = reach.Tracer(view, set(), {}, fresh_at=fresh, oplists=oplists)
    second.run(seeds)
    return {pc for pc in second.visited
            if second.claims.get(pc) in reach.CLAIM_KINDS and legal_at(view, pc)}


def conflict_pages(view):
    """Pages (addr >> 8) of the view with an X-flagged opcode whose operand bytes hold
    another X flag: the flags do not fit the bytes (a page overwritten after it ran)."""
    flagged = set(view.x_seeds())
    pages = set()
    for addr in flagged:
        if view.can_read(addr) and any(addr + k in flagged
                                       for k in range(1, op6502.OPS[view.mem[addr]].size)):
            pages.add(addr >> 8)
    return pages


def strip_conflicts(views):
    """Clear the X flags of the conflicting pages of each view; the number of pages
    ((page, bank) with the bank only inside $D000-$DFFF)."""
    found = set()
    for bank, view in views.items():
        pages = conflict_pages(view)
        for page in pages:
            found.add((page, bank_of(page << 8, bank)))
        if pages and view.acc is not None:
            view.acc = bytearray(view.acc)
            for addr in range(0x10000):
                if addr >> 8 in pages and view.index(addr) is not None:
                    view.acc[view.index(addr)] &= ~reach.FLAG_X
    return len(found)


def build_code_set(views, opts, static, extra=None):
    """{(addr, bank): 'obs' or 'static'} for the legal opcodes of the code set.

    extra ({bank: addresses}) are X flags merged from other images (collect); they
    count only where the opcode is legal in this image's bytes."""
    code = {}
    for bank in (1, 2):
        view = views[bank]
        seeds = sorted(set(view.x_seeds()) | set((extra or {}).get(bank, ())))
        for addr in seeds:
            if legal_at(view, addr):
                code[(addr, bank_of(addr, bank))] = 'obs'
        if not static:
            continue
        seeds = set(seeds)
        for addr, given_bank in opts.entries:
            if given_bank in (None, bank) and view.can_read(addr):
                seeds.add(addr)
        for pc in trace_static(view, sorted(seeds), opts):
            code.setdefault((pc, bank_of(pc, bank)), 'static')
    return code


def resolve(code, target, caller_bank):
    """The nodes a JSR (or an outside JMP) to target means; None for the I/O page."""
    if IO_START <= target < D_START:
        return []
    if not D_START <= target < D_END:
        return [(target, 0)]
    banks = [b for b in (1, 2) if (target, b) in code]
    if banks:
        return [(target, b) for b in banks]
    return [(target, caller_bank if caller_bank in (1, 2) else 2)]


def local(code, target, bank):
    """The node of a branch, fall-through or JMP target, in the bank of the instruction."""
    if IO_START <= target < D_START or target > 0xFFFF:
        return None
    if D_START <= target < D_END:
        if bank:
            return (target, bank)
        return resolve(code, target, 0)[0]
    return (target, 0)


# ---- entries and bodies -------------------------------------------------------

class Routine:
    def __init__(self, node):
        self.node = node
        self.kinds = set()
        self.seen = 'static'
        self.pcs = set()
        self.covered = set()
        self.nbytes = 0
        self.hash = ''
        self.own = set()
        self.edges = set()      # (kind, to); to is a node for NODE_KINDS, else text
        self.lists = {}         # list node -> its ops as 'XX,XX,...'
        self.starts = set()     # (addr, bank, instruction bytes) of each instruction start


def operand_facts(inst):
    """(edges, tags) of the operand of one instruction."""
    edges, tags = set(), set()
    if inst.flow in ('call', 'jump', 'jump_ind', 'branch'):
        return edges, tags
    if inst.mode in ABS_MODES:
        op = inst.operand
        if iosites.IO_START <= op <= iosites.IO_END:
            edges.add(('io', f'{op:04X}'))
            tags.add(iosites.kind_of(op, inst.mode != 'abs'))
        elif not IO_START <= op < IO_END:
            access = iosites.access_of(inst.mnemonic)
            if access != '-':
                edges.add((access, f'{op:04X}'))
            if access in ('w', 'rw'):
                if 0x2000 <= op <= 0x5FFF:
                    tags.add('hgr')
                elif 0x0400 <= op <= 0x07FF:
                    tags.add('txt')
    elif inst.mode in ZP_MODES:
        access = iosites.access_of(inst.mnemonic)
        if access != '-':
            edges.add((access, f'{inst.operand:04X}'))
    elif inst.mode in POINTER_MODES:
        edges.add(('ind', f'zp:{inst.operand:02X}'))
        if inst.mnemonic in STORES:
            tags.add('ind')
    return edges, tags


def body_of(node, views, code, entries, opts, dispatch_nodes):
    """The Routine whose entry is node: flood the code set from it."""
    routine = Routine(node)
    routine.kinds = set(entries.get(node, ()))
    routine.seen = 'obs' if view_for(views, node[1]).has_x(node[0]) else 'static'
    stack = [node]
    while stack:
        cur = stack.pop()
        if cur in routine.pcs or cur not in code:
            continue
        routine.pcs.add(cur)
        addr, bank = cur
        view = view_for(views, bank)
        inst = op6502.decode(view.mem, addr)
        edges, tags = operand_facts(inst)
        routine.edges |= edges
        routine.own |= tags

        def go(target):
            nxt = local(code, target, bank)
            if nxt is None:
                return
            if nxt in entries and nxt != node:
                routine.edges.add(('jmp', nxt))
            else:
                stack.append(nxt)

        after = addr + inst.size
        if inst.flow == 'next':
            go(after)
        elif inst.flow == 'call':
            for target in resolve(code, inst.target, bank):
                routine.edges.add(('jsr', target))
            go(after)
        elif inst.flow == 'branch':
            go(inst.target)
            go(addr + 2)
        elif inst.flow == 'jump':
            go(inst.target)
        elif inst.flow == 'brk' and opts.lens:
            records, stop, pos, _op = oplist.walk(view, addr + 1, 0xFF, opts.lens)
            if stop == 'end':
                routine.edges.add(('list', (addr + 1, bank_of(addr + 1, bank))))
                routine.lists[(addr + 1, bank_of(addr + 1, bank))] = ','.join(
                    f'{op:02X}' for _at, op, _args in records)
                for _at, op, _args in records:
                    routine.edges.add(('op', f'op:{op:02X}'))
                    for target in dispatch_nodes.get(op, ()):
                        routine.edges.add(('opr', target))
                    klass = opts.classes.get(op, '-')
                    if klass != '-':
                        routine.own.add(f'op:{klass}')
                go(pos + 1)
    routine.covered = set()
    for pcaddr, pcbank in routine.pcs:
        size = op6502.OPS[view_for(views, pcbank).mem[pcaddr]].size
        routine.starts.add((pcaddr, pcbank,
                            bytes(view_for(views, pcbank).mem[pcaddr:pcaddr + size])))
        routine.covered.update(range(pcaddr, pcaddr + size))
    mem = view_for(views, node[1]).mem
    covered_bytes = bytearray()
    for at in sorted(routine.covered):
        covered_bytes.append(mem[at])
    routine.nbytes = len(routine.covered)
    routine.hash = hashlib.sha256(bytes(covered_bytes)).hexdigest()[:8]
    return routine


def find_dispatch(views, code, opts):
    """{op: [nodes]} of the dispatch entries that match their check and are in the code set."""
    nodes = {}
    for op, addr, bank, check in opts.dispatch:
        banks = (1, 2) if D_START <= addr < D_END and bank is None else (bank or 0,)
        for b in banks:
            node = (addr, bank_of(addr, b))
            view = view_for(views, node[1])
            if node in code and addr + 3 <= 0xFFFF and bytes(
                    view.mem[addr:addr + 4]) == check:
                nodes.setdefault(op, []).append(node)
    return nodes


def scan_image(prefix, opts, static, extra=None, fit=False):
    """{node: Routine} of one image, from its entries and bodies.

    fit (collect): a page whose own X flags do not fit its bytes has none of them."""
    views = read_views(prefix)
    if fit:
        strip_conflicts(views)
    code = build_code_set(views, opts, static, extra)
    dispatch_nodes = find_dispatch(views, code, opts)
    entries = collections.defaultdict(set)
    for (addr, bank), kind in sorted(code.items()):
        inst = op6502.decode(view_for(views, bank).mem, addr)
        if inst.flow == 'call':
            for target in resolve(code, inst.target, bank):
                # a target found only by tracing needs a JSR with the X flag
                if kind == 'obs' or code.get(target) == 'obs':
                    entries[target].add('jsr')
    for nodes in dispatch_nodes.values():
        for node in nodes:
            entries[node].add('dispatch')
    mem = views[2].mem
    for vector in VECTORS:
        target = mem[vector] | (mem[vector + 1] << 8)
        for node in resolve(code, target, 0):
            if node in code:
                entries[node].add('vector')
    for addr, bank in opts.entries:
        for node in resolve(code, addr, bank or 0) if bank is None else [(addr, bank_of(addr, bank))]:
            entries[node].add('given')

    routines = {}
    covered = set()
    for node in sorted(entries):
        routines[node] = body_of(node, views, code, entries, opts, dispatch_nodes)
        covered |= routines[node].pcs
    while True:
        # code found only by tracing, and reached by no kept entry, is not a routine
        rest = sorted(node for node in set(code) - covered if code[node] == 'obs')
        if not rest:
            break
        node = rest[0]
        entries[node].add('orphan')
        routines[node] = body_of(node, views, code, entries, opts, dispatch_nodes)
        covered |= routines[node].pcs
    dropped = set(code) - covered
    if dropped:
        for routine in routines.values():
            routine.edges = {(kind, to) for kind, to in routine.edges
                             if not (kind == 'jsr' and to in dropped and to not in routines)}
    return routines


def closure_tags(routines):
    """{node: tags}: own tags plus those of every routine reachable over jsr, jmp, opr."""
    tags = {node: set(r.own) for node, r in routines.items()}
    changed = True
    while changed:
        changed = False
        for node, routine in routines.items():
            for kind, to in routine.edges:
                if kind in CLOSURE_KINDS and to in tags and not tags[to] <= tags[node]:
                    tags[node] |= tags[to]
                    changed = True
    return tags


def edge_text(kind, to):
    return fmt_node(to) if kind in NODE_KINDS else to


def cmd_scan(args):
    opts = Options(args.oplists, args.dispatch, args.entries)
    routines = scan_image(args.image, opts, args.static)
    lines = []
    for node in sorted(routines):
        r = routines[node]
        lines.append((0, node, 0, '', '\t'.join((
            'R', f'{node[0]:04X}', fmt_bank(node[1]), r.seen, ','.join(sorted(r.kinds)),
            str(r.nbytes), r.hash, ','.join(sorted(r.own)) or '-'))))
        for kind, to in r.edges:
            lines.append((1, node, EDGE_ORDER.index(kind), edge_text(kind, to), '\t'.join((
                'E', f'{node[0]:04X}', fmt_bank(node[1]), kind, edge_text(kind, to)))))
    for *_sort, text in sorted(lines):
        print(text)
    return 0


# ---- collect --------------------------------------------------------------------

_CONTEXT = None


def _worker_init(*context):
    global _CONTEXT
    _CONTEXT = context


def _scan_job(job):
    image_id, static, extra = job
    work, opts, sectors, derived_source, placer, list_rows = _CONTEXT
    return scan_one(image_id, work, opts, static, sectors, derived_source, placer, list_rows,
                    extra)


def _pages_job(image_id):
    work, _opts, sectors, derived_source, placer, _list_rows = _CONTEXT
    return page_flags(image_id, work, sectors, derived_source, placer)


def page_flags(image_id, work, sectors, derived_source, placer):
    """(image id, [(region, page, identity, mask)], conflict pages): the legal X flags of
    each page (mask 0 for a page whose own flags do not fit its bytes).

    mask has bit o set for an opcode at offset o of the page. identity is the disk
    placement of the page (as the keys use: the unique sector of its flagged offsets
    by the full or quarter map, else near placement) or else the SHA-256 of its bytes."""
    prefix = os.path.join(work, image_id)
    views = read_views(prefix)
    flagged = {}   # (region, page) -> {offsets}
    bad = set()    # (region, page) whose flags do not fit its bytes: mask 0
    conflicts = set()
    for bank in (1, 2):
        view = views[bank]
        for cpu_page in conflict_pages(view):
            conflicts.add((cpu_page, bank_of(cpu_page << 8, bank)))
            mapped = regions.from_cpu(cpu_page << 8, bank)
            if mapped:
                bad.add((mapped[0], mapped[1] >> 8))
        for addr in view.x_seeds():
            if legal_at(view, addr):
                mapped = regions.from_cpu(addr, bank)
                if mapped:
                    flagged.setdefault((mapped[0], mapped[1] >> 8), set()).add(mapped[1] & 0xFF)
    if not flagged:
        return image_id, [], len(conflicts)
    image = provenance.read_regions(prefix)
    needed = {}
    for (name, page), offsets in flagged.items():
        needed.setdefault(name, set()).update(page * 256 + o for o in offsets)
    hits = provenance.find_sectors(image, sectors)
    mapping, _transformed = coverage.offset_map_for(
        hits, {name: sorted(v) for name, v in needed.items()}, derived_source)
    pages = []
    for (name, page), offsets in sorted(flagged.items()):
        sectors_of = set()
        for o in offsets:
            spots = set(mapping.get((name, page * 256 + o), ()))
            if len(spots) == 1:
                sectors_of.add(next(iter(spots))[:3])
        base = page << 8
        data = image[name][base:base + 256]
        placed = None
        if len(sectors_of) == 1:
            placed = next(iter(sectors_of))
        elif not sectors_of and placer is not None:
            found = placer.place(data, provenance.code_runs(offsets))
            placed = found[0] if found else None
        identity = ('d',) + tuple(placed) if placed else ('h', hashlib.sha256(data).hexdigest())
        mask = 0
        if (name, page) not in bad:
            for o in offsets:
                mask |= 1 << o
        pages.append((name, page, identity, mask))
    return image_id, pages, len(conflicts)


def merge_pages(results):
    """{identity: mask}: the union of the masks over all images (order-free)."""
    union = {}
    for _image_id, pages, _conflicts in results:
        for _name, _page, identity, mask in pages:
            union[identity] = union.get(identity, 0) | mask
    return union


def extra_flags(pages, union):
    """{bank: addresses}: the union of the X flags of the pages of one image."""
    extra = {1: set(), 2: set()}
    for name, page, identity, _mask in pages:
        mask = union[identity]
        for o in range(256):
            if mask >> o & 1:
                addr = regions.to_cpu(name, page * 256 + o)
                for bank in ((1,) if name == regions.LC1 else (2,) if name == regions.LC2
                             else (1, 2)):
                    extra[bank].add(addr)
    return extra


def coordinate_text(spot):
    disk, track, sector, offset = spot
    return f'{disk}:{track:02X}:{sector:02X}:{offset:02X}'


def read_list_rows(path):
    """{ram: {ops: set of keys}} of oplists.tsv: a coordinate, or ram:RAM for a RAM-only row."""
    rows = {}
    if not os.path.exists(path):
        return rows
    _header, table = kb.read_tsv(path)
    for row in table:
        if len(row) < 7:
            continue
        spot = f'ram:{row[4]}' if row[0] == '-' else f'{row[0]}:{row[1]}:{row[2]}:{row[3]}'
        rows.setdefault(row[4], {}).setdefault(row[6], set()).add(spot)
    return rows


def scan_one(image_id, work, opts, static, sectors, derived_source, placer=None,
             list_rows=None, extra=None):
    """(image id, records, edges) of one image, keyed by the key texts of collect."""
    prefix = os.path.join(work, image_id)
    routines = scan_image(prefix, opts, static, extra, fit=True)
    tags = closure_tags(routines)

    places = {}   # node -> (region, offset) of the byte to locate
    list_nodes = set()
    for node, routine in routines.items():
        places[node] = node
        for kind, to in routine.edges:
            if kind == 'list':
                places[to] = to
                list_nodes.add(to)
    needed = {}
    for addr, bank in places.values():
        mapped = regions.from_cpu(addr, bank or 2)
        if mapped:
            needed.setdefault(mapped[0], set()).add(mapped[1])
    mapping = {}
    near = {}   # (region, offset) -> (disk, track, sector, offset) of a near placement
    if needed:
        image = provenance.read_regions(prefix)
        hits = provenance.find_sectors(image, sectors)
        mapping, _transformed = coverage.offset_map_for(
            hits, {name: sorted(v) for name, v in needed.items()}, derived_source)
        if placer is not None:
            code = collections.defaultdict(set)   # (region, page) -> offsets in the page
            for node, routine in routines.items():
                for addr in routine.covered:
                    mapped = regions.from_cpu(addr, node[1] or 2)
                    if mapped:
                        code[(mapped[0], mapped[1] >> 8)].add(mapped[1] & 0xFF)
            for name, offsets in needed.items():
                for page in sorted({o >> 8 for o in offsets if (name, o) not in mapping}):
                    base = page << 8
                    placed = placer.place(image[name][base:base + 256],
                                          provenance.code_runs(code.get((name, page), ())))
                    if placed:
                        (disk, track, sector), _patched = placed
                        for o in offsets:
                            if o >> 8 == page and (name, o) not in mapping:
                                near[(name, o)] = (disk, track, sector, o & 0xFF)

    def located(node):
        mapped = regions.from_cpu(node[0], node[1] or 2)
        spots = set(mapping.get(mapped, ())) if mapped else set()
        if len(spots) == 1:
            return coordinate_text(spots.pop())
        if not spots and mapped in near:
            return coordinate_text(near[mapped])
        return None

    list_ops = {}
    for routine in routines.values():
        list_ops.update(routine.lists)

    def list_key(node):
        rows = (list_rows or {}).get(oplist.label(node[0], node[1]), {})
        spots = rows.get(list_ops.get(node))
        if spots and len(spots) == 1:
            return next(iter(spots))
        return located(node) or f'ram:{oplist.label(node[0], node[1])}'

    key_of = {}
    for node, routine in routines.items():
        key_of[node] = located(node) or f'ram:{node[0]:04X}:{fmt_bank(node[1])}:{routine.hash}'
    for node in list_nodes:
        key_of[node] = list_key(node)

    records = []
    edges = set()
    for node, routine in sorted(routines.items()):
        key = key_of[node]
        entry = next((b for a, bk, b in routine.starts if (a, bk) == node), b"")
        records.append((key, node, routine.seen, sorted(routine.kinds), routine.nbytes,
                        routine.hash, sorted(routine.own), sorted(tags[node]), entry))
        for kind, to in routine.edges:
            if kind in NODE_KINDS:
                if to not in key_of:
                    continue
                edges.add((key, kind, key_of[to]))
            else:
                edges.add((key, kind, to))
    starts = {}   # (addr, bank, instruction bytes) -> keys of the routines holding it
    for node, routine in routines.items():
        for start in routine.starts:
            starts.setdefault(start, set()).add(key_of[node])
    return image_id, records, edges, starts


def key_sort(text, disk_order):
    """Sort key of a routine key: coordinates in disks.tsv order, then ram: keys."""
    if text.startswith('ram:'):
        _ram, addr, bank, digest = text.split(':')
        return (1, 0, 0, 0, int(addr, 16), {'-': 0, '1': 1, '2': 2}[bank], digest)
    disk, track, sector, offset = text.split(':')
    return (0, disk_order.get(disk, len(disk_order)), int(track, 16), int(sector, 16),
            int(offset, 16), 0, '')


def read_existing(path):
    """{key: row} of an existing routines.tsv, or {}."""
    if not os.path.exists(path):
        return {}
    header, rows = kb.read_tsv(path)
    if header != ROUTINES_HEADER:
        kb.die(f'error: {path}: header is not the one in section 3.5', 2)
    return {row[0]: row for row in rows if len(row) == len(header)}


def cmd_collect(args):
    if not os.path.isdir(args.work):
        kb.die(f'error: {args.work}: not a directory', 2)
    opts = Options(args.oplists, args.dispatch, args.entries)
    disk_rows = loadmap.read_disks(args.kb)
    disk_order = {row[0]: index for index, row in enumerate(disk_rows)}
    sectors = provenance.disk_sectors(args.kb, args.disks)
    images_by_disk = loadmap.read_images(args.kb, disk_rows, args.disks)
    derived_source = {}
    for chunk in provenance.derived_sectors(args.kb, images_by_disk):
        if chunk.data == bytes([chunk.data[0]]) * kb.SECTOR_SIZE:
            continue
        key = ('@' + chunk.name, chunk.index, 0)
        derived_source[key] = chunk.source
        sectors.append(key + (chunk.data,))
    placer = provenance.NearPlacer(sectors, derived_source)
    list_rows = read_list_rows(os.path.join(args.kb, 'oplists.tsv'))

    ids = zpuse.image_ids(args.work, args.images)
    static_ids = set(zpuse.image_ids(args.work, args.static_images)) \
        if args.static_images else set()
    context = (args.work, opts, sectors, derived_source, placer, list_rows)
    count = max(1, args.jobs)
    pool = None
    if count > 1 and len(ids) > 1:
        import multiprocessing
        pool = multiprocessing.Pool(min(count, len(ids)), _worker_init, context)
    acc = Accumulator()
    try:
        # pass 1: the X flags of each page, merged over the pages with one identity; the
        # pages of an image are kept packed, to build the flags of pass 2
        if pool:
            first = pool.imap(_pages_job, ids, 16)
        else:
            first = (page_flags(image_id, args.work, sectors, derived_source, placer)
                     for image_id in ids)
        union = []          # identity number -> mask
        numbers = {}        # identity -> number
        packed = []
        conflicts = 0
        for _image_id, pages, found in first:
            conflicts += found
            small = []
            for name, page, identity, mask in pages:
                number = numbers.get(identity)
                if number is None:
                    number = numbers[identity] = len(union)
                    union.append(0)
                union[number] |= mask
                small.append((name, page, number))
            packed.append(zlib.compress(pickle.dumps(small)))
        del numbers
        print(f'routines.py: {conflicts} pages with X flags that do not fit their bytes',
              file=sys.stderr)

        def jobs():
            for index, image_id in enumerate(ids):
                extra = {1: set(), 2: set()}
                for name, page, number in pickle.loads(zlib.decompress(packed[index])):
                    mask = union[number]
                    for o in range(256):
                        if mask >> o & 1:
                            addr = regions.to_cpu(name, page * 256 + o)
                            for bank in ((1,) if name == regions.LC1 else
                                         (2,) if name == regions.LC2 else (1, 2)):
                                extra[bank].add(addr)
                yield image_id, image_id in static_ids, extra

        # pass 2: each image with its own flags plus the union of its pages
        if pool:
            results = pool.imap(_scan_job, jobs(), 16)
        else:
            results = (scan_one(image_id, args.work, opts, static, sectors, derived_source,
                                placer, list_rows, extra)
                       for image_id, static, extra in jobs())
        for index, result in enumerate(results):
            acc.add(index, *result)
    finally:
        if pool:
            pool.close()
            pool.join()
    return write_outputs(args, disk_order, ids, acc)


class Accumulator:
    """The results of the images, merged as they arrive (images arrive in order)."""

    def __init__(self):
        self.keys = {}      # key -> [images, {digest: [images, rep]}, obs, kinds, tags, entries]
        self.edges = {}     # edge -> image numbers
        self.holders = {}   # (addr, bank, instruction bytes) -> keys of the routines holding it

    def add(self, index, image_id, records, edges, starts):
        for key, node, seen, kinds, nbytes, digest, own, tags, entry in records:
            agg = self.keys.get(key)
            if agg is None:
                agg = self.keys[key] = [array.array('I'), {}, False, set(), set(), set()]
            if not agg[0] or agg[0][-1] != index:
                agg[0].append(index)
            var = agg[1].get(digest)
            if var is None:
                var = agg[1][digest] = [array.array('I'), None]
            if not var[0] or var[0][-1] != index:
                var[0].append(index)
            if var[1] is None or (image_id, node) < var[1][:2]:
                var[1] = (image_id, node, nbytes, own)
            agg[2] = agg[2] or seen == 'obs'
            agg[3].update(kinds)
            agg[4].update(tags)
            agg[5].add((node[0], node[1], entry))
        for start, keys in starts.items():
            self.holders.setdefault(start, set()).update(keys)
        for edge in edges:
            found = self.edges.get(edge)
            if found is None:
                found = self.edges[edge] = array.array('I')
            found.append(index)


def add_images(into, new, images):
    """into[new] gets the images; two sets of images are united."""
    cur = into.get(new)
    if cur is None:
        into[new] = images
    else:
        united = set(cur)
        united.update(images)
        into[new] = united


def write_outputs(args, disk_order, ids, acc):
    by_key, holders, edge_images = acc.keys, acc.holders, acc.edges
    path = os.path.join(args.kb, 'routines.tsv')
    existing = read_existing(path)
    rows = {}
    for key, agg in by_key.items():
        images, variants, obs, kind_set, tag_set, _entries = agg
        best = sorted(variants, key=lambda h: (-len(variants[h][0]),
                                               min(ids[i] for i in variants[h][0]), h))[0]
        rep_image, node, nbytes, own = variants[best][1]
        seen = 'obs' if obs else 'static'
        kinds = sorted(kind_set)
        tags = sorted(tag_set)
        hand = existing.get(key)
        hand_values = hand[11:15] if hand else ['-'] * 4
        rows[key] = [key, f'{node[0]:04X}', fmt_bank(node[1]), seen, ','.join(kinds) or '-',
                     str(nbytes), str(len(variants)),
                     str(len(images)), rep_image,
                     ','.join(own) or '-', ','.join(tags) or '-'] + list(hand_values)
    # an orphan-only entry whose first instruction another routine's body holds
    image_sets = {key: set(agg[0]) for key, agg in by_key.items()}
    kinds_of = {key: agg[3] for key, agg in by_key.items()}
    inside = {}
    for key in sorted(by_key, key=lambda k: key_sort(k, disk_order)):
        if kinds_of[key] != {'orphan'}:
            continue
        covering = set()
        for start in by_key[key][5]:
            covering |= holders.get(start, set())
        covering -= {key} | set(inside)
        if covering:
            inside[key] = min(covering, key=lambda k: key_sort(k, disk_order))
    for key in inside:
        target = inside[key]
        while target in inside:
            target = inside[target]
        inside[key] = target
        image_sets[target] |= image_sets[key]
        rows[target][7] = str(len(image_sets[target]))
    for key in inside:
        del rows[key]
    if inside:
        remapped = {}
        for (src, kind, to), imgs in edge_images.items():
            new = (inside.get(src, src), kind, inside.get(to, to))
            if new != (src, kind, to) and new[0] == new[2]:
                continue
            add_images(remapped, new, imgs)
        edge_images = remapped
    # a 0-byte variant (a JSR target with no code in some image) next to a row with bytes
    by_spot = collections.defaultdict(list)
    for key, row in rows.items():
        by_spot[(row[1], row[2])].append(key)
    moved = {}
    for key, row in sorted(rows.items()):
        if row[5] == '0':
            full = [k for k in by_spot[(row[1], row[2])] if rows[k][5] != '0']
            if len(full) == 1:
                moved[key] = full[0]
    for key in moved:
        del rows[key]
    merged = {}
    for (src, kind, to), imgs in edge_images.items():
        if src in moved:
            continue
        add_images(merged, (src, kind, moved.get(to, to)), imgs)
    edge_images = merged
    stale = 0
    for key, row in existing.items():
        if key not in rows and any(v != '-' for v in row[11:15]):
            rows[key] = row
            stale += 1
    ordered = sorted(rows, key=lambda k: key_sort(k, disk_order))
    kb.write_tsv(path, ROUTINES_HEADER, [rows[k] for k in ordered])

    position = {key: index for index, key in enumerate(ordered)}
    call_rows = []
    for (src, kind, to), imgs in edge_images.items():
        call_rows.append((position[src], EDGE_ORDER.index(kind), to, src, str(len(imgs))))
    call_rows.sort()
    kb.write_tsv(os.path.join(args.kb, 'calls.tsv'), CALLS_HEADER,
                 [[src, EDGE_ORDER[kind], to, n] for _p, kind, to, src, n in call_rows])

    all_tags = {t for row in rows.values() for t in row[10].split(',') if t != '-'}
    print(f'routines: {len(rows)} routines ({stale} stale), {len(call_rows)} edges, '
          f'{len(all_tags)} distinct tags', file=sys.stderr)
    return 0


def build_parser():
    parser = argparse.ArgumentParser(
        description='Routines and the call graph of a program, from its memory images.')
    sub = parser.add_subparsers(dest='command', required=True)

    def common(p):
        p.add_argument('--oplists', metavar='OPS.tsv',
                       help='follow the op lists after a BRK (ops.tsv: op, len_min, class)')
        p.add_argument('--dispatch', metavar='FILE',
                       help='dispatch.tsv: op addr bank check evidence')
        p.add_argument('--entries', metavar='FILE', help='given entries, ADDR[:BANK] per line')

    scan = sub.add_parser('scan', help='print the routines and edges of one image')
    scan.add_argument('--image', required=True, metavar='PREFIX',
                      help='image prefix: PREFIX.ram, .lc and .acc')
    scan.add_argument('--static', action='store_true',
                      help='add the code that reach.py claims statically')
    common(scan)
    scan.set_defaults(func=cmd_scan)

    col = sub.add_parser('collect', help='write routines.tsv and calls.tsv',
                         description='Scans the images in two passes: the X flags of pages '
                         'with one identity (disk placement, else the SHA-256 of the page) '
                         'are merged over all images, then each image is scanned with its own '
                         'flags plus that union. An orphan-only entry whose first instruction another '
                         'routine\'s body holds (same address, bank and bytes, in any image) is '
                         'merged into that routine. A 0-byte routine row beside a row with '
                         'bytes at the same ram and bank is dropped.')
    col.add_argument('--work', required=True, metavar='DIR',
                     help='directory of images (ID.ram, ID.lc, ID.acc)')
    col.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    col.add_argument('--images', metavar='FILE',
                     help='image ids to read, one per line (default: all with a .acc)')
    col.add_argument('--static-images', metavar='FILE',
                     help='image ids that also get the static code, one per line')
    col.add_argument('-j', '--jobs', type=int, default=1, metavar='N', help='worker processes')
    common(col)
    col.add_argument('disks', nargs='+', metavar='DISKID=IMAGE', help='disk id and image path')
    col.set_defaults(func=cmd_collect)
    return parser


def main():
    args = build_parser().parse_args()
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
