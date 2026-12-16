#!/bin/bash
# Tests of the P3 data tools in tools/re (reach/gaps fixes, coverage --rebuild,
# transforms, textfind, sigscan, valsearch, records, zpuse, fingerprint,
# view hgr, interp, tabfind, xref). Synthetic data only, except where a section
# says it reads ../dsk/dos33.dsk. No game-specific files. Plan: P3 (data,
# text and tables) in docs/plans/.
#
# Each task of the plan writes only between its own begin and end markers.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
here=$(cd "$(dirname "$0")" && pwd)
re="$here/../tools/re"
dsk="$here/../dsk"
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

# --- T2: reach bad paths, gaps --min-insns (begin) ---
# Synthetic images (.ram, .lc, .acc) as in re-analysis-test.sh. A run that ends in
# an illegal opcode claims only its X-flagged instructions, and its unclaimed
# instructions become bad-path rows. See the P3 plan, T2.
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T2' || fail "reach bad-path and gaps --min-insns checks"
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
REACH = os.path.join(re_dir, 'reach.py')
GAPS = os.path.join(re_dir, 'gaps.py')


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what} {detail}')


def build(name, ram=(), lc2=(), x=()):
    """ram: (addr, bytes) below $C000; lc2: (addr in $D000-$DFFF, bytes) for bank 2; x: X-flag addrs."""
    mem = bytearray(65536)
    lc = bytearray(16384)
    acc = bytearray(65536)
    for addr, data in ram:
        mem[addr:addr + len(data)] = bytes(data)
    for addr, data in lc2:
        index = addr - 0xD000 + 0x1000
        lc[index:index + len(data)] = bytes(data)
    for addr in x:
        acc[addr] |= 1
    prefix = os.path.join(tmp, name)
    for suffix, data in (('.ram', mem), ('.lc', lc), ('.acc', acc)):
        with open(prefix + suffix, 'wb') as f:
            f.write(data)
    return prefix


def write_list(name, text):
    path = os.path.join(tmp, name)
    with open(path, 'w', encoding='utf-8') as f:
        f.write(text)
    return path


def reach(prefix, out_name, *args):
    out = os.path.join(tmp, out_name)
    result = subprocess.run([sys.executable, REACH, '--image', prefix, *args, '--out', out],
                            capture_output=True, text=True)
    if result.returncode != 0:
        fail('reach exit', result.stderr)
    if not result.stderr.startswith('reach: '):
        fail('summary line', result.stderr)
    with open(out, encoding='utf-8') as f:
        lines = f.read().splitlines()
    if lines[0] != 'kind\tstart\tend\tnote':
        fail('header', lines[0])
    rows = []
    for line in lines[1:]:
        kind, start, end, note = line.split('\t')
        rows.append((kind, int(start, 16), int(end, 16), note))
    return rows, out


def claimed(rows):
    got = set()
    for kind, start, end, _ in rows:
        if kind in ('obs', 'static'):
            got.update(range(start, end + 1))
    return got


def pairs(rows, kind):
    return [(s, e) for k, s, e, _ in rows if k == kind]


def expect(what, got, want):
    if got != want:
        fail(what, f'got {got!r} want {want!r}')


def span(start, end):
    return set(range(start, end + 1))


seed_300 = write_list('seed300.txt', '0300\n')
seed_310 = write_list('seed310.txt', '0310\n')

# 1. Bad run with no X flags: LDA #0; STA $10; FF at $0304. Nothing is claimed;
#    one bad-path row 0300-0303 (note: the bad op, 0304); one bad-op row at 0304.
p = build('b1', ram=[(0x0300, [0xA9, 0x00, 0x85, 0x10, 0xFF])])
rows, _ = reach(p, 'b1.tsv', '--seeds', seed_300)
expect('1 claims', claimed(rows), set())
expect('1 bad-path', [r for r in rows if r[0] == 'bad-path'], [('bad-path', 0x300, 0x303, '0304')])
expect('1 bad-op', pairs(rows, 'bad-op'), [(0x304, 0x304)])

# 2. The same with an X flag on $0300: LDA claimed obs; bad-path 0302-0303.
p = build('b2', ram=[(0x0300, [0xA9, 0x00, 0x85, 0x10, 0xFF])], x=[0x0300])
rows, _ = reach(p, 'b2.tsv')
expect('2 obs', pairs(rows, 'obs'), [(0x300, 0x301)])
expect('2 static', pairs(rows, 'static'), [])
expect('2 bad-path', [r for r in rows if r[0] == 'bad-path'], [('bad-path', 0x302, 0x303, '0304')])

# 3. JSR $0320 then FF at $0313, with an X flag on the JSR at $0310. The JSR is
#    claimed obs; the run is bad, so its call target $0320 is not traced.
p = build('b3', ram=[(0x0310, [0x20, 0x20, 0x03, 0xFF]), (0x0320, [0x60])], x=[0x0310])
rows, _ = reach(p, 'b3.tsv')
expect('3 claims', claimed(rows), span(0x310, 0x312))
expect('3 target not claimed', 0x320 in claimed(rows), False)
expect('3 bad-path', pairs(rows, 'bad-path'), [])

# 3b. The same with no X flags, seed $0310: the JSR is not claimed, so its
#     unclaimed bytes are a bad-path row, and $0320 is still not traced.
p = build('b3b', ram=[(0x0310, [0x20, 0x20, 0x03, 0xFF]), (0x0320, [0x60])])
rows, _ = reach(p, 'b3b.tsv', '--seeds', seed_310)
expect('3b claims', claimed(rows), set())
expect('3b bad-path', [r for r in rows if r[0] == 'bad-path'], [('bad-path', 0x310, 0x312, '0313')])
expect('3b target', 0x320 in claimed(rows), False)

# 4. --keep-bad-paths: test 1 claims $0300-$0303 static, with no bad-path rows.
p = build('b4', ram=[(0x0300, [0xA9, 0x00, 0x85, 0x10, 0xFF])])
rows, _ = reach(p, 'b4.tsv', '--seeds', seed_300, '--keep-bad-paths')
expect('4 claims', pairs(rows, 'static'), [(0x300, 0x303)])
expect('4 bad-path', pairs(rows, 'bad-path'), [])
expect('4 bad-op', pairs(rows, 'bad-op'), [(0x304, 0x304)])

# 5. An X flag on a middle instruction (STA at $0302) splits the bad run: LDA
#    $0300-$0301 and NOP $0304 are two bad-path rows, both with note 0305.
p = build('b5', ram=[(0x0300, [0xA9, 0x00, 0x85, 0x10, 0xEA, 0xFF])], x=[0x0302])
rows, _ = reach(p, 'b5.tsv', '--seeds', seed_300)
expect('5 obs', pairs(rows, 'obs'), [(0x302, 0x303)])
expect('5 bad-path', [r for r in rows if r[0] == 'bad-path'],
       [('bad-path', 0x300, 0x301, '0305'), ('bad-path', 0x304, 0x304, '0305')])

# gaps.py --min-insns. Bank 2 holds two routines, $DC00 (one RTS, then text) and
# $DD00 (LDA #1; STA $0300; RTS, then text). The bank-2 bytes are not reached from
# main RAM, so each is only a candidate, with one reference from a JSR in claimed
# code at $0300 and $0303.
ROUTINE = [0xA9, 0x01, 0x8D, 0x00, 0x03, 0x60]
main = [(0x0300, [0x20, 0x00, 0xDC, 0x20, 0x00, 0xDD, 0x60])]
lc2 = [(0xDC00, [0x60] + list(b'HELLO123')), (0xDD00, ROUTINE + list(b'WORLD!!'))]
p = build('g', ram=main, lc2=lc2, x=[0x0300])
_, reach_file = reach(p, 'g.tsv')


def gaps(extra):
    cmd = [sys.executable, GAPS, '--image', p, '--reach', reach_file, *extra]
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode != 0:
        fail('gaps exit', result.stderr)
    lines = result.stdout.splitlines()
    if lines[0] != 'start\tend\tscore\trefs\tclaimed':
        fail('header', lines[0])
    rows = {}
    for line in lines[1:]:
        start, end, score, refs, mark = line.split('\t')
        rows[int(start, 16)] = (int(end, 16), int(score), int(refs), mark)
    return rows


# 6. Default (--min-insns 3): the one-RTS candidate at $DC00 has a reference but
#    one instruction, so it is listed and not claimed; $DD00 (three) is claimed.
rows = gaps([])
expect('6 one-RTS refs', rows[0xDC00][2], 1)
expect('6 one-RTS claimed', rows[0xDC00][3], 'no')
expect('6 routine claimed', rows[0xDD00][3], 'yes')
expect('6 routine end', rows[0xDD00][0], 0xDD05)

# 7. --min-insns 4: the routine has three instructions, so it is not claimed.
rows = gaps(['--min-insns', '4'])
expect('7 routine claimed', rows[0xDD00][3], 'no')

# 8. --min-insns 1: both are claimed (the old behaviour).
rows = gaps(['--min-insns', '1'])
expect('8 one-RTS claimed', rows[0xDC00][3], 'yes')
expect('8 routine claimed', rows[0xDD00][3], 'yes')

# 9. --min-insns 0 is refused.
result = subprocess.run([sys.executable, GAPS, '--image', p, '--reach', reach_file,
                         '--min-insns', '0'], capture_output=True, text=True)
expect('9 refused', result.returncode, 2)

print('reach bad paths: 7 cases; gaps --min-insns: 4 cases', file=sys.stderr)
T2
# --- T2 (end) ---

# --- T3: coverage --rebuild, new claim sources (begin) ---
# A synthetic disk d1 and one image. Track 0 only:
#   s00 boot (protected)        s01 text S1 (16 of 32 bytes)   s02 text S1 (rest, crosses)
#   s03-s05 record (200 x 2)    s06 refuted string             s07 sig, 8 bytes
#   s08 ptrtab table (image)    s09 rts-table (image)          s0A text, no claims
#   s0B text, no claims, no loads row (not read)
# Stale claim: an old claims.tsv row on s0B that no input has any more.
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T3' || fail "coverage --rebuild checks"
import hashlib
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
COVERAGE = os.path.join(re_dir, 'coverage.py')
kbdir = os.path.join(tmp, 'kb3')
work = os.path.join(tmp, 'work3')
os.makedirs(kbdir, exist_ok=True)
os.makedirs(work, exist_ok=True)


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what} {detail}')


def write(path, text):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


def tsv(header, rows):
    return '\n'.join(['\t'.join(header)] + ['\t'.join(r) for r in rows]) + '\n'


P = bytes(range(256))
Q = bytes((i * 37 + 11) & 0xFF for i in range(256))
disk = bytearray(143360)
for sector, data in ((8, P), (9, Q)):
    disk[sector * 256:sector * 256 + 256] = data
disk_path = os.path.join(tmp, 'd3.dsk')
with open(disk_path, 'wb') as f:
    f.write(disk)
sha = hashlib.sha256(bytes(disk)).hexdigest()

write(os.path.join(kbdir, 'disks.tsv'), tsv(
    ['disk', 'file', 'bytes', 'sha256', 'format'],
    [['d1', 'd3.dsk', '143360', sha, 'dsk-dos33']]))
write(os.path.join(kbdir, 'images.tsv'), tsv(
    ['image', 'main_hash', 'lc_hash', 'kind', 'first_recording', 'first_frame', 'seen'],
    [['Itest', '0' * 16, '0' * 16, '-', 'rec0', '1', '-']]))

loaded_sectors = ['00', '01', '02', '03', '04', '05', '06', '07', '08', '09', '0A']
write(os.path.join(kbdir, 'loads.tsv'), tsv(
    ['recording', 'frame', 'cycle', 'group', 'disk', 'track', 'sector', 'ram_lo', 'ram_hi',
     'bank', 'evidence'],
    [['rec0', '5', '100', 'L01', 'd1', '00', s, '-', '-', '-', 'loads.tsv']
     for s in loaded_sectors]))
sector_rows = [
    ['d1', '00', '00', '00', '-', '-', '-', 'boot', '-', 'inferred', 'loads.tsv boot sector'],
]
for s in range(1, 10):
    sector_rows.append(['d1', '00', f'{s:02X}', f'{s:02X}', '-', '-', '-', 'unread', '-', '-', '-'])
sector_rows.append(['d1', '00', '0A', '0A', '-', '-', '-', 'text', '-', 'inferred', 'claims.tsv'])
sector_rows.append(['d1', '00', '0B', '0B', '-', '-', '-', 'text', '-', 'inferred', 'claims.tsv'])
write(os.path.join(kbdir, 'sectors.tsv'), tsv(
    ['disk', 'track', 'sector', 'phys', 'offset', 'hash', 'fill', 'class', 'overlay',
     'confidence', 'evidence'], sector_rows))

write(os.path.join(kbdir, 'strings.tsv'), tsv(
    ['disk', 'track', 'sector', 'offset', 'length', 'format', 'text', 'confidence', 'evidence'], [
        ['d1', '00', '01', 'F0', '32', 'pascal', 'HELLO WORLD', 'inferred', 'textfind:pascal +cross'],
        ['d1', '00', '06', '00', '10', 'cstr', 'NOT TEXT', 'refuted', 'textfind:cstr'],
        # Downward strings: s0B F0.. runs into s0A 00-0F; s00 F8.. stops at the end of s00.
        ['d1', '00', '0B', 'F0', '32', 'list', 'A*B*C*', 'inferred',
         'textfind:list,items=3+crossdown'],
        ['d1', '00', '00', 'F8', '20', 'cstr', 'DOWN', 'inferred', 'textfind:cstr+crossdown']]))
