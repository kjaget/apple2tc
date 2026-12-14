#!/usr/bin/env python3
"""The four regions of a memory image, and how CPU addresses map onto them.

An image (WORK/<id>.ram, .lc and optional .acc, from images.py) has four
regions, as provenance.py names them:

    main  $0000-$BFFF   the .ram file, offset = address
    lc1   $D000-$DFFF   language-card bank 1, offset = address - $D000
    lc2   $D000-$DFFF   language-card bank 2, offset = address - $D000
    hi    $E000-$FFFF   high RAM, offset = address - $E000

A byte at $D000-$DFFF belongs to lc1 or lc2 by the bank the code ran in, so
a CPU address needs a bank to be mapped (from_cpu). Region offsets are what
the sector hits, the data and view tools, and coverage use. The access map
(.acc) index of a region offset is ACC_BASE[region] + offset.

Standard library only. Parent plan: docs/plans/2026-12-14-eos-p2-images-and-static-analysis-plan.md.
"""

import kb

MAIN, LC1, LC2, HI = 'main', 'lc1', 'lc2', 'hi'
REGION_ORDER = (MAIN, LC1, LC2, HI)
SIZES = {MAIN: 0xC000, LC1: 0x1000, LC2: 0x1000, HI: 0x2000}
ACC_BASE = {MAIN: 0x0000, LC1: 0xC000, LC2: 0xD000, HI: 0xE000}
CPU_BASE = {MAIN: 0x0000, LC1: 0xD000, LC2: 0xD000, HI: 0xE000}
ACC_SIZE = 0x10000


def from_cpu(addr, bank):
    """(region, offset) of a CPU address run in bank 1 or 2, or None for $C000-$CFFF (I/O)."""
    if addr < 0xC000:
        return MAIN, addr
    if addr < 0xD000:
        return None
    if addr < 0xE000:
        return (LC1 if bank == 1 else LC2), addr - 0xD000
    return HI, addr - 0xE000


def to_cpu(region, offset):
    return CPU_BASE[region] + offset


def read_image(prefix):
    """(regions, acc): regions maps each region name to its bytes; acc is the flag bytes or None."""
    ram = kb.read_file_or_none(prefix + '.ram')
    lc = kb.read_file_or_none(prefix + '.lc')
    if ram is None or len(ram) != 0x10000:
        kb.die(f'error: {prefix}.ram is not a 65536-byte image', 2)
    if lc is None or len(lc) != 0x4000:
        kb.die(f'error: {prefix}.lc is not a 16384-byte image', 2)
    acc = kb.read_file_or_none(prefix + '.acc')
    if acc is not None and len(acc) != ACC_SIZE:
        kb.die(f'error: {prefix}.acc is not {ACC_SIZE} bytes', 2)
    regions = {
        MAIN: ram[0x0000:0xC000],
        LC1: lc[0x0000:0x1000],
        LC2: lc[0x1000:0x2000],
        HI: lc[0x2000:0x4000],
    }
    return regions, acc


def flags_of(acc, region):
    """The access flags of a region, as bytes of length SIZES[region] (zeros without an .acc)."""
    if acc is None:
        return bytes(SIZES[region])
    base = ACC_BASE[region]
    return acc[base:base + SIZES[region]]
