#!/usr/bin/env python3
"""EOS News (op 69): the string tables and the sentence of a news queue entry.

Written for notes/news.md. Two subcommands:

  news.py texts [--image-dir DIR] [--out FILE]
      Extracts every string op 69 can print from d3 track $15 (list 6) and
      tracks $19-$1E (the list-4 blocks read to $F500) and writes them as
      port-data/news-texts.tsv (stdout without --out).

  news.py render SNAPSHOT [--image-dir DIR]
      SNAPSHOT is an a2run --snapshot-frames prefix (SNAPSHOT.ram, SNAPSHOT.lc)
      or an .a2st file. Prints, for every entry of the news queue $4050-$41FA,
      the From and Topic lines and the sentence as op 69 builds it, from the
      names and prices in that memory image.

The rules are those of notes/news.md (draw_news_item $EB57-$EC14, the handlers
of the word table $ECA7). Strings are printed byte for byte; a tab ($09) has
no glyph and no width in the EOS font and is kept as \\t in the TSV.
"""
import argparse
import os
import sys

DISKS = {'d1': 'd1_boot.dsk', 'd2': 'd2_archive.dsk', 'd3': 'd3_mission.dsk'}

# d3 track $15 sector 0 is loaded at $E000: the From table $E012 (by type) and
# the Mission-points sentence table $E020 (pairs item, track/sector code).
FROM_TABLE = 0x12
MISSION_TABLE = 0x20
MISSION_ENTRIES = 85
LIST6_START = 0x100   # $E100, d3 T15 S01 +00


def disk_bytes(image_dir, disk):
    with open(os.path.join(image_dir, DISKS[disk]), 'rb') as f:
        return f.read()


def split_list(data, base, count=None):
    """Items of a *-list starting at data[base]: (offset of item, bytes)."""
    items = []
    pos = base
    while pos < len(data) and (count is None or len(items) < count):
        end = data.find(b'*', pos)
        if end < 0:
            end = len(data)
        items.append((pos, data[pos:end]))
        pos = end + 1
    return items


def coord(offset):
    """(track, sector, byte) of an offset in a .dsk image."""
    return offset // 4096, (offset // 256) % 16, offset % 256


def esc(b):
    return b.decode('latin1').replace('\\', '\\\\').replace('\t', '\\t')


class Texts:
    def __init__(self, image_dir):
        self.d3 = disk_bytes(image_dir, 'd3')
        t15 = 0x15 * 4096
        self.t15 = self.d3[t15:t15 + 4096]
        # list 6: 105 items is the end of the text ($EAAE); item 104 is code.
        self.list6 = [(t15 + o, b) for o, b in split_list(self.t15, LIST6_START, 104)]
        self.from_table = list(self.t15[FROM_TABLE:FROM_TABLE + 11])
        self.mission = [(self.t15[MISSION_TABLE + 2 * c], self.t15[MISSION_TABLE + 2 * c + 1])
                        for c in range(MISSION_ENTRIES)]

    def l6(self, i):
        return self.list6[i][1]

    def list4(self, track, sector, item):
        """Item of the *-list in the 2 sectors read by `0F track sector 01 02 F5`."""
        base = (track * 16 + sector) * 256
        block = self.d3[base:base + 512]
        o, b = split_list(block, 0, item + 1)[item]
        return base + o, b

    def tech(self, t, i):          # type 1: T19 + 2t sectors
        s = 2 * (t & 15)
        return self.list4(0x19 + (s >> 4), s & 15, i)

    def market(self, t, i):        # type 8: T1B + 2t sectors
        s = 2 * (t & 15)
        return self.list4(0x1B + (s >> 4), s & 15, i)

    def company(self, t):          # type 2: T1E S04
        return self.list4(0x1E, 0x04, t)

    def shuttle(self, c):          # type 0: T1E S0C, or S0E for c >= 8
        return self.list4(0x1E, 0x0E, c - 8) if c >= 8 else self.list4(0x1E, 0x0C, c)

    def mission_sentence(self, c):  # types 3, 4: $E020 table
        item, code = self.mission[c]
        return self.list4(0x1D + (code >> 4), code & 15, item)


def cmd_texts(args):
    tx = Texts(args.image_dir)
    rows = []
    ev = 'news.py texts'

    def add(key, off, b, conf='static'):
        t, s, o = coord(off)
        rows.append(f'{key}\td3\t{t:02X}\t{s:02X}\t{o:02X}\t{esc(b)}\t{conf}\t{ev}')

    for i, (off, b) in enumerate(tx.list6):
        add(f'list6:{i}', off, b)
    for ty, item in enumerate(tx.from_table):
        off = 0x15 * 4096 + FROM_TABLE + ty
        t, s, o = coord(off)
        rows.append(f'from-by-type:{ty}\td3\t{t:02X}\t{s:02X}\t{o:02X}\tlist6:{item}\tstatic\t{ev}')
    for t in range(16):
        for i in range(4):
            add(f'technology:{t}:{i}', *tx.tech(t, i))
    for t in range(16):
        for i in range(5):
            add(f'market:{t}:{i}', *tx.market(t, i))
    for t in range(16):
        add(f'company:{t}', *tx.company(t))
    for c in range(15):   # c is rand(10) or 10 + rand(5): 0-14
        add(f'shuttle:{c}', *tx.shuttle(c))
    for c in range(MISSION_ENTRIES):
        add(f'mission:{c}', *tx.mission_sentence(c))
    out = 'key\tdisk\ttrack\tsector\toffset\ttext\tconfidence\tevidence\n'
    out += '# written by kb/analysis/news.py texts; rules in notes/news.md\n'
    out += '\n'.join(rows) + '\n'
    if args.out:
        with open(args.out, 'w', encoding='latin1') as f:
            f.write(out)
    else:
        sys.stdout.write(out)