write(os.path.join(kbdir, 'tables.tsv'), tsv(
    ['table', 'struct', 'disk', 'track', 'sector', 'offset', 'stride', 'count', 'ram',
     'confidence', 'evidence'], [
        ['modules', '-', 'd1', '00', '03', '80', '200', '2', '-', 'inferred', 'by hand']]))
write(os.path.join(kbdir, 'sigs.tsv'), tsv(
    ['sig', 'disk', 'track', 'sector', 'offset', 'length', 'detail'], [
        ['hgr-row', 'd1', '00', '07', '10', '8', 'y=00-07']]))

ram = bytearray(0x10000)
ram[0x1000:0x1100] = P
ram[0x1100:0x1200] = Q
ram[0x1400:0x1420] = bytes(range(0x41, 0x41 + 32))
acc = bytearray(0x10000)
prefix = os.path.join(work, 'Itest')
with open(prefix + '.ram', 'wb') as f:
    f.write(ram)
with open(prefix + '.lc', 'wb') as f:
    f.write(bytes(16384))
with open(prefix + '.acc', 'wb') as f:
    f.write(acc)
write(prefix + '.tables.tsv', tsv(['kind', 'start', 'end', 'note'], [
    ['table', '1000', '10FF', 'ptrtab words count=128 seeds=0'],
    ['table', '1100', '11FF', 'rts-table count=128']]))
write(prefix + '.strings.tsv', tsv(['region', 'start', 'end', 'style', 'text', 'read'], [
    ['main', '1400', '141F', 'high', 'NOT USED', '-']]))

CLAIMS_HEADER = ['disk', 'track', 'sector', 'start', 'end', 'kind', 'evidence']
STALE = ['d1', '00', '0B', '00', '0F', 'code-static', 'reach:1']
WANT_REBUILT = [
    ['d1', '00', '00', 'F8', 'FF', 'text', 'textfind:cstr'],
    ['d1', '00', '01', 'F0', 'FF', 'text', 'textfind:pascal'],
    ['d1', '00', '02', '00', '0F', 'text', 'textfind:pascal'],
    ['d1', '00', '03', '80', 'FF', 'record', 'tables:modules'],
    ['d1', '00', '04', '00', 'FF', 'record', 'tables:modules'],
    ['d1', '00', '05', '00', '0F', 'record', 'tables:modules'],
    ['d1', '00', '07', '10', '17', 'sig', 'sigscan:hgr-row'],
    ['d1', '00', '09', '00', 'FF', 'table', 'dispatch:1 rts-table'],
    ['d1', '00', '0A', '00', '0F', 'text', 'textfind:list'],
    ['d1', '00', '0B', 'F0', 'FF', 'text', 'textfind:list'],
]


def run(*args):
    result = subprocess.run([sys.executable, COVERAGE, *args], capture_output=True, text=True)
    if result.returncode != 0:
        fail('coverage exit', result.stderr)
    return result.stdout


def read(name):
    with open(os.path.join(kbdir, name), encoding='utf-8') as f:
        return f.read()


def claims_rows():
    lines = read('claims.tsv').splitlines()
    if lines[0] != '\t'.join(CLAIMS_HEADER):
        fail('claims.tsv header', lines[0])
    return [line.split('\t') for line in lines[1:]]


def collect(*extra):
    return run('collect', '--kb', kbdir, '--work', work, *extra, 'd1=' + disk_path)


# The old claims.tsv has the stale row; without --rebuild it stays.
write(os.path.join(kbdir, 'claims.tsv'), tsv(CLAIMS_HEADER, [STALE]))
out = collect()
if out.strip() != ('collect: 1 images, 256 projected bytes, 0 unprojected claimed bytes, '
                '0 transformed bytes'):
    fail('collect summary', out)
if STALE not in claims_rows():
    fail('stale row dropped without --rebuild', claims_rows())
if ['d1', '00', '09', '00', 'FF', 'table', 'dispatch:1 rts-table'] not in claims_rows():
    fail('rts-table claim missing', claims_rows())
if any('datafind' in row[6] or 'ptrtab' in row[6] for row in claims_rows()):
    fail('image strings or ptrtab row claimed', claims_rows())
if any(row[1:5] == ['00', '08', '00', 'FF'] for row in claims_rows()):
    fail('ptrtab sector s08 claimed', claims_rows())

# --rebuild writes the claims from this run's inputs only.
out = collect('--rebuild')
if claims_rows() != WANT_REBUILT:
    fail('claims.tsv after --rebuild', read('claims.tsv'))
first_claims = read('claims.tsv')
first_access = read('access.tsv')
collect('--rebuild')
if read('claims.tsv') != first_claims or read('access.tsv') != first_access:
    fail('collect --rebuild is not idempotent')
collect()
if read('claims.tsv') != first_claims:
    fail('collect without --rebuild changes the rebuilt claims')

# classify: without --rebuild, only the sectors with 64 or more claimed bytes change.
sectors_before = read('sectors.tsv')
out = run('classify', '--kb', kbdir)
if out.strip() != 'classify: 3 sectors changed':
    fail('classify summary', out)


def sector_rows():
    return {line.split('\t')[2]: line.split('\t') for line in read('sectors.tsv').splitlines()[1:]}


rows = sector_rows()
for sector, want in (('03', ('data', 'inferred')), ('04', ('data', 'inferred')),
                     ('09', ('data', 'inferred')), ('0A', ('text', 'inferred')),
                     ('01', ('unread', '-'))):
    if (rows[sector][7], rows[sector][9]) != want:
        fail(f'classify s{sector} without --rebuild', (rows[sector][7], rows[sector][9]))

# classify --rebuild: a tool-owned sector with fewer than 64 claimed bytes and a loads row
# goes back to loaded; the boot sector and a sector without a loads row do not change.
out = run('classify', '--kb', kbdir, '--rebuild')
if out.strip() != 'classify: 7 sectors changed':
    fail('classify --rebuild summary', out)
rows = sector_rows()
want_classes = {
    '00': ('boot', 'inferred', 'loads.tsv boot sector'),
    '01': ('loaded', 'observed', 'loads.tsv'),
    '02': ('loaded', 'observed', 'loads.tsv'),
    '03': ('data', 'inferred', 'claims.tsv'),
    '04': ('data', 'inferred', 'claims.tsv'),
    '05': ('loaded', 'observed', 'loads.tsv'),
    '06': ('loaded', 'observed', 'loads.tsv'),
    '07': ('loaded', 'observed', 'loads.tsv'),
    '08': ('loaded', 'observed', 'loads.tsv'),
    '09': ('data', 'inferred', 'claims.tsv'),
    '0A': ('loaded', 'observed', 'loads.tsv'),
    '0B': ('text', 'inferred', 'claims.tsv'),
}
for sector, want in want_classes.items():
    got = (rows[sector][7], rows[sector][9], rows[sector][10])
    if got != want:
        fail(f'classify --rebuild s{sector}', got)
if run('classify', '--kb', kbdir, '--rebuild').strip() != 'classify: 0 sectors changed':
    fail('classify --rebuild is not idempotent')

# report: the read non-uniform sectors are the eleven loads rows (s00-s0A).
# text 32 (s01, s02) + 16 (s0A, the end of a +crossdown string that starts in s0B) + 8 (s00,
# a +crossdown string that stops at the end of sector 0; the 12 bytes past it are not claimed);
# record 400 (s03-s05); sig 8 (s07); table 256 (s09): data 664.
out = run('report', '--kb', kbdir)
want = 'd1: read_nonuniform=2816 claimed=720 code=0 oplist=0 data=664 text=56 record=400 sig=8 unclaimed=2096'
if out.strip() != want:
    fail('report line', out)

print('coverage --rebuild: 7 checks, +crossdown', file=sys.stderr)
T3

# --- T3 (end) ---

# --- T4: transforms (begin) ---
# A stream of 512 bytes stored on a synthetic disk d1 with the even bytes XORed with a
# counter (kind xor-even-counter, k=03,L=04). The encoder below is written
# independently of provenance.py: it builds the counter list by nested loops.
# The first 12 values of k, worked out by hand (k=3 and L=4 start; after k=4 the
# next k would be 5 > L, so k restarts at 1 and L becomes 5; after k=5, k=1 and
# L=6): 3, 4, 1, 2, 3, 4, 5, 1, 2, 3, 4, 5. Even stream offsets 0, 2, 4, ... get
# them in that order; odd offsets are copied.
# The source sectors are given in stream order d1:00:05 then d1:00:04, so stream
# offset $101 (second chunk, offset 01) is byte 01 of source sector 04. An image
# holds the plain stream at $2000 and an X flag at $2101: access.tsv must get a row
# on sector 04, offset 01 (the second source sector), and no other row.
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T4' || fail "transform checks"
import hashlib
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
sys.path.insert(0, re_dir)
import provenance

COVERAGE = os.path.join(re_dir, 'coverage.py')
kbdir = os.path.join(tmp, 'kb4')
work = os.path.join(tmp, 'work4')
os.makedirs(kbdir, exist_ok=True)
os.makedirs(work, exist_ok=True)


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what} {detail}')


def write(path, text):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


def tsv(header, rows):
    return '\n'.join(['\t'.join(header)] + ['\t'.join(r) for r in rows]) + '\n'


def counters(k, limit, count):
    out = []
    while len(out) < count:
        while k <= limit and len(out) < count:
            out.append(k)
            k += 1
        k = 1
        limit += 1
    return out


