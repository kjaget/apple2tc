#!/usr/bin/env python3
"""EOS: the routines that the BRK handler dispatches to, per memory image (P2 T14).

    brk_ops.py WORK IMAGE_ID ... > brk-ops.tsv

EOS-specific; it lives in the knowledge base, not in tools/re. What it reads
is described in notes/code-map.md, section "The BRK handler". In short: the
IRQ/BRK vector at $FFFE (language-card high RAM) is $9300. After a BRK comes
a list of one-byte op codes, each followed by its arguments, ended by $FF.
For op A < $80, with Y = 2A:
  $9100,Y = 0      the routine is resident in main RAM at the word $9000,Y
  $9100,Y = N > 0  the routine is in overlay N; it is in memory only when
                   $9101,Y = 0. Its address is the word at ($32) + Y, where
                   the high byte of ($32) is $93E3+N and the language-card
                   bank is 2 if $93E7+N is non-zero, else 1 ($32 is $00 in
                   every image checked).
An image is used only if its bytes $9300-$9379 (the handler) and
$9000-$90FF (the resident table) equal those of the reference image given
first, so a phase without the handler, or one where the table is not yet in
its final form, gives no rows.

Output TSV `image bank op addr where`: bank is 1 or 2 for the reach.py run
that may use the address (main and high-RAM routines are listed for both),
where is main, lc1, lc2 or hi. An address outside the expected range for
its place (main $0800-$BFFF, lc $D000-$DFFF, hi $E000-$EFFF, where the
overlays are loaded; see notes/boot.md) is dropped: some unused table slots
hold data. Standard library only.
"""

import sys


def load(work, image_id):
    with open(f'{work}/{image_id}.ram', 'rb') as f:
        ram = f.read()
    with open(f'{work}/{image_id}.lc', 'rb') as f:
        lc = f.read()
    return ram, lc


def ops_of(ram, lc):
    """[(bank or None, op, addr, where)] for one image."""
    def lc_word(bank, addr):
        if addr >= 0xE000:
            base = 0x2000 + (addr - 0xE000)
        else:
            base = (0 if bank == 1 else 0x1000) + (addr - 0xD000)
        return lc[base] | lc[base + 1] << 8

    rows = []
    zp32 = ram[0x32]
    for op in range(0x80):
        y = 2 * op
        overlay = ram[0x9100 + y]
        if overlay == 0:
            addr = ram[0x9000 + y] | ram[0x9001 + y] << 8
            if 0x0800 <= addr < 0xC000:
                rows.append((None, op, addr, 'main'))
            continue
        if ram[0x9101 + y] != 0:
            continue  # not in memory in this image
        page = ram[0x93E3 + overlay]
        bank = 2 if ram[0x93E7 + overlay] else 1
        addr = lc_word(bank, (page << 8) + zp32 + y)
        if page >= 0xE0 and 0xE000 <= addr < 0xF000:
            rows.append((None, op, addr, 'hi'))
        elif page < 0xE0 and 0xD000 <= addr < 0xE000:
            rows.append((bank, op, addr, f'lc{bank}'))
    return rows


def main():
    if len(sys.argv) < 3:
        sys.exit('usage: brk_ops.py WORK IMAGE_ID ...')
    work, ids = sys.argv[1], sys.argv[2:]
    ref_ram = load(work, ids[0])[0]
    ref = (ref_ram[0x9300:0x937A], ref_ram[0x9000:0x9100])
    print('image\tbank\top\taddr\twhere')
    for image_id in ids:
        ram, lc = load(work, image_id)
        if (ram[0x9300:0x937A], ram[0x9000:0x9100]) != ref:
            continue
        for bank, op, addr, where in ops_of(ram, lc):
            for b in ((1, 2) if bank is None else (bank,)):
                print(f'{image_id}\t{b}\t{op:02X}\t{addr:04X}\t{where}')


if __name__ == '__main__':
    main()