def load_memory(prefix):
    """(main 64K, high $E000-$FFFF) from a snapshot prefix or an .a2st file."""
    if prefix.endswith('.a2st'):
        sys.path.insert(0, os.path.join(os.path.dirname(__file__), '..', '..', '..', '..',
                                        'tools', 're'))
        import statefile
        st = statefile.read_state(prefix)
        return st['RAM '], st['LC  '][0x2000:]
    with open(prefix + '.ram', 'rb') as f:
        ram = f.read()
    with open(prefix + '.lc', 'rb') as f:
        lc = f.read()
    return ram, lc[0x2000:]


def pstr(mem, addr):
    n = mem[addr]
    return mem[addr + 1:addr + 1 + n]


def number_d1(value):
    """print_num_bcd / print_num_d1: tenths with one decimal, then a space."""
    s = str(value).rjust(2, '0')
    return (s[:-1] + '.' + s[-1] + ' ').encode()


def render(tx, ram, e):
    """From, Topic and sentence of the 7 entry bytes e (the rules of news.md)."""
    v, ty, b, c, d, ee, last = e
    l6 = tx.l6
    frm = l6(tx.from_table[ty]) if ty < len(tx.from_table) else b'?'
    topic = l6(ty + 12)
    parts = []
    if v >= 4:
        parts += [l6(0x48 + last), l6(0x1B)]
    if v >= 2:
        parts += [l6(0x20 + d), l6(0x1F), l6(0x40 + ee), l6(0x1F)]
    if ty == 0:
        parts += [l6(0x18), pstr(ram, 0x6600 + 16 * b), l6(0x1F), tx.shuttle(c)[1]]
    elif ty == 1:
        parts += [tx.tech(b & 15, c)[1]]
    elif ty == 2:
        parts += [tx.company(b & 15)[1], l6(0x1F), l6(0x50 + c),
                  pstr(ram, 0x7200 + 0x280 * (b >> 4))]
    elif ty in (3, 4):
        if ty == 3:
            parts += [l6(0x19), pstr(ram, 0x7BEC + 20 * (d + 1)), l6(0x1F), l6(0x1E)]
        else:
            parts += [pstr(ram, 0x7200 + 0x280 * d), l6(0x1D), l6(0x1E)]
        planet = ram[0x4000 + 512 * ((b >> 4) + 1):]
        parts += [b'\n', tx.mission_sentence(c)[1], pstr(planet, 0x40 + 10 * (b & 15)),
                  l6(0x1F), l6(0x65), number_d1(ee * 10), l6(0x66)]
    elif ty in (5, 6):
        m = ram[0x5400 + 64 * b:0x5400 + 64 * b + 64]
        price = int.from_bytes(m[0x20:0x24] if ty == 5 else m[0x1C:0x20], 'big')
        parts += [l6((0x54 if ty == 5 else 0x58) + c), pstr(m, 0), l6(0x67), number_d1(price)]
    elif ty == 8:
        parts += [tx.market(b & 15, c)[1]]
    elif ty == 9:
        parts += [pstr(ram, 0x7200 + 0x280 * b), l6(0x1F), l6(0x5C + c)]
    parts += [l6(0x1C)]
    return frm, topic, b''.join(parts)


def cmd_render(args):
    tx = Texts(args.image_dir)
    ram, _hi = load_memory(args.snapshot)
    quarter = ram[0x04]
    season = ['Winter ', 'Spring ', 'Summer ', 'Fall '][quarter & 3]
    for k in range(61):
        e = ram[0x4050 + 7 * k:0x4057 + 7 * k]
        if e[1] >= 0x20 if k == 0 else e[0] & 0x80:
            break
        frm, topic, text = render(tx, ram, e)
        print(f'{season}{1996 + (quarter >> 2)} -{k + 1}  [{e.hex(" ")}]')
        print('  From: ' + frm.decode('latin1'))
        print('  Topic : ' + topic.decode('latin1'))
        for line in text.decode('latin1').split('\n'):
            print('  ' + line)


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--image-dir', default=os.environ.get('EOS_DISK_DIR',
                                                          '/home/ubuntu/eos/EOS_Crack'))
    sub = ap.add_subparsers(dest='cmd', required=True)
    p = sub.add_parser('texts')
    p.add_argument('--out')
    p = sub.add_parser('render')
    p.add_argument('snapshot')
    args = ap.parse_args()
    {'texts': cmd_texts, 'render': cmd_render}[args.cmd](args)


if __name__ == '__main__':
    main()