def encode(plain, k, limit):
    values = counters(k, limit, (len(plain) + 1) // 2)
    out = bytearray(plain)
    for n, value in enumerate(values):
        out[2 * n] ^= value
    return bytes(out)


if counters(3, 4, 12) != [3, 4, 1, 2, 3, 4, 5, 1, 2, 3, 4, 5]:
    fail('hand-written counter list', counters(3, 4, 12))

plain = bytes((i * 29 + (i >> 3) * 7 + 5) & 0xFF for i in range(512))
coded = encode(plain, 3, 4)
if coded[0] != plain[0] ^ 3 or coded[1] != plain[1] or coded[2] != plain[2] ^ 4 or \
        coded[4] != plain[4] ^ 1:
    fail('independent encoder')

disk = bytearray(143360)
disk[5 * 256:5 * 256 + 256] = coded[:256]
disk[4 * 256:4 * 256 + 256] = coded[256:]
disk_path = os.path.join(tmp, 'd4.dsk')
with open(disk_path, 'wb') as f:
    f.write(disk)
sha = hashlib.sha256(bytes(disk)).hexdigest()

write(os.path.join(kbdir, 'disks.tsv'), tsv(
    ['disk', 'file', 'bytes', 'sha256', 'format'],
    [['d1', 'd4.dsk', '143360', sha, 'dsk-dos33']]))
write(os.path.join(kbdir, 'images.tsv'), tsv(
    ['image', 'main_hash', 'lc_hash', 'kind', 'first_recording', 'first_frame', 'seen'],
    [['Itest', '0' * 16, '0' * 16, '-', 'rec0', '1', '-']]))
TRANSFORMS = ['transform', 'kind', 'sources', 'ram_lo', 'params', 'evidence']
write(os.path.join(kbdir, 'transforms.tsv'), tsv(TRANSFORMS, [
    ['t2000', 'xor-even-counter', 'd1:00:05,d1:00:04', '2000', 'k=03,L=04', 'test']]))

chunks = provenance.derived_sectors(kbdir, {'d1': bytes(disk)})
if [c.data for c in chunks] != [plain[:256], plain[256:]]:
    fail('derived_sectors does not return the plain bytes')
if [c.source for c in chunks] != [('d1', 0, 5), ('d1', 0, 4)]:
    fail('derived_sectors sources', [c.source for c in chunks])

ram = bytearray(0x10000)
ram[0x2000:0x2200] = plain
acc = bytearray(0x10000)
acc[0x2101] = 1
prefix = os.path.join(work, 'Itest')
with open(prefix + '.ram', 'wb') as f:
    f.write(ram)
with open(prefix + '.lc', 'wb') as f:
    f.write(bytes(16384))
with open(prefix + '.acc', 'wb') as f:
    f.write(acc)


def collect():
    return subprocess.run([sys.executable, COVERAGE, 'collect', '--kb', kbdir, '--work', work,
                           '--rebuild', 'd1=' + disk_path], capture_output=True, text=True)


result = collect()
if result.returncode != 0:
    fail('collect exit', result.stderr)
if result.stdout.strip() != ('collect: 1 images, 0 projected bytes, 0 unprojected claimed '
                             'bytes, 1 transformed bytes'):
    fail('collect summary', result.stdout)
with open(os.path.join(kbdir, 'access.tsv'), encoding='utf-8') as f:
    lines = f.read().splitlines()
if lines[1:] != ['d1\t00\t04\t01\t01\tX\tP2:1']:
    fail('access.tsv rows', lines)

write(os.path.join(kbdir, 'transforms.tsv'), tsv(TRANSFORMS, [
    ['t2000', 'rot13', 'd1:00:05,d1:00:04', '2000', 'k=03,L=04', 'test']]))
result = collect()
if result.returncode != 2 or 'rot13' not in result.stderr:
    fail('unknown kind', (result.returncode, result.stderr))

print('transforms: 5 checks', file=sys.stderr)
T4
# --- T4 (end) ---

# --- T5: textfind (begin) ---
tf="$re/textfind.py"
kbt="$re/kb.py"
tfdir="$tmp/t5"
mkdir "$tfdir"

# Synthetic track 0 of disk x, filled with $00; each string placed by hand.
python3 - "$tfdir" <<'PYEOF'
import sys
out = sys.argv[1]
size = 143360
d = bytearray(size)

def put(off, data):
    d[off:off + len(data)] = bytes(data)

def hi(s):
    return bytes(ord(c) | 0x80 for c in s)

put(0x100, b'Ab..*Cd..*Ef*Gh*')                 # list, 4 items
put(0x120, bytes([12]) + b'Hello, World')        # pascal (length byte 12)
put(0x140, bytes([3]) + b'Hel' + b'lo world' + b'\xff')  # pascal fails (3 chars); lo finds the text
put(0x160, hi('NO LANGUAGE CARD'))               # hi
put(0x180, b'PRINT I' + bytes([0xD4]))           # hiend (last character has bit 7); 8 chars, a space
put(0x1A0, b'Logistics' + bytes([0]))            # cstr
put(0x1C0, b'Press any key to start' + b'\xff')  # lo ($FF ends it: $00 would make cstr)
put(0x1E0, b'dddddd')                            # fails the repeat rule
put(0x1F0, b'd\x00d\x00d\x00')                   # $64 $00 pairs
put(0x200, bytes([0xA9, 0x80, 0x8D, 0x80, 0xC0, 0xE0]))  # 6502 bytes, bit 7 set
put(0x210, b' ' * 8)                             # run of spaces
put(0x220, bytes([4]) + b'Moon')                 # pascal, kept
put(0x230, bytes([4]) + b'Tons')                 # pascal, kept
put(0x240, bytes([11]) + b'ShuttlePort')         # pascal, kept
put(0x260, hi('jjNl'))                          # hi: no vowel in a 3-letter run
put(0x270, hi('Px)U'))                          # hi: no 3-letter word
put(0x280, hi('ptIIp'))                         # hi: run ptIIp is not a case pattern
put(0x290, hi('gIFP'))                          # hi: run gIFP is not a case pattern
put(0x2A0, hi('UPtj='))                         # hi: run UPtj is not a case pattern
put(0x2B0, hi('DJeK0c%Z'))                      # hi: run DJeK is not a case pattern
put(0x2C0, bytes([8]) + b'The Moon')            # pascal, kept (Capitalized runs)
put(0x2E0, bytes([18]) + b'RESET SLOT & DRIVE') # pascal, kept (all-caps runs)
SENT = b'Some men met McDONALD at the old barn by'
assert len(SENT) == 40
put(0x320, bytes([40]) + SENT)                  # pascal, kept: one odd run in 40 chars
put(0x500, bytes([0xFB, 0xC9, 0xAA, 0xD0, 0xF2, 0xA0]))  # {I*Pr  (high bit): has {
put(0x3F8, bytes([9]) + b'Trade Now')            # pascal crossing sector 3 into sector 4
# T18b: hi, hiend and lo need 8 characters and a space between letters or two words.
put(0x520, hi('HELLO'))                          # hi, 5 characters: not reported
put(0x530, hi('HI THERE'))                       # hi, 8 characters with a space: reported
put(0x540, b'Moon.Base' + b'\xff')               # lo, two words and no space: reported
put(0x550, b'Planet' + b'\xff')                  # lo, 6 letters: not reported
put(0x560, b'Planetary' + b'\xff')               # lo, one word of 9 letters, no space: not reported
put(0x570, b'on ' + bytes([5]) + b'Tools end' + b'\xff')  # length byte 5 inside text: no pascal; lo
put(0x590, b'ab ' + bytes([5]) + b'Tools' + bytes([0]))  # text before, $00 after: pascal 'Tools'
put(0x5A0, b'HELL' + bytes([0xCF]))              # hiend, 5 characters: not reported
open(out + '/x.dsk', 'wb').write(bytes(d))
open(out + '/y.dsk', 'wb').write(bytes(size))
PYEOF

"$kbt" init --kb "$tfdir/kb" x="$tfdir/x.dsk" y="$tfdir/y.dsk" >/dev/null

# scan writes nothing and prints the rows; y (all $00) gives none.
"$tf" scan --kb "$tfdir/kb" x="$tfdir/x.dsk" y="$tfdir/y.dsk" >"$tfdir/scan.out" \
  || fail "scan exited $?"
[ ! -e "$tfdir/kb/strings.tsv" ] || fail "scan wrote strings.tsv"

want_rows=$'x\t00\t01\t00\t16\tlist\tAb..*Cd..*Ef*Gh*\tinferred\ttextfind:list,items=4\n'\
$'x\t00\t01\t20\t13\tpascal\tHello, World\tinferred\ttextfind:pascal\n'\
$'x\t00\t01\t41\t11\tlo\tHello world\tinferred\ttextfind:lo\n'\
$'x\t00\t01\t60\t16\thi\tNO LANGUAGE CARD\tinferred\ttextfind:hi\n'\
$'x\t00\t01\t80\t8\thiend\tPRINT IT\tinferred\ttextfind:hiend\n'\
$'x\t00\t01\tA0\t10\tcstr\tLogistics\tinferred\ttextfind:cstr\n'\
$'x\t00\t01\tC0\t22\tlo\tPress any key to start\tinferred\ttextfind:lo\n'\
$'x\t00\t02\t20\t5\tpascal\tMoon\tinferred\ttextfind:pascal\n'\
$'x\t00\t02\t30\t5\tpascal\tTons\tinferred\ttextfind:pascal\n'\
$'x\t00\t02\t40\t12\tpascal\tShuttlePort\tinferred\ttextfind:pascal\n'\
$'x\t00\t02\tC0\t9\tpascal\tThe Moon\tinferred\ttextfind:pascal\n'\
$'x\t00\t02\tE0\t19\tpascal\tRESET SLOT & DRIVE\tinferred\ttextfind:pascal\n'\
$'x\t00\t03\t20\t41\tpascal\tSome men met McDONALD at the old barn by\tinferred\ttextfind:pascal\n'\
$'x\t00\t03\tF8\t10\tpascal\tTrade Now\tinferred\ttextfind:pascal+cross\n'\
$'x\t00\t05\t30\t8\thi\tHI THERE\tinferred\ttextfind:hi\n'\
$'x\t00\t05\t40\t9\tlo\tMoon.Base\tinferred\ttextfind:lo\n'\
$'x\t00\t05\t74\t9\tlo\tTools end\tinferred\ttextfind:lo\n'\
$'x\t00\t05\t93\t6\tpascal\tTools\tinferred\ttextfind:pascal'
got_rows=$(cat "$tfdir/scan.out")
[ "$got_rows" = "$want_rows" ] || fail "textfind scan rows differ: got [$got_rows]"

# write twice: the second write adds nothing and the file is unchanged.
"$tf" write --kb "$tfdir/kb" x="$tfdir/x.dsk" y="$tfdir/y.dsk" >"$tfdir/w1.out" \
  || fail "write exited $?"
grep -q '^textfind: 18 strings found, 18 added, 0 kept, 0 retired$' "$tfdir/w1.out" \
  || fail "first write said: $(cat "$tfdir/w1.out")"
cp "$tfdir/kb/strings.tsv" "$tfdir/strings1.tsv"
"$tf" write --kb "$tfdir/kb" x="$tfdir/x.dsk" y="$tfdir/y.dsk" >"$tfdir/w2.out" \
  || fail "second write exited $?"
grep -q '^textfind: 18 strings found, 0 added, 18 kept, 0 retired$' "$tfdir/w2.out" \
  || fail "second write said: $(cat "$tfdir/w2.out")"
cmp -s "$tfdir/strings1.tsv" "$tfdir/kb/strings.tsv" || fail "second write changed strings.tsv"
[ "$(head -n 1 "$tfdir/kb/strings.tsv")" = $'disk\ttrack\tsector\toffset\tlength\tformat\ttext\tconfidence\tevidence' ] \
  || fail "strings.tsv header is wrong"

# A confidence changed by hand to refuted stays refuted through a write.
sed -i 's/\tpascal\tTrade Now\tinferred\t/\tpascal\tTrade Now\trefuted\t/' "$tfdir/kb/strings.tsv"
grep -q $'\trefuted\t' "$tfdir/kb/strings.tsv" || fail "test could not set refuted"
"$tf" write --kb "$tfdir/kb" x="$tfdir/x.dsk" y="$tfdir/y.dsk" >/dev/null || fail "write after refuted exited $?"
grep -q $'^x\t00\t03\tF8\t10\tpascal\tTrade Now\trefuted\t' "$tfdir/kb/strings.tsv" \
  || fail "refuted row did not stay refuted"

# An image that is not the one disks.tsv describes is refused (exit 2).
set +e; "$tf" scan --kb "$tfdir/kb" x="$tfdir/y.dsk" y="$tfdir/y.dsk" >/dev/null 2>&1; rc=$?; set -e
[ "$rc" -eq 2 ] || fail "scan with the wrong image exited $rc, expected 2"
# T18b: write retires an old textfind row this run does not produce; a row a person
# marked (observed, refuted) or wrote by hand (evidence not textfind:) is never touched.
cat >>"$tfdir/kb/strings.tsv" <<'EOF'
x	00	06	00	14	lo	Gone away for now	inferred	textfind:lo
x	00	06	20	14	lo	Seen on screen ok	observed	textfind:lo
x	00	06	40	14	lo	Looked at by hand	refuted	textfind:lo
x	00	06	60	14	lo	Written by hand ok	inferred	hand:T18
EOF
"$tf" write --kb "$tfdir/kb" x="$tfdir/x.dsk" y="$tfdir/y.dsk" >"$tfdir/w3.out" \
  || fail "write with an old row exited $?"
grep -q '^textfind: 18 strings found, 0 added, 22 kept, 1 retired$' "$tfdir/w3.out" \
  || fail "write with an old row said: $(cat "$tfdir/w3.out")"
grep -q $'^x\t00\t06\t00\t14\tlo\tGone away for now\trefuted\ttextfind:lo,retired$' "$tfdir/kb/strings.tsv" \
  || fail "old row was not retired"
grep -q $'^x\t00\t06\t20\t14\tlo\tSeen on screen ok\tobserved\ttextfind:lo$' "$tfdir/kb/strings.tsv" \
  || fail "observed row was changed"
grep -q $'^x\t00\t06\t40\t14\tlo\tLooked at by hand\trefuted\ttextfind:lo$' "$tfdir/kb/strings.tsv" \
  || fail "refuted row was changed"
grep -q $'^x\t00\t06\t60\t14\tlo\tWritten by hand ok\tinferred\thand:T18$' "$tfdir/kb/strings.tsv" \
  || fail "hand row was changed"
cp "$tfdir/kb/strings.tsv" "$tfdir/strings3.tsv"
"$tf" write --kb "$tfdir/kb" x="$tfdir/x.dsk" y="$tfdir/y.dsk" >"$tfdir/w4.out" \
  || fail "write after retiring exited $?"
grep -q '^textfind: 18 strings found, 0 added, 22 kept, 0 retired$' "$tfdir/w4.out" \
  || fail "write after retiring said: $(cat "$tfdir/w4.out")"
cmp -s "$tfdir/strings3.tsv" "$tfdir/kb/strings.tsv" || fail "write after retiring changed strings.tsv"

# T18b: --loads. Disk z. Track 1 loads downward (sector 7 at $B800, sector 6 at $B900):
# a list that runs from sector 7 into sector 6 is one row with +crossdown. Track 2 has a
# string in a sector that is a source of a transform: skipped. Track 3 loads upward
# (a row without an address is ignored): a pascal string crossing 5 into 6 stays +cross.
python3 - "$tfdir" <<'PYEOF'
import sys
out = sys.argv[1]
d = bytearray(143360)
LIST = b'Open..*Close*Save*Quit*Load*'
t1 = 1 * 4096
d[t1 + 7 * 256 + 0xF8:t1 + 7 * 256 + 0x100] = LIST[:8]
d[t1 + 6 * 256:t1 + 6 * 256 + len(LIST) - 8] = LIST[8:]
t2 = 2 * 4096
d[t2 + 3 * 256 + 0x10:t2 + 3 * 256 + 0x10 + 23] = b'Press any key to start' + b'\xff'
t3 = 3 * 4096
d[t3 + 5 * 256 + 0xF8:t3 + 5 * 256 + 0x102] = bytes([9]) + b'Trade Now'
open(out + '/z.dsk', 'wb').write(bytes(d))
PYEOF
"$kbt" init --kb "$tfdir/kbz" z="$tfdir/z.dsk" >/dev/null
printf 'recording\tframe\tcycle\tgroup\tdisk\ttrack\tsector\tram_lo\tram_hi\tbank\tevidence\n' >"$tfdir/kbz/loads.tsv"
for row in 'z	01	07	B800	B8FF' 'z	01	06	B900	B9FF' 'z	03	05	4000	40FF' \
           'z	03	06	4100	41FF' 'z	03	09	-	-'; do
  IFS=$'\t' read -r dk tr sc lo hi <<<"$row"
  printf 'r\t1\t1\tL01\t%s\t%s\t%s\t%s\t%s\tmain\tsnap:1\n' "$dk" "$tr" "$sc" "$lo" "$hi" >>"$tfdir/kbz/loads.tsv"
done
printf 'transform\tkind\tsources\tram_lo\tparams\tevidence\nt1\txor-even-counter\tz:02:04,z:02:03\t9600\tk=1F,L=27\tsynthetic\n' \
  >"$tfdir/kbz/transforms.tsv"

"$tf" scan --kb "$tfdir/kbz" z="$tfdir/z.dsk" >"$tfdir/zscan0.out" || fail "scan z exited $?"
want_z0=$'z\t01\t06\t00\t20\tlist\tlose*Save*Quit*Load*\tinferred\ttextfind:list,items=4\n'\
$'z\t01\t07\tF8\t9\tcstr\tOpen..*C\tinferred\ttextfind:cstr+cross\n'\
$'z\t02\t03\t10\t22\tlo\tPress any key to start\tinferred\ttextfind:lo\n'\
$'z\t03\t05\tF8\t10\tpascal\tTrade Now\tinferred\ttextfind:pascal+cross'
[ "$(cat "$tfdir/zscan0.out")" = "$want_z0" ] || fail "scan z without --loads: $(cat "$tfdir/zscan0.out")"

"$tf" scan --kb "$tfdir/kbz" --loads z="$tfdir/z.dsk" >"$tfdir/zscan1.out" || fail "scan --loads exited $?"
want_z1=$'z\t01\t07\tF8\t28\tlist\tOpen..*Close*Save*Quit*Load*\tinferred\ttextfind:list,items=5+crossdown\n'\
$'z\t03\t05\tF8\t10\tpascal\tTrade Now\tinferred\ttextfind:pascal+cross'
[ "$(cat "$tfdir/zscan1.out")" = "$want_z1" ] || fail "scan z with --loads: $(cat "$tfdir/zscan1.out")"

"$tf" write --kb "$tfdir/kbz" --loads z="$tfdir/z.dsk" >"$tfdir/zw.out" || fail "write --loads exited $?"
grep -q '^textfind: 2 strings found, 2 added, 0 kept, 0 retired$' "$tfdir/zw.out" \
  || fail "write --loads said: $(cat "$tfdir/zw.out")"
# coverage.py collect claims both parts: sector 7 F8-FF, then sector 6 00-13 (20 bytes).
mkdir "$tfdir/zwork"
python3 "$re/coverage.py" collect --kb "$tfdir/kbz" --work "$tfdir/zwork" --rebuild \
  z="$tfdir/z.dsk" >/dev/null || fail "collect on the --loads strings exited $?"
grep -q $'^z\t01\t07\tF8\tFF\ttext\ttextfind:list$' "$tfdir/kbz/claims.tsv" \
  || fail "no claim on the sector 7 part of the +crossdown list"
grep -q $'^z\t01\t06\t00\t13\ttext\ttextfind:list$' "$tfdir/kbz/claims.tsv" \
  || fail "no claim on the sector 6 part of the +crossdown list"
grep -q $'^z\t03\t05\tF8\tFF\ttext\ttextfind:pascal$' "$tfdir/kbz/claims.tsv" \
  || fail "no claim on the sector 5 part of the +cross string"
grep -q $'^z\t03\t06\t00\t01\ttext\ttextfind:pascal$' "$tfdir/kbz/claims.tsv" \
  || fail "no claim on the sector 6 part of the +cross string"
"$tf" write --kb "$tfdir/kbz" --loads z="$tfdir/z.dsk" >"$tfdir/zw2.out" || fail "second write --loads exited $?"
grep -q '^textfind: 2 strings found, 0 added, 2 kept, 0 retired$' "$tfdir/zw2.out" \
  || fail "second write --loads said: $(cat "$tfdir/zw2.out")"
# --- T5 (end) ---

# --- T6: sigscan (begin) ---
sig6="$re/sigscan.py"
s6="$tmp/t6"
mkdir -p "$s6"
python3 - "$s6" <<'PY'
import random
import sys

out = sys.argv[1]
size = 143360


def hr(y, base):
    return base + (y & 7) * 0x400 + ((y >> 3) & 7) * 0x80 + (y >> 6) * 0x28


def tr(r):
    return 0x400 + (r & 7) * 0x80 + (r >> 3) * 0x28


write = bytes.fromhex(
    '96 97 9A 9B 9D 9E 9F A6 A7 AB AC AD AE AF B2 B3 B4 B5 B6 B7 B9 BA BB BC BD BE BF '
    'CB CD CE CF D3 D6 D7 D9 DA DB DC DD DE DF E5 E6 E7 E9 EA EB EC ED EE EF F2 F3 F4 '
    'F5 F6 F7 F9 FA FB FC FD FE FF')
rng = random.Random(6)
window = bytearray(rng.randrange(256) for _ in range(106))
for i, v in enumerate(write):
    window[v - 0x96] = i
pow10_be = b''.join(w.to_bytes(2, 'big') for w in (10000, 1000, 100, 10, 1))

# (file offset, bytes, sig, length, detail); sig None means nothing is expected.
items = [
    (0x0100, bytes(hr(y, 0x2000) >> 8 for y in range(128)), 'hgr-hi-p1', 128, 'y=00-7F'),
    (0x0400, bytes(hr(y, 0x2000) & 0xFF for y in range(192)), 'hgr-lo', 192, 'y=00-BF'),
    (0x0600, bytes(tr(r) & 0xFF for r in range(24)), 'text-lo', 24, 'r=00-17'),
    (0x0800, bytes((2 * x) // 7 for x in range(101)), 'div7x2', 101, 'x=00-64'),
    (0x0A00, bytes([0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x40]), 'mask7', 7, '-'),
    (0x0C00, write, 'nib62-write', 64, '-'),
    (0x1000, bytes(window), 'nib62-read', 106, '-'),
    (0x1200, pow10_be, 'pow10-be', 10, 'desc'),
    (0x1400, bytes(hr(y, 0x2000) >> 8 for y in range(31)), None, 0, None),
]

disk = bytearray(b'\xff' * size)
for at, data, _sig, _length, _detail in items:
    disk[at:at + len(data)] = data
with open(out + '/disk.dsk', 'wb') as f:
    f.write(bytes(disk))

rows = []
for at, _data, sig, length, detail in items:
    if sig is None:
        continue
    track, rest = divmod(at, 4096)
    sector, offset = divmod(rest, 256)
    rows.append((at, f'{sig}\td1\t{track:02X}\t{sector:02X}\t{offset:02X}\t{length}\t{detail}'))
rows.sort()
with open(out + '/expected.tsv', 'w') as f:
    f.write('sig\tdisk\ttrack\tsector\toffset\tlength\tdetail\n')
    for _at, line in rows:
        f.write(line + '\n')

noise = random.Random(7)
with open(out + '/random.dsk', 'wb') as f:
    f.write(bytes(noise.randrange(256) for _ in range(size)))

ram = bytearray(b'\xff' * 0x10000)
ram[0x0400:0x0400 + 24] = bytes(tr(r) & 0xFF for r in range(24))
lc = bytearray(b'\xff' * 0x4000)
lc[0x1100:0x1100 + 64] = write
lc[0x2100:0x2100 + 106] = window
with open(out + '/img.ram', 'wb') as f:
    f.write(bytes(ram))
with open(out + '/img.lc', 'wb') as f:
    f.write(bytes(lc))
with open(out + '/expected-image.tsv', 'w') as f:
    f.write('sig\tregion\taddr\tlength\tdetail\n')
    f.write('text-lo\tmain\t0400\t24\tr=00-17\n')
    f.write('nib62-write\tlc2\tD100\t64\t-\n')
    f.write('nib62-read\thi\tE100\t106\t-\n')
PY

kb6="$s6/kb"
python3 "$re/kb.py" init --kb "$kb6" d1="$s6/disk.dsk" >/dev/null
"$sig6" disks --kb "$kb6" d1="$s6/disk.dsk" > "$s6/got.tsv" \
  || fail "sigscan disks on the synthetic disk exited with an error"
diff "$s6/expected.tsv" "$s6/got.tsv" >"$s6/diff.txt" \
  || fail "synthetic disk rows differ: $(cat "$s6/diff.txt")"

kbr="$s6/kbr"
python3 "$re/kb.py" init --kb "$kbr" d1="$s6/random.dsk" >/dev/null
"$sig6" disks --kb "$kbr" d1="$s6/random.dsk" > "$s6/random.tsv"
[ "$(wc -l < "$s6/random.tsv")" -eq 1 ] || fail "random bytes gave signature rows: $(cat "$s6/random.tsv")"

"$sig6" image --image "$s6/img" > "$s6/image.tsv" || fail "sigscan image exited with an error"
diff "$s6/expected-image.tsv" "$s6/image.tsv" >"$s6/diff.txt" \
  || fail "image rows differ: $(cat "$s6/diff.txt")"

kbd="$s6/kbdos"
python3 "$re/kb.py" init --kb "$kbd" dos="$dsk/dos33.dsk" >/dev/null
"$sig6" disks --kb "$kbd" dos="$dsk/dos33.dsk" > "$s6/dos.tsv"
awk -F'\t' '$1=="nib62-write" && $2=="dos" && $3=="00" && $4=="04" && $5=="29" && $6=="64"' \
  "$s6/dos.tsv" | grep -q . || fail "dos33.dsk: no nib62-write at T00 S04 offset 29"
awk -F'\t' '$1=="nib62-read" && $2=="dos" && $3=="00" && $4=="04" && $5=="96" && $6=="106"' \
  "$s6/dos.tsv" | grep -q . || fail "dos33.dsk: no nib62-read at T00 S04 offset 96"
"$sig6" disks --kb "$kbd" dos="$dsk/dos33.dsk" --out "$s6/dos-out.tsv"
cmp -s "$s6/dos.tsv" "$s6/dos-out.tsv" || fail "--out gives different rows than stdout"
# --- T6 (end) ---

# --- T7: valsearch (begin) ---
vs="$re/valsearch.py"

# Synthetic images: d1 has records, fields and tables on noise; r is pure noise;
# snap holds one record set in main memory.
python3 - "$tmp" <<'PY'
import random
import sys

out = sys.argv[1]
size = 143360


def put(buf, offset, data):
    buf[offset:offset + len(data)] = data


def be16(value):
    return (value & 0xFFFF).to_bytes(2, 'big')


rng = random.Random(20261215)
d1 = bytearray(rng.randbytes(size))
for i, value in enumerate([600, 300, 260]):       # 64-byte records, be16 at $1E
    put(d1, 0x1000 + 64 * i + 0x1E, be16(value))
for i, value in enumerate([600, 300, 261]):       # third value differs
    put(d1, 0x5000 + 64 * i + 0x1E, be16(value))
put(d1, 0x2010, bytes([0x64, 0xEC, 0xF6]))        # s8: 100, -20, -10
put(d1, 0x3020, bytes([0x58, 0x2C, 0x04]))        # split: low bytes of 600, 300, 260
put(d1, 0x3100, bytes([0x02, 0x01, 0x01]))        # split: high bytes
put(d1, 0x4010, bytes([0x12, 0x34]))              # bcd 1234
put(d1, 0x4020, bytes([0x45]))                    # bcd 45
open(out + '/d1.dsk', 'wb').write(bytes(d1))
open(out + '/rand.dsk', 'wb').write(random.Random(7).randbytes(size))

snap_ram = bytearray(random.Random(8).randbytes(0x10000))
for i, value in enumerate([600, 300, 260]):
    put(snap_ram, 0x1000 + 64 * i + 0x1E, be16(value))
open(out + '/snap.ram', 'wb').write(bytes(snap_ram))
open(out + '/snap.lc', 'wb').write(random.Random(9).randbytes(0x4000))
PY

"$re/kb.py" init --kb "$tmp/kb" d1="$tmp/d1.dsk" >/dev/null
"$re/kb.py" init --kb "$tmp/kbr" r="$tmp/rand.dsk" >/dev/null

has_row() {
  grep -Fxq -- "$(printf '%s\t%s\t%s\t%s\t%s' "$@")" "$tmp/out"
}

# be16 at $1E of 64-byte records: 600, 300, 260 at stride 64; scale 10 finds 60, 30, 26.
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 600,300,260 --enc be16 --scale 1 \
  >"$tmp/out" 2>"$tmp/err" || fail "be16 search exited $?: $(cat "$tmp/err")"
has_row be16 1 d1:01:00:1E 64 3 || fail "be16 600,300,260 not at d1:01:00:1E stride 64: $(cat "$tmp/out")"

"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 60,30,26 --enc be16 --scale 10 \
  >"$tmp/out" 2>"$tmp/err" || fail "be16 scale 10 search exited $?"
has_row be16 10 d1:01:00:1E 64 3 || fail "be16 60,30,26 scale 10 not at d1:01:00:1E: $(cat "$tmp/out")"

# Signed bytes 64 EC F6 are 100, -20, -10 at stride 1.
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 100,-20,-10 --enc s8 \
  >"$tmp/out" 2>"$tmp/err" || fail "s8 search exited $?"
has_row s8 1 d1:02:00:10 1 3 || fail "s8 100,-20,-10 not at d1:02:00:10: $(cat "$tmp/out")"

# Split table: low bytes at p, high bytes at q = p + 224.
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 600,300,260 --enc split \
  >"$tmp/out" 2>"$tmp/err" || fail "split search exited $?"
has_row split 1 d1:03:00:20 224 3 || fail "split 600,300,260 not at d1:03:00:20 stride 224: $(cat "$tmp/out")"

# BCD: 1234 is 12 34, and 45 is 45, 16 bytes on.
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 1234,45 --enc bcd --scale 1 \
  >"$tmp/out" 2>"$tmp/err" || fail "bcd search exited $?"
has_row bcd 1 d1:04:00:10 16 2 || fail "bcd 1234,45 not at d1:04:00:10: $(cat "$tmp/out")"

# The third value of the record at $5000 is 261: found with --min-match 2 only.
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 600,300,260 --enc be16 --scale 1 --min-match 2 \
  >"$tmp/out" 2>"$tmp/err" || fail "min-match search exited $?"
has_row be16 1 d1:05:00:1E 64 2 || fail "min-match 2 did not find d1:05:00:1E: $(cat "$tmp/out")"
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 600,300,260 --enc be16 --scale 1 \
  >"$tmp/out" 2>"$tmp/err" || fail "all-match search exited $?"
has_row be16 1 d1:05:00:1E 64 2 && fail "default matching found a record with a wrong third value"

# Random bytes with three values: no match in any encoding or scale (default search).
"$vs" --kb "$tmp/kbr" r="$tmp/rand.dsk" --values 600,300,260 >"$tmp/out" 2>"$tmp/err" \
  || fail "random search exited $?"
[ "$(wc -l < "$tmp/out")" -eq 1 ] || fail "random bytes gave matches: $(cat "$tmp/out")"

# More than 200 rows: 200 rows on stdout, the rest counted on stderr.
"$vs" --kb "$tmp/kbr" r="$tmp/rand.dsk" --values 1,1 --enc u8 --scale 1 \
  >"$tmp/out" 2>"$tmp/err" || fail "row cap search exited $?"
[ "$(wc -l < "$tmp/out")" -eq 201 ] || fail "row cap: $(wc -l < "$tmp/out") lines, expected 201"
grep -Eq '^\.\.\. [0-9]+ more$' "$tmp/err" || fail "row cap: no '... N more' on stderr: $(cat "$tmp/err")"

# --image mode reads the snapshot's main region.
"$vs" --image "$tmp/snap" --values 600,300,260 --enc be16 --scale 1 \
  >"$tmp/out" 2>"$tmp/err" || fail "image search exited $?"
has_row be16 1 main:101E 64 3 || fail "image mode did not find main:101E: $(cat "$tmp/out")"

# Bad arguments exit 2: one value; both --kb and --image; --kb without images.
set +e
"$vs" --kb "$tmp/kb" d1="$tmp/d1.dsk" --values 5 >/dev/null 2>&1; rc1=$?
"$vs" --kb "$tmp/kb" --image "$tmp/snap" d1="$tmp/d1.dsk" --values 1,2 >/dev/null 2>&1; rc2=$?
"$vs" --kb "$tmp/kb" --values 1,2 >/dev/null 2>&1; rc3=$?
set -e
[ "$rc1" -eq 2 ] && [ "$rc2" -eq 2 ] && [ "$rc3" -eq 2 ] \
  || fail "bad arguments exited $rc1 $rc2 $rc3, expected 2 2 2"
# --- T7 (end) ---

# --- T8: records (begin) ---
rtool="$re/records.py"
kbtool="$re/kb.py"
rec_dir="$tmp/t8"
mkdir "$rec_dir"
python3 - "$rec_dir" <<'PY'
import sys
out = sys.argv[1]
names = [b'ALPHA', b'BETA', b'GAMMA', b'DELTA', b'EPS']
signed = [0x0A, 0xF6, 0x00, 0x7F, 0x80]
words = [0x1234, 0x0056, 0xFF00, 0x0100, 0x8001]
records = []
for k in range(5):
    rec = bytearray(64)
    rec[0] = len(names[k])
    rec[1:1 + len(names[k])] = names[k]
    rec[0x14] = signed[k]
    rec[0x17] = 0x5A
    rec[0x1E] = words[k] >> 8
    rec[0x1F] = words[k] & 0xFF
    records.append(bytes(rec))
table = b''.join(records)
disk = bytearray(143360)
disk[0xE0:0xE0 + 320] = table          # starts at track 0, sector 0, offset E0
open(out + '/rec.dsk', 'wb').write(bytes(disk))
ram = bytearray(65536)
ram[0x0300:0x0300 + 320] = table
open(out + '/ram.ram', 'wb').write(bytes(ram))
PY

rk="$rec_dir/kb"
"$kbtool" init --kb "$rk" d1="$rec_dir/rec.dsk" >/dev/null || fail "kb init for the records test"

out="$rec_dir/show.out"
"$rtool" show --kb "$rk" --at d1:00:00:E0 d1="$rec_dir/rec.dsk" --stride 64 --count 5 >"$out" \
  || fail "records show on the disk exited nonzero"
[ "$(wc -l < "$out")" -eq 70 ] || fail "show printed $(wc -l < "$out") lines, expected 70"

# Records 1-4 cross or follow the sector boundary at $100 (record 0 crosses it).
locs=$(head -n 5 "$out" | cut -f2 | tr '\n' ' ')
[ "$locs" = "d1:00:00:E0 d1:00:01:20 d1:00:01:60 d1:00:01:A0 d1:00:01:E0 " ] \
  || fail "record locations: $locs"
[ "$(head -n 1 "$out" | cut -f3 | cut -c1-12)" = "05414C504841" ] || fail "record 0 hex is wrong"

[ "$(awk -F'\t' '$1=="off"' "$out")" = $'off\tu8_min\tu8_max\tdistinct\tconst\tbe16_min\tbe16_max\tle16_min\tle16_max\tpstr\tsample' ] \
  || fail "profile header is wrong"
prof=$(awk -F'\t' '$1=="off"{p=1;next} p' "$out")
[ "$(echo "$prof" | wc -l)" -eq 64 ] || fail "profile does not have 64 rows"
want_rows=$'00\t03\t05\t3\tno\t0345\t0547\t4105\t4705\tyes\t05,04,05,05,03\n14\t00\tF6\t5\tno\t0000\tF600\t0000\t00F6\tno\t0A,F6,00,7F,80\n17\t5A\t5A\t1\tyes\t5A00\t5A00\t005A\t005A\tno\t5A,5A,5A,5A,5A\n1E\t00\tFF\t5\tno\t0056\tFF00\t0001\t5600\tno\t12,00,FF,01,80'
got_rows=$(echo "$prof" | awk -F'\t' '$1=="00"||$1=="14"||$1=="17"||$1=="1E"')
[ "$got_rows" = "$want_rows" ] || fail "profile rows 00, 14, 17, 1E differ: $got_rows"

# The same records read from a RAM snapshot give the same profile.
ram_out="$rec_dir/ram.out"
"$rtool" show --image "$rec_dir/ram" --addr 0300 --stride 64 --count 5 >"$ram_out" \
  || fail "records show on the RAM snapshot exited nonzero"
[ "$(head -n 5 "$ram_out" | cut -f2 | tr '\n' ' ')" = "0300 0340 0380 03C0 0400 " ] \
  || fail "RAM record addresses are wrong"
ram_prof=$(awk -F'\t' '$1=="off"{p=1;next} p' "$ram_out")
[ "$ram_prof" = "$prof" ] || fail "RAM profile differs from the disk profile"

# A record run from track 0 sector 15 wraps to track 1 sector 0.
wrap_out="$rec_dir/wrap.out"
"$rtool" show --kb "$rk" --at d1:00:0F:E0 d1="$rec_dir/rec.dsk" --stride 64 --count 2 >"$wrap_out" \
  || fail "records show across a track boundary exited nonzero"
[ "$(head -n 2 "$wrap_out" | cut -f2 | tr '\n' ' ')" = "d1:00:0F:E0 d1:01:00:20 " ] \
  || fail "track wrap locations are wrong"

# --struct: fields decoded by type, scale 10 gives one decimal, scale 100 two.
{
  printf 'struct\tfield\toffset\twidth\ttype\tscale\tmeaning\tconfidence\tevidence\n'
  printf 'rec\tname\t00\t6\tpstr\t-\tname\tinferred\ttest\n'
  printf 'rec\tdelta\t14\t1\ts8\t10\tsigned\tinferred\ttest\n'
  printf 'other\tx\t00\t1\tu8\t-\tnot used\tinferred\ttest\n'
  printf 'rec\tcode\t1E\t2\tu16be\t100\tword\tinferred\ttest\n'
  printf 'rec\tmark\t17\t1\tu8\t-\tconstant\tinferred\ttest\n'
} > "$rk/structs.tsv"
want_struct=$'name\tdelta\tcode\tmark\nALPHA\t1.0\t46.60\t90\nBETA\t-1.0\t0.86\t90\nGAMMA\t0.0\t652.80\t90\nDELTA\t12.7\t2.56\t90\nEPS\t-12.8\t327.69\t90'
got_struct=$("$rtool" show --kb "$rk" --at d1:00:00:E0 d1="$rec_dir/rec.dsk" --stride 64 --count 5 --struct rec)
[ "$got_struct" = "$want_struct" ] || fail "--struct output differs: $got_struct"

# Errors exit 2: a run past the end of the disk, a bad stride, a changed image.
cp "$rec_dir/rec.dsk" "$rec_dir/changed.dsk"
printf '\x01' | dd of="$rec_dir/changed.dsk" bs=1 seek=300 conv=notrunc status=none
set +e
"$rtool" show --kb "$rk" --at d1:22:0F:F0 d1="$rec_dir/rec.dsk" --stride 64 --count 2 >/dev/null 2>&1; rc1=$?
"$rtool" show --kb "$rk" --at d1:00:00:E0 d1="$rec_dir/rec.dsk" --stride 0 --count 5 >/dev/null 2>&1; rc2=$?
"$rtool" show --kb "$rk" --at d1:00:00:E0 d1="$rec_dir/changed.dsk" --stride 64 --count 5 >/dev/null 2>&1; rc3=$?
set -e
[ "$rc1" -eq 2 ] || fail "run past the end of the disk exited $rc1, expected 2"
[ "$rc2" -eq 2 ] || fail "stride 0 exited $rc2, expected 2"
[ "$rc3" -eq 2 ] || fail "changed disk image exited $rc3, expected 2"
# --- T8 (end) ---

# --- T9: zpuse (begin) ---
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T9' || fail "zpuse checks"
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
ZPUSE = os.path.join(re_dir, 'zpuse.py')
WORK = os.path.join(tmp, 'zpuse-work')
os.makedirs(WORK)


def fail(what, detail=''):
    raise SystemExit(f'FAIL zpuse {what} {detail}')


def image(name, main=(), lc=(), x=()):
    """main: (addr, bytes) in main RAM; lc: (lc index, bytes); x: .acc indexes with X."""
    ram = bytearray(65536)
    lc_mem = bytearray(16384)
    acc = bytearray(65536)
    for addr, data in main:
        ram[addr:addr + len(data)] = bytes(data)
    for index, data in lc:
        lc_mem[index:index + len(data)] = bytes(data)
    for index in x:
        acc[index] = 1
    for suffix, data in (('.ram', ram), ('.lc', lc_mem), ('.acc', acc)):
        with open(os.path.join(WORK, name + suffix), 'wb') as f:
            f.write(data)


# Image 1: LDA (E0),Y twice; STA $36; INC $36; LDX $10,Y; ADC $36 in bank 2
# (.acc index $D000 is bank 2 at $D000; its .lc byte is at offset $1000).
image('I00000001',
      main=[(0x0300, [0xB1, 0xE0]), (0x0310, [0xB1, 0xE0]), (0x0320, [0x85, 0x36]),
            (0x0322, [0xE6, 0x36]), (0x0324, [0xB6, 0x10])],
      lc=[(0x1000, [0x65, 0x36])],
      x=[0x0300, 0x0310, 0x0320, 0x0322, 0x0324, 0xD000])
# Image 2: LDA (E0),Y; LDA (20,X); STY $36,X; an illegal opcode with X; an
# LDA (E0),Y at $BFFF whose operand is at $C000 (I/O, not stored).
image('I00000002',
      main=[(0x0400, [0xB1, 0xE0]), (0x0410, [0xA1, 0x20]), (0x0420, [0x94, 0x36]),
            (0x0500, [0x02]), (0xBFFF, [0xB1])],
      x=[0x0400, 0x0410, 0x0420, 0x0500, 0xBFFF])


def run(*extra):
    proc = subprocess.run([sys.executable, ZPUSE, '--work', WORK, *extra],
                          capture_output=True, text=True)
    if proc.returncode != 0:
        fail('exit status', f'{extra}: {proc.returncode} {proc.stderr}')
    return proc.stdout, proc.stderr


def lines(*rows):
    return ''.join('\t'.join(row) + '\n' for row in rows)


SKIPPED = ('zpuse: skipped 1 X-flagged bytes with illegal opcodes and 1 with an operand '
           'that is not stored\n')
TABLE_HEADER = ['zz', 'izy', 'izx', 'ptr_hi', 'rd', 'wr', 'rmw', 'images']

# The table over both images.
out, err = run()
want = lines(TABLE_HEADER,
             ['E0', '3', '0', '0', '0', '0', '0', '2'],
             ['20', '0', '1', '0', '0', '0', '0', '1'],
             ['36', '0', '0', '0', '2', '3', '1', '2'],
             ['10', '0', '0', '0', '1', '0', '0', '1'],
             ['21', '0', '0', '1', '0', '0', '0', '1'],
             ['E1', '0', '0', '3', '0', '0', '0', '2'])
if out != want:
    fail('table', repr(out))
if err != SKIPPED:
    fail('stderr', repr(err))

# --sites: the sites that use $36 (sorted by image and address), and those that
# use $E1 as a pointer high byte.
out, err = run('--sites', '36')
want = lines(['image', 'addr', 'mnemonic', 'mode'],
             ['I00000001', '0320', 'STA', 'zp'],
             ['I00000001', '0322', 'INC', 'zp'],
             ['I00000001', 'D000', 'ADC', 'zp'],
             ['I00000002', '0420', 'STY', 'zpx'])
if out != want:
    fail('--sites 36', repr(out))
out, err = run('--sites', 'E1')
want = lines(['image', 'addr', 'mnemonic', 'mode'],
             ['I00000001', '0300', 'LDA', 'izy'],
             ['I00000001', '0310', 'LDA', 'izy'],
             ['I00000002', '0400', 'LDA', 'izy'])
if out != want:
    fail('--sites E1', repr(out))

# --images restricts the images read; the counts and the sort follow.
ids = os.path.join(tmp, 'zpuse-ids.txt')
with open(ids, 'w', encoding='utf-8') as f:
    f.write('I00000002\n')
out, err = run('--images', ids)
want = lines(TABLE_HEADER,
             ['20', '0', '1', '0', '0', '0', '0', '1'],
             ['E0', '1', '0', '0', '0', '0', '0', '1'],
             ['36', '0', '0', '0', '0', '1', '0', '1'],
             ['21', '0', '0', '1', '0', '0', '0', '1'],
             ['E1', '0', '0', '1', '0', '0', '0', '1'])
if out != want:
    fail('--images table', repr(out))
if err != SKIPPED:
    fail('--images stderr', repr(err))

# A bad --sites value is refused.
proc = subprocess.run([sys.executable, ZPUSE, '--work', WORK, '--sites', 'XYZ'],
                      capture_output=True, text=True)
if proc.returncode != 2:
    fail('--sites XYZ status', str(proc.returncode))
T9
# --- T9 (end) ---

# --- T10: fingerprint, view hgr (begin) ---
fp="$re/fingerprint.py"
view="$re/view.py"

# Fixtures: disk f (zeros, 0..255, 00 FF, four 64-byte runs, a 255..0 sector),
# disk h (one hi-res screen: $00 = 01 and $400 = 03, zeros elsewhere), and a
# memory image with $2000 = 01 and $2400 = 03.
python3 - "$tmp" <<'PY'
import os, sys
out = sys.argv[1]

def off(track, sector):
    return (track * 16 + sector) * 256

f = bytearray(143360)
f[off(0, 0):off(0, 0) + 256] = bytes(256)
f[off(0, 1):off(0, 1) + 256] = bytes(range(256))
f[off(0, 2):off(0, 2) + 256] = bytes([0x00, 0xFF]) * 128
f[off(0, 3):off(0, 3) + 256] = (bytes([0x41]) * 64 + bytes([0x42]) * 64
                                + bytes([0x43]) * 64 + bytes([0x44]) * 64)
f[off(0, 5):off(0, 5) + 256] = bytes(255 - i for i in range(256))
with open(os.path.join(out, 'fp-f.dsk'), 'wb') as fh:
    fh.write(bytes(f))

h = bytearray(143360)
h[0] = 0x01
h[0x400] = 0x03
with open(os.path.join(out, 'fp-h.dsk'), 'wb') as fh:
    fh.write(bytes(h))

ram = bytearray(65536)
ram[0x2000] = 0x01
ram[0x2400] = 0x03
with open(os.path.join(out, 'fp-mem.ram'), 'wb') as fh:
    fh.write(bytes(ram))
with open(os.path.join(out, 'fp-mem.lc'), 'wb') as fh:
    fh.write(bytes(16384))
PY

fp_kb="$tmp/fp-kb"
"$re/kb.py" init --kb "$fp_kb" f="$tmp/fp-f.dsk" h="$tmp/fp-h.dsk" >/dev/null
# claims.tsv and loads.tsv are written by hand: sector 03 has 16 claimed bytes,
# sector 05 has 64 (not unexplained); loaded sectors are 00-03 and 05.
printf 'disk\ttrack\tsector\tstart\tend\tkind\tevidence\n' > "$fp_kb/claims.tsv"
printf 'f\t00\t03\t00\t0F\tcode-obs\tfixture\n' >> "$fp_kb/claims.tsv"
printf 'f\t00\t05\t00\t3F\tcode-obs\tfixture\n' >> "$fp_kb/claims.tsv"
printf 'recording\tframe\tcycle\tgroup\tdisk\ttrack\tsector\tram_lo\tram_hi\tbank\tevidence\n' \
  > "$fp_kb/loads.tsv"
for s in 00 01 02 03 05; do
  printf 'r1\t1\t1\t1\tf\t00\t%s\t-\t-\t-\tfixture\n' "$s" >> "$fp_kb/loads.tsv"
done

# Full output: one row per sector of both disks, in sectors.tsv order.
set +e; "$fp" --kb "$fp_kb" f="$tmp/fp-f.dsk" h="$tmp/fp-h.dsk" > "$tmp/fp-all.tsv" 2>"$tmp/fp-err"; rc=$?; set -e
[ "$rc" -eq 0 ] || fail "fingerprint exited $rc: $(cat "$tmp/fp-err")"
[ "$(wc -l < "$tmp/fp-all.tsv")" -eq 1121 ] || fail "fingerprint has $(wc -l < "$tmp/fp-all.tsv") lines, expected 1121"
header=$'disk\ttrack\tsector\tclass\tclaimed\tentropy\tdistinct\ttop\ttop_pct\tlo_pct\thi_pct\tlegal_pct\tlongest_run\teven_entropy\todd_entropy'
[ "$(head -n 1 "$tmp/fp-all.tsv")" = "$header" ] || fail "fingerprint header is wrong"

fp_row() {
  awk -F'\t' -v d="$1" -v t="$2" -v s="$3" '$1==d && $2==t && $3==s' "$tmp/fp-all.tsv"
}
check_row() {
  local got
  got=$(fp_row "$1" "$2" "$3")
  [ "$got" = "$4" ] || fail "row $1 T$2 S$3: got [$got], expected [$4]"
}
# All bytes 00: entropy 0.00, one distinct value, top 00 at 100%, BRK is legal.
check_row f 00 00 $'f\t00\t00\tunread\t0\t0.00\t1\t00\t100\t0\t0\t100\t256\t0.00\t0.00'
# Every byte value once: entropy 8.00, each parity 128 values once: 7.00.
check_row f 00 01 $'f\t00\t01\tunread\t0\t8.00\t256\t00\t0\t37\t37\t58\t1\t7.00\t7.00'
# 00 FF repeated: entropy 1.00 but each parity is one value: 0.00 and 0.00.
check_row f 00 02 $'f\t00\t02\tunread\t0\t1.00\t2\t00\t50\t0\t0\t50\t1\t0.00\t0.00'
# Four 64-byte runs $41 $42 $43 $44, 16 bytes claimed: 2 bits each, and only $41
# is a documented opcode (64 of 256 bytes = 25%).
check_row f 00 03 $'f\t00\t03\tunread\t16\t2.00\t4\t41\t25\t100\t0\t25\t64\t2.00\t2.00'
# The disk h screen: sector 04 is $03 then 255 zeros. Entropy 0.04 (255 of 256 are
# one value); the even offsets hold the $03 once (0.07), the odd ones are all zero.
check_row h 00 04 $'h\t00\t04\tunread\t0\t0.04\t2\t00\t99\t0\t0\t99\t255\t0.07\t0.00'

# --only-unexplained: loaded, fill '-', fewer than 64 claimed bytes. Sector 00
# (fill 00) and sector 05 (64 claimed) are left out; disk h has no loads.
"$fp" --kb "$fp_kb" --only-unexplained f="$tmp/fp-f.dsk" h="$tmp/fp-h.dsk" > "$tmp/fp-unexp.tsv"
got=$(tail -n +2 "$tmp/fp-unexp.tsv" | cut -f1-3 | tr '\t\n' '  ')
[ "$got" = "f 00 01 f 00 02 f 00 03 " ] || fail "only-unexplained rows: [$got]"

# Missing claims.tsv and loads.tsv count as empty.
"$re/kb.py" init --kb "$tmp/fp-kb0" f="$tmp/fp-f.dsk" >/dev/null
rm -f "$tmp/fp-kb0/loads.tsv"
"$fp" --kb "$tmp/fp-kb0" f="$tmp/fp-f.dsk" > "$tmp/fp-kb0.tsv"
[ "$(awk -F'\t' '$1=="f" && $2=="00" && $3=="03"' "$tmp/fp-kb0.tsv" | cut -f5)" = "0" ] \
  || fail "claimed without claims.tsv is not 0"
[ "$(wc -l < "$tmp/fp-kb0.tsv")" -eq 561 ] || fail "fingerprint without loads.tsv: wrong row count"
"$fp" --kb "$tmp/fp-kb0" --only-unexplained f="$tmp/fp-f.dsk" > "$tmp/fp-kb0u.tsv"
[ "$(wc -l < "$tmp/fp-kb0u.tsv")" -eq 1 ] || fail "only-unexplained without loads.tsv is not header only"

# An image that is not the one in disks.tsv is refused (exit 2).
set +e; "$fp" --kb "$fp_kb" f="$tmp/fp-h.dsk" h="$tmp/fp-h.dsk" >/dev/null 2>"$tmp/fp-err"; rc=$?; set -e
[ "$rc" -eq 2 ] || fail "wrong image for f exited $rc, expected 2"
grep -q 'is not the image' "$tmp/fp-err" || fail "wrong image: no 'is not the image' message"

# view hgr from a memory image: $2000 = 01 and $2400 = 03 give pixel (0,0) set,
# and (0,1), (1,1) set on row 1; (1,0) and (2,0) stay clear.
python3 "$view" hgr --image "$tmp/fp-mem" --addr 2000 --out "$tmp/fp-mem.png" --scale 1 2>/dev/null
python3 "$view" hgr --image "$tmp/fp-mem" --addr 2000 --out "$tmp/fp-mem2.png" 2>/dev/null
python3 "$view" hgr --kb "$fp_kb" --at h:00:00 f="$tmp/fp-f.dsk" h="$tmp/fp-h.dsk" \
  --out "$tmp/fp-disk.png" --scale 1 2>/dev/null

python3 - "$tmp/fp-mem.png" "$tmp/fp-mem2.png" "$tmp/fp-disk.png" <<'PY' || fail "view hgr pixels"
import struct
import sys
import zlib


def read_png(path):
    with open(path, 'rb') as f:
        data = f.read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise SystemExit(f'not a PNG: {path}')
    pos = 8
    idat = b''
    width = height = None
    while pos < len(data):
        length, = struct.unpack('>I', data[pos:pos + 4])
        tag = data[pos + 4:pos + 8]
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if tag == b'IHDR':
            width, height = struct.unpack('>II', body[:8])
        elif tag == b'IDAT':
            idat += body
    raw = zlib.decompress(idat)
    stride = 1 + width
    rows = []
    for y in range(height):
        line = raw[y * stride:(y + 1) * stride]
        if line[0] != 0:
            raise SystemExit(f'bad filter byte in {path}')
        rows.append([1 if v else 0 for v in line[1:]])
    return width, height, rows


def expect(path, size, scale):
    width, height, rows = read_png(path)
    if (width, height) != size:
        raise SystemExit(f'{path}: size {(width, height)}, expected {size}')
    # Pixel (x, y) of the screen is at (x*scale, y*scale) of the PNG.
    def pixel(x, y):
        return rows[y * scale][x * scale]
    for x, y, want in [(0, 0, 1), (0, 1, 1), (1, 1, 1), (1, 0, 0), (2, 0, 0), (0, 2, 0),
                       (7, 0, 0)]:
        if pixel(x, y) != want:
            raise SystemExit(f'{path}: pixel ({x},{y}) is {pixel(x, y)}, expected {want}')


expect(sys.argv[1], (280, 192), 1)
expect(sys.argv[2], (560, 384), 2)
expect(sys.argv[3], (280, 192), 1)
PY

# A screen that runs past the end of the disk is refused.
set +e; python3 "$view" hgr --kb "$fp_kb" --at h:22:0F f="$tmp/fp-f.dsk" h="$tmp/fp-h.dsk" \
  --out "$tmp/fp-past.png" >/dev/null 2>"$tmp/fp-err"; rc=$?; set -e
[ "$rc" -eq 2 ] || fail "hgr past the end of the disk exited $rc, expected 2"

# --- T10 (end) ---

# --- T11: interp (begin) ---
interp="$re/interp.py"
it="$tmp/interp"
mkdir -p "$it"

# Depth 1: 01 (3 bytes), then a nested list at depth 2 (04, 04, 06) run by 02,
# which is 2 or 4 bytes; 03 is a jump (the next depth-1 op is at 1020, not 100C).
cat > "$it/t1.trace" <<'TRACE'
# interp trace v1
1000 01 3 1 0112130000000000
2000 04 2 2 0445060000000000
2002 04 2 2 0445070000000000
# a comment line, ignored
2004 06 1 2 0600000000000000
1003 02 4 1 0278000000000000
1007 02 2 1 0200000000000000
1009 03 3 1 0301000000000000
1020 01 3 1 0100000000000000
1023 02 2 1 0200000000000000
TRACE
# Same op and bytes as the 1003 line above, in a second trace (counted twice).
cat > "$it/t2.trace" <<'TRACE'
# interp trace v1
1003 02 4 1 0278000000000000
TRACE
# Nine distinct lengths: the lens column shows eight and then +.
{
  echo '# interp trace v1'
  for u in 1 2 3 4 5 6 7 8 9; do
    printf '%04X 07 %d 1 0700000000000000\n' $((0x3000 + u)) "$u"
  done
} > "$it/t3.trace"
printf '# interp trace v2\n1000 01 3 1 0112130000000000\n' > "$it/bad2.trace"
printf 'op\tcount\n' > "$it/bad.trace"

# Expected rows (section 3.6), no routines and no hand columns.
tr ' ' '\t' > "$it/plain.want" <<'EOT'
op count len_min len_max lens flow class routine name confidence evidence comment
01 2 3 3 3 next - - - - interp:t1.trace -
02 3 2 4 2,4 next - - - - interp:t1.trace -
03 1 3 3 3 flow - - - - interp:t1.trace -
04 2 2 2 2 next - - - - interp:t1.trace -
06 1 1 1 1 - - - - - interp:t1.trace -
EOT

"$interp" summary "$it/t1.trace" > "$it/plain.out"
cmp "$it/plain.out" "$it/plain.want" || fail "T11: summary rows differ from the expected ops.tsv rows"

# Routines: op 1 and 01 are the same op; addresses are merged and sorted.
{
  echo '#test-routines'
  tr ' ' '\t' <<'EOT'
image bank op addr where
X 1 1 1000 main
X 2 01 1200 main
X 1 3 1100 main
X 1 03 1100 main
EOT
} > "$it/routines.tsv"
"$interp" summary "$it/t1.trace" --routines "$it/routines.tsv" > "$it/routines.out"
tr ' ' '\t' > "$it/routines.want" <<'EOT'
op count len_min len_max lens flow class routine name confidence evidence comment
01 2 3 3 3 next - 1000,1200 - - interp:t1.trace -
02 3 2 4 2,4 next - - - - interp:t1.trace -
03 1 3 3 3 flow - 1100 - - interp:t1.trace -
04 2 2 2 2 next - - - - interp:t1.trace -
06 1 1 1 1 - - - - - interp:t1.trace -
EOT
cmp "$it/routines.out" "$it/routines.want" || fail "T11: routine column differs"

# Lengths: nine distinct values show eight and a +.
got=$("$interp" summary "$it/t3.trace" | awk -F'\t' '$1 == "07" { print $2, $3, $4, $5 }')
[ "$got" = "9 1 9 1,2,3,4,5,6,7,8+" ] || fail "T11: lens for nine lengths: $got"

# Instances: distinct (IP, OP, USED, BYTES) with counts, over two traces.
"$interp" summary "$it/t1.trace" "$it/t2.trace" --instances "$it/inst.tsv" > /dev/null
tr ' ' '\t' > "$it/inst.want" <<'EOT'
ip op used bytes count
1000 01 3 0112130000000000 1
1003 02 4 0278000000000000 2
1007 02 2 0200000000000000 1
1009 03 3 0301000000000000 1
1020 01 3 0100000000000000 1
1023 02 2 0200000000000000 1
2000 04 2 0445060000000000 1
2002 04 2 0445070000000000 1
2004 06 1 0600000000000000 1
EOT
cmp "$it/inst.tsv" "$it/inst.want" || fail "T11: --instances differs"

# Deterministic output.
"$interp" summary "$it/t1.trace" > "$it/again.out"
cmp "$it/plain.out" "$it/again.out" || fail "T11: output differs between runs"

# --kb with no ops.tsv yet: the file is created with the computed rows.
mkdir -p "$it/kb1"
"$interp" summary "$it/t1.trace" --kb "$it/kb1" > /dev/null
cmp "$it/kb1/ops.tsv" "$it/plain.want" || fail "T11: --kb created ops.tsv differs"

# --kb merging: hand columns of a row for the same op are kept; counts are
# recomputed from the traces named, not added to the old ones.
mkdir -p "$it/kb2"
tr ' ' '\t' > "$it/kb2/ops.tsv" <<'EOT'
op count len_min len_max lens flow class routine name confidence evidence comment
03 99 1 1 1 - - - JumpOp observed interp:old.trace jump-op
EOT
"$interp" summary "$it/t1.trace" --kb "$it/kb2" > /dev/null
tr ' ' '\t' > "$it/kb2.want" <<'EOT'
op count len_min len_max lens flow class routine name confidence evidence comment
01 2 3 3 3 next - - - - interp:t1.trace -
02 3 2 4 2,4 next - - - - interp:t1.trace -
03 1 3 3 3 flow - - JumpOp observed interp:t1.trace jump-op
04 2 2 2 2 next - - - - interp:t1.trace -
06 1 1 1 1 - - - - - interp:t1.trace -
EOT
cmp "$it/kb2/ops.tsv" "$it/kb2.want" || fail "T11: --kb merge differs"
cp "$it/kb2/ops.tsv" "$it/kb2-first.tsv"
"$interp" summary "$it/t1.trace" --kb "$it/kb2" > /dev/null
cmp "$it/kb2/ops.tsv" "$it/kb2-first.tsv" || fail "T11: running --kb twice changed ops.tsv"

# --kb hand rows for ops not in these traces: a row with hand content is kept
# (derived columns emptied), a row without is dropped; both are noted on stderr.
mkdir -p "$it/kb3"
tr ' ' '\t' > "$it/kb3/ops.tsv" <<'EOT'
op count len_min len_max lens flow class routine name confidence evidence comment
03 99 1 1 1 - - - JumpOp observed interp:old.trace jump-op
0E 5 1 1 1 - - - - - interp:old.trace -
0F 7 1 1 1 - - - Hand observed interp:old.trace note
EOT
"$interp" summary "$it/t1.trace" --kb "$it/kb3" > /dev/null 2> "$it/kb3.err"
tr ' ' '\t' > "$it/kb3.want" <<'EOT'
op count len_min len_max lens flow class routine name confidence evidence comment
01 2 3 3 3 next - - - - interp:t1.trace -
02 3 2 4 2,4 next - - - - interp:t1.trace -
03 1 3 3 3 flow - - JumpOp observed interp:t1.trace jump-op
04 2 2 2 2 next - - - - interp:t1.trace -
06 1 1 1 1 - - - - - interp:t1.trace -
0F 0 - - - - - - Hand observed - note
EOT
cmp "$it/kb3/ops.tsv" "$it/kb3.want" || fail "T11: kept and dropped hand rows differ"
grep -q 'kept hand rows.*0F' "$it/kb3.err" || fail "T11: no stderr note for the kept row"
grep -q 'dropped rows.*0E' "$it/kb3.err" || fail "T11: no stderr note for the dropped row"
grep -q '0E' "$it/kb3/ops.tsv" && fail "T11: row without hand content was kept"

# A trace without the magic first line exits with status 2.
status=0
"$interp" summary "$it/bad.trace" > /dev/null 2>&1 || status=$?
[ "$status" -eq 2 ] || fail "T11: bad first line: exit status $status, expected 2"
status=0
"$interp" summary "$it/bad2.trace" > /dev/null 2>&1 || status=$?
[ "$status" -eq 2 ] || fail "T11: wrong version line: exit status $status, expected 2"
# --- T11 (end) ---

# --- T12: provenance ram, tabfind (begin) ---
# provenance.py ram: a sector that sits once in an image gives its address plus the
# offset; one that sits twice is ambiguous:2; one that is absent is none; one of
# which only a quarter survives is quarter. tabfind.py: synthetic pointer tables
# whose entries hit the targets of a targets file.
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T12' || fail "provenance ram and tabfind checks"
import hashlib
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
PROV = os.path.join(re_dir, 'provenance.py')
TABFIND = os.path.join(re_dir, 'tabfind.py')
kbdir = os.path.join(tmp, 'kb12')
os.makedirs(kbdir, exist_ok=True)


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what} {detail}')


def write(path, text):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


def tsv(header, rows):
    return '\n'.join(['\t'.join(header)] + ['\t'.join(r) for r in rows]) + '\n'


def image(prefix, ram, acc=None):
    with open(prefix + '.ram', 'wb') as f:
        f.write(bytes(ram))
    with open(prefix + '.lc', 'wb') as f:
        f.write(bytes(16384))
    if acc is not None:
        with open(prefix + '.acc', 'wb') as f:
            f.write(bytes(acc))


def run(script, *args):
    return subprocess.run([sys.executable, script, *args], capture_output=True, text=True)


# ---- provenance.py ram ----
sec = [bytes((i * 7 + n * 13 + (i >> 4)) & 0xFF for i in range(256)) for n in range(5)]
disk = bytearray(143360)
# d1 track 0: sector 1 is sec[0] (once in RAM), 2 is sec[1] (twice), 3 is sec[2] (absent),
# 4 is sec[3] of which only the first quarter survives in RAM.
for s, data in ((1, sec[0]), (2, sec[1]), (3, sec[2]), (4, sec[3])):
    disk[s * 256:(s + 1) * 256] = data
disk_path = os.path.join(tmp, 'd12.dsk')
with open(disk_path, 'wb') as f:
    f.write(disk)
sha = hashlib.sha256(bytes(disk)).hexdigest()
write(os.path.join(kbdir, 'disks.tsv'), tsv(
    ['disk', 'file', 'bytes', 'sha256', 'format'],
    [['d1', 'd12.dsk', '143360', sha, 'dsk-dos33']]))
ram = bytearray(0x10000)
ram[0x4000:0x4100] = sec[0]
ram[0x5000:0x5100] = sec[1]
ram[0x5800:0x5900] = sec[1]
ram[0x6000:0x6040] = sec[3][:64]
prefix = os.path.join(tmp, 'Ip12')
image(prefix, ram)
keys = os.path.join(tmp, 'keys12.txt')
write(keys, 'd1:00:01:10\t7\tname one\nd1:00:02:00\nd1:00:03:00\td1:00:04:05\t3\tq\n')
write(keys, 'd1:00:01:10\t7\tname one\nd1:00:02:00\nd1:00:03:00\nd1:00:04:05\t3\tq\n')
result = run(PROV, 'ram', '--kb', kbdir, '--image', prefix, '--keys', keys, 'd1=' + disk_path)
if result.returncode != 0:
    fail('ram exit', result.stderr)
want = ['key\taddr\tregion\tlen\tname\tstatus',
        'd1:00:01:10\t4010\tmain\t7\tname one\tok',
        'd1:00:02:00\t-\t-\t-\t-\tambiguous:2',
        'd1:00:03:00\t-\t-\t-\t-\tnone',
        'd1:00:04:05\t-\t-\t3\tq\tquarter']
if result.stdout.splitlines() != want:
    fail('ram output', result.stdout)
# A sector that was decoded by a transform is found through the decoded bytes: sector 5
# holds sec[4] with the even bytes XORed with a counter (k=03,L=04), RAM holds sec[4].
coded = bytearray(sec[4])
k, limit = 3, 4
for i in range(0, 256, 2):
    coded[i] ^= k
    k += 1
    if k > limit:
        k, limit = 1, limit + 1
disk[5 * 256:6 * 256] = coded
with open(disk_path, 'wb') as f:
    f.write(disk)
write(os.path.join(kbdir, 'disks.tsv'), tsv(
    ['disk', 'file', 'bytes', 'sha256', 'format'],
    [['d1', 'd12.dsk', '143360', hashlib.sha256(bytes(disk)).hexdigest(), 'dsk-dos33']]))
write(os.path.join(kbdir, 'transforms.tsv'), tsv(
    ['transform', 'kind', 'sources', 'ram_lo', 'params', 'evidence'],
    [['t7000', 'xor-even-counter', 'd1:00:05', '7000', 'k=03,L=04', 'test']]))
ram[0x7000:0x7100] = sec[4]
image(prefix, ram)
write(keys, 'd1:00:05:02\n')
result = run(PROV, 'ram', '--kb', kbdir, '--image', prefix, '--keys', keys, 'd1=' + disk_path)
if result.stdout.splitlines()[1:] != ['d1:00:05:02\t7002\tmain\t-\t-\tok']:
    fail('ram through a transform', result.stdout + result.stderr)
write(keys, 'd1:00:01:zz\n')
result = run(PROV, 'ram', '--kb', kbdir, '--image', prefix, '--keys', keys, 'd1=' + disk_path)
if result.returncode != 2:
    fail('ram bad coordinate', result.returncode)

# ---- tabfind.py ----
S = [0x5000, 0x5120, 0x5240, 0x5360, 0x5480, 0x55A0]
C = [0x6000, 0x6110, 0x6220, 0x6330, 0x6440]
targets = os.path.join(tmp, 'targets12.tsv')
write(targets, ''.join(f'{a:04X}\t8\tstring\ts{i}\n' for i, a in enumerate(S)) +
      ''.join(f'{a:04X}\t1\tcode\tc{i}\n' for i, a in enumerate(C)))


def put_le(ram, at, values):
    for i, v in enumerate(values):
        ram[at + 2 * i], ram[at + 2 * i + 1] = v & 0xFF, v >> 8


ram = bytearray(0x10000)
put_le(ram, 0x2000, S)                           # word-le, 6 entries
for i, a in enumerate(C):                        # word-be of address minus one (RTS), 5 entries
    ram[0x2100 + 2 * i], ram[0x2101 + 2 * i] = (a - 1) >> 8, (a - 1) & 0xFF
for i, a in enumerate(C):                        # split-adj, lo then hi, no gap
    ram[0x2200 + i], ram[0x2205 + i] = a & 0xFF, a >> 8
for i, a in enumerate(S[:5]):                    # split with a gap of 3 bytes
    ram[0x2300 + i], ram[0x2308 + i] = a & 0xFF, a >> 8
ram[0x2305:0x2308] = b'\xEE\xEE\xEE'
put_le(ram, 0x2400, S[:3])                       # only 3 entries
put_le(ram, 0x0010, S)                           # in zero page
# code-paired split tables: LDA base1,X / STA $FA / LDA base2,X / STA $FB / RTS
def code(at, base1, base2):
    ram[at:at + 11] = bytes([0xBD, base1 & 0xFF, base1 >> 8, 0x85, 0xFA,
                             0xBD, base2 & 0xFF, base2 >> 8, 0x85, 0xFB, 0x60])
code(0x3000, 0x3400, 0x3410)
code(0x3020, 0x0700, 0x0710)
for i, a in enumerate(S[:5]):
    ram[0x3400 + i], ram[0x3410 + i] = a & 0xFF, a >> 8
    ram[0x0700 + i], ram[0x0710 + i] = a & 0xFF, a >> 8
acc = bytearray(0x10000)
acc[0x3400] = acc[0x3410] = 8
plain = os.path.join(tmp, 'Itab')
seen = os.path.join(tmp, 'Itab-b')
image(plain, ram)
image(seen, ram, acc)
reach_file = os.path.join(tmp, 'reach12.tsv')
write(reach_file, tsv(['kind', 'start', 'end', 'note'],
                      [['obs', '3000', '300A', '-'], ['static', '3020', '302A', '-']]))


def tab(prefix, *extra):
    result = run(TABFIND, '--image', prefix, '--reach', reach_file, '--targets', targets, *extra)
    if result.returncode != 0:
        fail('tabfind exit', result.stderr)
    lines = result.stdout.splitlines()
    if lines[0] != 'kind\taddr\tcount\thits\torder\tconfidence\ttargets':
        fail('tabfind header', lines[0])
    return [line.split('\t') for line in lines[1:]]


names = lambda ids, p: ','.join(p + str(i) for i in ids)
base = [
    ['word-le', '2000', '6', '6', '-', 'inferred', names(range(5), 's')],
    ['word-be', '2100', '5', '5', '-', 'inferred', names(range(5), 'c')],
    ['split-adj', '2200/2205', '5', '5', 'lo-hi', 'inferred', names(range(5), 'c')],
    ['split-code', '3400/3410', '5', '5', 'lo-hi', 'inferred', names(range(5), 's')],
]
rows = tab(plain)
if rows != base:
    fail('default tables', rows)
# With the B flags on both bases the code-paired table is observed.
rows = tab(seen)
if rows != base[:3] + [base[3][:5] + ['observed'] + base[3][6:]]:
    fail('observed', rows)
# The gap of 3 is found only with --max-split-gap 3.
rows = tab(plain, '--max-split-gap', '3')
gap = ['split-adj', '2300/2308', '5', '5', 'lo-hi', 'inferred', names(range(5), 's')]
if rows != sorted(base + [gap], key=lambda r: r[1]):
    fail('gap table', rows)
if any(r[1].startswith('23') for r in tab(plain)):
    fail('gap table without the option')
# Low memory: zero page, and the code-paired table at $0700, only with --allow-low.
rows = tab(plain, '--allow-low')
extra = [r for r in rows if r not in base]
if sorted(r[:2] for r in extra) != [['split-code', '0700/0710'], ['word-le', '0010']]:
    fail('allow-low', rows)
# A run of $00 words in zero page is not reported, even with a target at $0000 and
# --allow-low (all entries equal), and nothing else is made of the zeros.
zero = os.path.join(tmp, 'targets12z.tsv')
write(zero, '0000\t1\tcode\tz\n')
empty = os.path.join(tmp, 'Izero')
image(empty, bytearray(0x10000))
result = run(TABFIND, '--image', empty, '--reach', reach_file, '--targets', zero, '--allow-low')
if result.returncode != 0 or len(result.stdout.splitlines()) != 1:
    fail('zero words', result.stdout + result.stderr)

print('provenance ram and tabfind: 12 checks', file=sys.stderr)
T12
# --- T12 (end) ---

# --- T13: xref (begin) ---
# xref.py image: each kind of reference once on a synthetic image (an absolute operand
# into the middle of a 40-byte record, a pair of immediates in either order, words in
# either byte order, entries of tabfind tables); a word that is part of claimed code is
# not a reference. xref.py collect: maps both ends to disk coordinates, counts
# unmapped references, and is idempotent.
PYTHONPATH="$re" python3 - "$re" "$tmp" <<'T13' || fail "xref checks"
import hashlib
import os
import shutil
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
XREF = os.path.join(re_dir, 'xref.py')
work = os.path.join(tmp, 'work13')
kbdir = os.path.join(tmp, 'kb13')
os.makedirs(work, exist_ok=True)
os.makedirs(kbdir, exist_ok=True)


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what} {detail}')


def write(path, text):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)


