#!/usr/bin/env python3
"""Writers of the EOS RNG state: executed instructions that store to $A9B9-$A9C0.

    rng_writers.py --work DIR

DIR holds memory images (ID.ram, .lc, .acc) as tools/re/images.py builds them.
Every executed opcode (X flag of the access map) whose mnemonic writes memory
(STA STX STY INC DEC ASL LSR ROL ROR) and whose absolute operand is in
$A9B9-$A9C0 is printed, one line per distinct (address, bytes), with the number
of images it occurs in. Indexed forms (abx, aby) are listed when the base is
within 256 bytes below the range, since X or Y could reach it.
Stores through a zero-page pointer cannot be found this way.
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
LO, HI = 0xA9B9, 0xA9C0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    ap.add_argument('--work', required=True, help='directory of images')
    args = ap.parse_args()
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
            if inst.mode == 'abs' and LO <= inst.operand <= HI:
                pass
            elif inst.mode in ('abx', 'aby') and LO - 255 <= inst.operand <= HI:
                pass
            else:
                continue
            found[(bank, cpu, inst.mnemonic, inst.mode, inst.operand)].add(image_id)
    for (bank, cpu, mn, mode, operand), ids in sorted(found.items(), key=lambda kv: (kv[0][1], str(kv[0][0]))):
        print('%s %04X %s %s $%04X images=%d' % (bank, cpu, mn, mode, operand, len(ids)))
    return 0


if __name__ == '__main__':
    sys.exit(main())
