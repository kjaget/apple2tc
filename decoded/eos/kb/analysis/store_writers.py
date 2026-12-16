#!/usr/bin/env python3
"""Writers of given RAM ranges: executed instructions that store to them.

    store_writers.py --work DIR LO-HI [LO-HI ...]

DIR holds memory images (ID.ram, .lc, .acc) as tools/re/images.py builds them.
Every executed opcode (X flag of the access map) whose mnemonic writes memory
(STA STX STY INC DEC ASL LSR ROL ROR) and whose absolute or zero-page operand
is in a range is printed, one line per distinct (bank, address, bytes), with
the range and the number of images it occurs in. Indexed forms (abx, aby, zpx,
zpy) are listed when the base is within 255 bytes below the range, since X or
Y could reach it (marked "indexed"). Stores through a zero-page pointer cannot
be found this way. Output is sorted by range, then address.
"""
import argparse
import collections
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)),
                                '..', '..', '..', '..', 'tools', 're'))
import images  # noqa: E402
import op6502  # noqa: E402
import zpuse   # noqa: E402

WRITES = {'STA', 'STX', 'STY', 'INC', 'DEC', 'ASL', 'LSR', 'ROL', 'ROR'}


def parse_range(text):
    lo, hi = text.split('-')
    return int(lo, 16), int(hi, 16)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument('--work', required=True, help='directory of images')
    ap.add_argument('ranges', nargs='+', metavar='LO-HI', help='hex address range')
    args = ap.parse_args()
    ranges = [parse_range(r) for r in args.ranges]
    found = collections.defaultdict(set)
    for image_id in zpuse.image_ids(args.work, None):
        phys, acc = zpuse.read_image(args.work, image_id)
        for index in range(zpuse.ACC_SIZE):
            if not acc[index] & zpuse.FLAG_X:
                continue
            cpu, bank = images.opcode_location(index)
            inst = op6502.decode(images.CpuView(phys, bank), cpu)
            if not inst.legal or inst.mnemonic not in WRITES:
                continue
            for lo, hi in ranges:
                kind = None
                if inst.mode in ('abs', 'zp') and lo <= inst.operand <= hi:
                    kind = 'direct'
                elif inst.mode in ('abx', 'aby', 'zpx', 'zpy') and lo - 255 <= inst.operand <= hi:
                    kind = 'indexed'
                if kind:
                    found[(lo, hi, str(bank), cpu, inst.mnemonic, inst.mode, inst.operand,
                           kind)].add(image_id)
    for key, ids in sorted(found.items()):
        lo, hi, bank, cpu, mn, mode, operand, kind = key
        print('%04X-%04X %s %04X %s %s $%04X %s images=%d' % (lo, hi, bank, cpu, mn, mode,
                                                            operand, kind, len(ids)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