def tsv(header, rows):
    return '\n'.join(['\t'.join(header)] + ['\t'.join(r) for r in rows]) + '\n'


def run(*args):
    return subprocess.run([sys.executable, XREF, *args], capture_output=True, text=True)


# Filler that makes no word a target; every page ends in its own number so that
# no two pages are equal.
ram = bytearray(b'\xEE' * 0x10000)
for page in range(0x100):
    ram[page * 256 + 255] = page
targets = os.path.join(tmp, 'targets13.tsv')
write(targets, '5000\t8\tstring\tstr0\n5100\t4\tstring\tstr1\n5200\t40\trecord\trec\n'
               '6000\t1\tcode\tmain\n')
# Block A: abs, abx into the middle of the record, JSR to the code target.
ram[0x3000:0x300A] = bytes([0xAD, 0x00, 0x50, 0xBD, 0x10, 0x52, 0x20, 0x00, 0x60, 0x60])
# Block B: #lo then #hi (5100). Block C: #hi then #lo (6000).
ram[0x3020:0x3025] = bytes([0xA9, 0x00, 0xA2, 0x51, 0x60])
ram[0x3030:0x3035] = bytes([0xA0, 0x60, 0xA9, 0x00, 0x60])
# Words in data: LE 5000 at $4000, BE 5100 at $4010; in low memory, not reported.
ram[0x4000:0x4003] = bytes([0x00, 0x50, 0xFF])
ram[0x4010:0x4013] = bytes([0x51, 0x00, 0xFF])
ram[0x0600:0x0602] = bytes([0x00, 0x50])
ram[0x0100:0x0102] = bytes([0x00, 0x50])
# Split table at $4100/$4104 (4 entries: 5000, 5202 inside the record, 5210, 5004).
ram[0x4100:0x4108] = bytes([0x00, 0x02, 0x10, 0x04, 0x50, 0x52, 0x52, 0x50])
# Word table of RTS style (address minus one) at $4200, listed by tabfind.
ram[0x4200:0x4208] = bytes([0xFF, 0x5F, 0x00, 0x50, 0x00, 0x51, 0x00, 0x50])
prefix = os.path.join(work, 'Ixr1')
with open(prefix + '.ram', 'wb') as f:
    f.write(bytes(ram))
with open(prefix + '.lc', 'wb') as f:
    f.write(bytes(16384))
reach_file = os.path.join(tmp, 'reach13.tsv')
write(reach_file, tsv(['kind', 'start', 'end', 'note'],
                      [['obs', '3000', '3009', '-'], ['static', '3020', '3024', '-'],
                       ['static', '3030', '3034', '-']]))
write(prefix + '.tabfind.tsv', tsv(
    ['kind', 'addr', 'count', 'hits', 'order', 'confidence', 'targets'],
    [['split-adj', '4100/4104', '4', '4', 'lo-hi', 'inferred', 'str0,rec'],
     ['word-le', '4200', '4', '4', '-', 'inferred', 'main,str0,str1']]))
result = run('image', '--image', prefix, '--reach', reach_file, '--targets', targets)
if result.returncode != 0:
    fail('image exit', result.stderr)
lines = open(prefix + '.xref.tsv', encoding='utf-8').read().splitlines()
if lines[0] != 'from\tkind\tto\tname':
    fail('image header', lines[0])
got = [line.split('\t') for line in lines[1:]]
want = [
    ['3000', 'abs', '5000', 'str0'],
    ['3003', 'abs', '5200', 'rec'],
    ['3006', 'abs', '6000', 'main'],
    ['3020', 'imm-pair', '5100', 'str1'],
    ['3030', 'imm-pair', '6000', 'main'],
    ['4000', 'word-le', '5000', 'str0'],
    ['4010', 'word-be', '5100', 'str1'],
    ['4100', 'split', '5000', 'str0'],
    ['4101', 'split', '5200', 'rec'],
    ['4102', 'split', '5200', 'rec'],
    ['4103', 'split', '5000', 'str0'],
    ['4200', 'word-le', '6000', 'main'],
]
side = [r for r in got if r not in want]
rest = [r for r in want if r not in got]
if rest:
    fail('image missing', rest)
# The words of the RTS table that are exactly targets are also seen by the scan, as
# overlapping words (the byte order of the second reading is not a table); nothing else.
if any(not r[0].startswith('42') for r in side):
    fail('image extra', side)
if got != sorted(got, key=lambda r: (int(r[0], 16), ['abs', 'imm-pair', 'word-le', 'word-be',
                                                     'split'].index(r[1]), int(r[2], 16))):
    fail('image order', got)
# A word inside claimed code is no reference: the operand of the LDA at $3000 is $5000.
if any(r[0] in ('3001', '3002', '3004', '3007') or r[1].startswith('word') and
       r[0].startswith('30') for r in got):
    fail('word inside code', got)
if any(r[0] in ("0600", "0100") for r in got):
    fail('word in low memory', got)
again = open(prefix + '.xref.tsv', 'rb').read()
run('image', '--image', prefix, '--reach', reach_file, '--targets', targets)
if open(prefix + '.xref.tsv', 'rb').read() != again:
    fail('image not deterministic')
# --out names the file.
alt = os.path.join(tmp, 'alt13.tsv')
run('image', '--image', prefix, '--reach', reach_file, '--targets', targets, '--out', alt)
if open(alt, 'rb').read() != again:
    fail('--out')
bad = os.path.join(tmp, 'bad13.tsv')
write(bad, '5000\tx\tstring\tbad\n')
if run('image', '--image', prefix, '--reach', reach_file, '--targets', bad).returncode != 2:
    fail('bad targets file')

# ---- collect ----
# A disk with the sectors of pages $30, $40, $41, $42, $50, $51 and $52; page $60 (the
# code target) is on no disk, so the references to it are unmapped.
disk = bytearray(143360)
for n, page in enumerate((0x30, 0x40, 0x41, 0x42, 0x50, 0x51, 0x52), start=1):
    disk[n * 256:(n + 1) * 256] = ram[page * 256:(page + 1) * 256]
disk_path = os.path.join(tmp, 'd13.dsk')
with open(disk_path, 'wb') as f:
    f.write(disk)
write(os.path.join(kbdir, 'disks.tsv'), tsv(
    ['disk', 'file', 'bytes', 'sha256', 'format'],
    [['d1', 'd13.dsk', '143360', hashlib.sha256(bytes(disk)).hexdigest(), 'dsk-dos33']]))
images_header = ['image', 'main_hash', 'lc_hash', 'kind', 'first_recording', 'first_frame', 'seen']
write(os.path.join(kbdir, 'images.tsv'), tsv(images_header, [['Ixr1'] + ['-'] * 6]))
result = run('collect', '--kb', kbdir, '--work', work, 'd1=' + disk_path)
if result.returncode != 0:
    fail('collect exit', result.stderr)
refs = os.path.join(kbdir, 'refs.tsv')
first = open(refs, encoding='utf-8').read().splitlines()
if first[0] != 'from\tkind\tto\tevidence':
    fail('refs header', first[0])
mapped = [
    'd1:00:01:00\tabs\td1:00:05:00\txref:1',      # 3000 -> 5000
    'd1:00:01:03\tabs\td1:00:07:00\txref:1',      # 3003 -> 5200
    'd1:00:01:20\timm-pair\td1:00:06:00\txref:1', # 3020 -> 5100
    'd1:00:02:00\tword-le\td1:00:05:00\txref:1',  # 4000 -> 5000
    'd1:00:02:10\tword-be\td1:00:06:00\txref:1',  # 4010 -> 5100
    'd1:00:03:00\tsplit\td1:00:05:00\txref:1',    # 4100 -> 5000
    'd1:00:03:01\tsplit\td1:00:07:00\txref:1',
    'd1:00:03:02\tsplit\td1:00:07:00\txref:1',
    'd1:00:03:03\tsplit\td1:00:05:00\txref:1',
    'd1:00:04:02\tword-le\td1:00:05:00\txref:1',  # 4202..4206: overlapping readings
    'd1:00:04:03\tword-be\td1:00:05:00\txref:1',  # of the RTS table's bytes
    'd1:00:04:04\tword-le\td1:00:06:00\txref:1',
    'd1:00:04:05\tword-be\td1:00:06:00\txref:1',
    'd1:00:04:06\tword-le\td1:00:05:00\txref:1',
]
if first[1:] != mapped:
    fail('refs rows', '\n'.join(first[1:]))
if result.stdout.strip() != f'xref collect: {len(mapped)} refs, {len(mapped)} new, 3 unmapped':
    fail('collect output', result.stdout)
before = open(refs, 'rb').read()
result = run('collect', '--kb', kbdir, '--work', work, 'd1=' + disk_path)
if open(refs, 'rb').read() != before:
    fail('collect not idempotent')
if result.stdout.strip() != f'xref collect: {len(mapped)} refs, 0 new, 3 unmapped':
    fail('second collect output', result.stdout)
# A second image with the same content counts as two images; an unknown image is ignored.
for ext in ('.ram', '.lc', '.xref.tsv'):
    shutil.copy(prefix + ext, os.path.join(work, 'Ixr2' + ext))
write(os.path.join(kbdir, 'images.tsv'), tsv(
    images_header, [['Ixr1'] + ['-'] * 6, ['Ixr2'] + ['-'] * 6, ['Ixr3'] + ['-'] * 6]))
result = run('collect', '--kb', kbdir, '--work', work, 'd1=' + disk_path)
two = open(refs, encoding='utf-8').read().splitlines()
if two[1:] != [m.replace('xref:1', 'xref:2') for m in mapped]:
    fail('two images', '\n'.join(two))
if result.stdout.strip() != f'xref collect: {len(mapped)} refs, 0 new, 6 unmapped':
    fail('two images output', result.stdout)
print('xref: checks passed', file=sys.stderr)
T13
# --- T13 (end) ---

echo "re-data-test: ok"
