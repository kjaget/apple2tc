#!/bin/bash
# Tests of tools/re/oplist.py (P4 T2: decode and scan of fixed-length op lists
# after a trigger byte). Synthetic images only. Each section of this file
# writes only between its own begin and end markers.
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

# --- T2: oplist ---
# Synthetic image: 00 triggers with X flags at $1000, $2000, $3000 and $D100
# (bank 2), and a 00 without an X flag at $4000. Ops: 18 (1 byte), 16 (2),
# 0D (3). Terminator FF.
python3 - "$re" "$tmp" <<'T2' || fail "oplist checks"
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
OPLIST = os.path.join(re_dir, 'oplist.py')
prefix = os.path.join(tmp, 'syn')


def write(path, data):
    with open(path, 'wb') as f:
        f.write(data)


def run(*args):
    return subprocess.run([sys.executable, OPLIST, *args], capture_output=True, text=True)


def fail(*parts):
    print('oplist FAIL:', *parts, file=sys.stderr)
    sys.exit(1)


ram = bytearray(0x10000)
lc = bytearray(0x4000)
acc = bytearray(0x10000)


def put(mem, addr, data):
    mem[addr:addr + len(data)] = bytes(data)


# Plain list after the trigger at $1000: 18 | 16 05 | 0D 34 12 | FF.
put(ram, 0x1000, [0x00, 0x18, 0x16, 0x05, 0x0D, 0x34, 0x12, 0xFF])
acc[0x1000] = 1
# Arguments contain FF: 16 FF | 0D FF FF | 18 | FF.
put(ram, 0x2000, [0x00, 0x16, 0xFF, 0x0D, 0xFF, 0xFF, 0x18, 0xFF])
acc[0x2000] = 1
# Unknown op EE after 18: 18 | EE | 16 00 | FF.
put(ram, 0x3000, [0x00, 0x18, 0xEE, 0x16, 0x00, 0xFF])
acc[0x3000] = 1
# A 00 with no X flag at $4000, followed by 18 | FF: not listed.
put(ram, 0x4000, [0x00, 0x18, 0xFF])
# Bank 2 list at $D100 (lc offset $1100): 18 | FF.
put(lc, 0x1100, [0x00, 0x18, 0xFF])
acc[0xD100] = 1
# 256 ops of 18 with no terminator at $5000 (overrun at $5100).
put(ram, 0x5000, [0x18] * 257)
# A 0D at $FFFE (high RAM, lc offset $3FFE): runs past $FFFF.
put(lc, 0x3FFE, [0x0D, 0x18])

write(prefix + '.ram', bytes(ram))
write(prefix + '.lc', bytes(lc))
write(prefix + '.acc', bytes(acc))
ops = os.path.join(tmp, 'ops.tsv')
with open(ops, 'w', encoding='utf-8') as f:
    f.write('op\tlen_min\tname\n')
    f.write('18\t1\tCLC\n16\t2\tASL\n0D\t3\tORA\n')

# scan, bank 2: rows sorted by brk.
out = os.path.join(tmp, 'scan.tsv')
result = run('scan', '--image', prefix, '--ops', ops, '--out', out)
if result.returncode != 0:
    fail('scan exit', result.returncode, result.stderr)
expected_scan = (
    'brk\tram\tlength\tops\tstatus\n'
    '1000\t1001\t7\t18,16,0D\tok\n'
    '2000\t2001\t7\t16,0D,18\tok\n'
    '3000\t3001\t1\t18\tunknown:EE\n'
    'D100\tD101:2\t2\t18\tok\n'
)
got = open(out, encoding='utf-8').read()
if got != expected_scan:
    fail('scan rows', repr(got))
first = open(out, 'rb').read()
result = run('scan', '--image', prefix, '--ops', ops, '--out', out)
if open(out, 'rb').read() != first:
    fail('scan not idempotent')

# decode: the plain list, the FF-argument list, the unknown op, the end byte.
cases = [
    ('1001', ['1001  18', '1002  16  05', '1004  0D  34 12', 'end 1007'], 0),
    ('2001', ['2001  16  FF', '2003  0D  FF FF', '2006  18', 'end 2007'], 0),
    ('3001', ['3001  18', 'unknown 3002 EE'], 2),
    ('1007', ['end 1007'], 0),
    ('FFFE', ['overrun FFFE'], 2),
]
for addr, lines, status in cases:
    result = run('decode', '--image', prefix, '--ops', ops, '--addr', addr)
    if result.stdout.splitlines() != lines:
        fail('decode', addr, repr(result.stdout), repr(result.stderr))
    if result.returncode != status:
        fail('decode exit', addr, result.returncode, status)
    again = run('decode', '--image', prefix, '--ops', ops, '--addr', addr)
    if again.stdout != result.stdout or again.returncode != result.returncode:
        fail('decode not idempotent', addr)

# 256 ops, then overrun at the 257th op's address.
result = run('decode', '--image', prefix, '--ops', ops, '--addr', '5000')
lines = result.stdout.splitlines()
if result.returncode != 2 or len(lines) != 257 or lines[-1] != 'overrun 5100':
    fail('256-op overrun', result.returncode, len(lines), lines[-1:])

# Bank 1 reads $D101 from lc offset $0101 (zero here), not from the bank 2 list.
result = run('decode', '--image', prefix, '--ops', ops, '--addr', 'D101', '--bank', '1')
if result.returncode != 2 or result.stdout != 'unknown D101 00\n':
    fail('bank 1 decode', repr(result.stdout), repr(result.stderr))

# A non-hex address is exit 2.
result = run('decode', '--image', prefix, '--ops', ops, '--addr', 'zz')
if result.returncode != 2:
    fail('bad address exit', result.returncode)
print('oplist: checks passed', file=sys.stderr)
T2
# --- T2 (end) ---

# --- T3: reach --oplists ---
python3 - "$re" "$tmp" <<'T3' || fail "reach --oplists checks"
import contextlib
import importlib.util
import io
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
REACH = os.path.join(re_dir, 'reach.py')
OPS = os.path.join(tmp, 'ops3.tsv')
prefix = os.path.join(tmp, 'syn3')


def fail(*parts):
    print('reach --oplists FAIL:', *parts, file=sys.stderr)
    sys.exit(1)


def put(mem, addr, data):
    mem[addr:addr + len(data)] = bytes(data)


ram = bytearray(0x10000)
lc = bytearray(0x4000)
acc = bytearray(0x10000)
# Routine A: JSR $1000 (X flag, so it is a seed), RTS.
put(ram, 0x0300, [0x20, 0x00, 0x10, 0x60])
acc[0x0300] = 1
# A's BRK at $1000, the list at $1001: 18 | 16 05 | FF (terminator). Code after it: LDA #1, RTS.
put(ram, 0x1000, [0x00, 0x18, 0x16, 0x05, 0xFF, 0xA9, 0x01, 0x60])
# Routine B: JSR $2000 (X flag), RTS. B's list has an unknown op EE.
put(ram, 0x0310, [0x20, 0x00, 0x20, 0x60])
acc[0x0310] = 1
put(ram, 0x2000, [0x00, 0x18, 0xEE, 0x16, 0x00, 0xFF, 0x60])
write_ops = open(OPS, 'w', encoding='utf-8')
write_ops.write('op\tlen_min\tname\n18\t1\tCLC\n16\t2\tASL\n')
write_ops.close()
with open(prefix + '.ram', 'wb') as f:
    f.write(bytes(ram))
with open(prefix + '.lc', 'wb') as f:
    f.write(bytes(lc))
with open(prefix + '.acc', 'wb') as f:
    f.write(bytes(acc))


def reach(out, *extra):
    result = subprocess.run([sys.executable, REACH, '--image', prefix, '--out', out, *extra],
                            capture_output=True, text=True)
    if result.returncode != 0:
        fail('reach exit', result.returncode, result.stderr)
    return open(out, encoding='utf-8').read()


# Without --oplists: the code after the BRK lists is not reached; the BRK rows are as before.
plain = reach(os.path.join(tmp, 'plain3.tsv'))
want_plain = (
    'kind\tstart\tend\tnote\n'
    'obs\t0300\t0302\t-\n'
    'static\t0303\t0303\t-\n'
    'obs\t0310\t0312\t-\n'
    'static\t0313\t0313\t-\n'
    'static\t1000\t1000\t-\n'
    'inline\t1001\t1001\tbrk signature byte\n'
    'brk-return\t1002\t1002\tcontinues here after the handler\n'
    'static\t2000\t2000\t-\n'
    'inline\t2001\t2001\tbrk signature byte\n'
    'brk-return\t2002\t2002\tcontinues here after the handler\n'
)
if plain != want_plain:
    fail('without --oplists', repr(plain))

# With --oplists: A's list is an oplist row, the code after it is static; B's list is bad.
listed = reach(os.path.join(tmp, 'listed3.tsv'), '--oplists', OPS)
want_listed = (
    'kind\tstart\tend\tnote\n'
    'obs\t0300\t0302\t-\n'
    'static\t0303\t0303\t-\n'
    'obs\t0310\t0312\t-\n'
    'static\t0313\t0313\t-\n'
    'static\t1000\t1000\t-\n'
    'oplist\t1001\t1004\t2 ops\n'
    'static\t1005\t1007\t-\n'
    'oplist-bad\t2000\t2000\tunknown op EE at 2002\n'
    'static\t2000\t2000\t-\n'
    'inline\t2001\t2001\tbrk signature byte\n'
    'brk-return\t2002\t2002\tcontinues here after the handler\n'
)
if listed != want_listed:
    fail('with --oplists', repr(listed))
# The option is off by default: the same image without it matches the first run exactly.
if reach(os.path.join(tmp, 'plain3b.tsv')) != plain:
    fail('plain run is not repeatable')

# coverage.py: the claim kinds of oplist rows, the classes, and the report line.
spec = importlib.util.spec_from_file_location('coverage_t3', os.path.join(re_dir, 'coverage.py'))
cov = importlib.util.module_from_spec(spec)
sys.path.insert(0, re_dir)
spec.loader.exec_module(cov)
import regions  # noqa: E402  (from re_dir, first on sys.path)

reach_tsv = os.path.join(tmp, 'reach3.tsv')
with open(reach_tsv, 'w', encoding='utf-8') as f:
    f.write('kind\tstart\tend\tnote\n'
            'oplist\t1001\t1004\t2 ops\n'
            'oplist\t2001\t2003\t1 ops\n')
flags = {name: bytearray(regions.SIZES[name]) for name in regions.REGION_ORDER}
flags[regions.MAIN][0x1000] = 1  # the BRK at $1000 has an X flag; $2000 does not.
claims = cov.image_claims([(reach_tsv, 'reach', None)], flags)
if claims.get((regions.MAIN, 0x1001)) != {('oplist-obs', 'access', '')}:
    fail('oplist-obs claim', claims.get((regions.MAIN, 0x1001)))
if claims.get((regions.MAIN, 0x2002)) != {('oplist-static', 'reach', '')}:
    fail('oplist-static claim', claims.get((regions.MAIN, 0x2002)))
if claims.get((regions.MAIN, 0x2000)) is not None:
    fail('the BRK byte itself is not an oplist claim')

# classify: both kinds are code; oplist-obs is observed, oplist-static inferred.
if cov.classify_sector({o: {'oplist-obs'} for o in range(64)}) != ('code', 'observed', 'claims.tsv'):
    fail('classify oplist-obs', cov.classify_sector({o: {'oplist-obs'} for o in range(64)}))
if cov.classify_sector({o: {'oplist-static'} for o in range(64)}) != (
        'code', 'inferred', 'claims.tsv'):
    fail('classify oplist-static')

# report: ten oplist bytes, two other code bytes, two data bytes in the sector.
kinds = {}
for o in range(10):
    kinds[o] = {'oplist-obs'}
for o in range(10, 12):
    kinds[o] = {'code-obs'}
for o in range(12, 14):
    kinds[o] = {'data-obs'}
cov.loadmap.read_disks = lambda kb_dir: [('d1',)]
cov.read_sector_rows = lambda kb_dir: [('d1', 0, 0)]
cov.claim_kinds_by_sector = lambda kb_dir: {('d1', 0, 0): kinds}
args = type('Args', (), {'kb': tmp, 'list_unclaimed': False, 'top': 40})()
buf = io.StringIO()
with contextlib.redirect_stdout(buf):
    cov.cmd_report(args)
want_report = ('d1: read_nonuniform=256 claimed=14 code=12 oplist=10 data=2 text=0 '
               'record=0 sig=0 unclaimed=242\n')
if buf.getvalue() != want_report:
    fail('report line', repr(buf.getvalue()))
# A list that decodes on a run that ends in a bad op: no oplist row (the run is bad).
# Routine at $0320 (X) JSR $3000; $3000 is BRK, its list $3001: 18 16 05 FF, then
# $3005 = 02 (illegal). The run is bad, so the list is not a row; the bad op is.
bad_ram = bytearray(0x10000)
put(bad_ram, 0x0320, [0x20, 0x00, 0x30, 0x60])
put(bad_ram, 0x3000, [0x00, 0x18, 0x16, 0x05, 0xFF, 0x02])
bad_acc = bytearray(0x10000)
bad_acc[0x0320] = 1
bad_acc[0x3000] = 1
bad_prefix = os.path.join(tmp, 'syn3bad')
with open(bad_prefix + '.ram', 'wb') as f:
    f.write(bytes(bad_ram))
with open(bad_prefix + '.lc', 'wb') as f:
    f.write(bytes(0x4000))
with open(bad_prefix + '.acc', 'wb') as f:
    f.write(bytes(bad_acc))
bad_out = os.path.join(tmp, 'badpath3.tsv')
result = subprocess.run([sys.executable, REACH, '--image', bad_prefix, '--out', bad_out,
                         '--oplists', OPS], capture_output=True, text=True)
if result.returncode != 0:
    fail('reach exit on the bad-path image', result.returncode, result.stderr)
bad_text = open(bad_out, encoding='utf-8').read()
if 'oplist\t3001' in bad_text or 'oplist-bad' in bad_text:
    fail('an oplist row on a bad path', repr(bad_text))
if 'bad-op\t3005\t3005' not in bad_text:
    fail('the bad op is not reported', repr(bad_text))
print('reach --oplists: checks passed', file=sys.stderr)
T3
# --- T3 (end) ---

# --- T4: patches ---
# Synthetic image, bank 2. Triggers 00 with X flags at $1000, $2000, $3000.
# List A ($1001): 16 05 | 18 | FF, its arg $1002 has a W flag (written).
# List B ($2001): 16 07 | 18 | FF, its arg $2002 has a W flag and is the base
# of STA $2002,X at $8003 (written,static). Op $1003 is stored by STA $1003
# at $8000 (static). List C ($3001): 18 | FF, no W flags, no stores (no rows).
# A store to $1002 at $9000 is not in the reach claims, so it adds nothing.
python3 - "$re" "$tmp" <<'T4' || fail "patches checks"
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
OPLIST = os.path.join(re_dir, 'oplist.py')
prefix = os.path.join(tmp, 'pat')


def write(path, data):
    with open(path, 'wb') as f:
        f.write(data)


def run(*args):
    return subprocess.run([sys.executable, OPLIST, *args], capture_output=True, text=True)


def fail(*parts):
    print('oplist patches FAIL:', *parts, file=sys.stderr)
    sys.exit(1)


def put(mem, addr, data):
    mem[addr:addr + len(data)] = bytes(data)


ram = bytearray(0x10000)
lc = bytearray(0x4000)
acc = bytearray(0x10000)
put(ram, 0x1000, [0x00, 0x16, 0x05, 0x18, 0xFF])
put(ram, 0x2000, [0x00, 0x16, 0x07, 0x18, 0xFF])
put(ram, 0x3000, [0x00, 0x18, 0xFF])
put(ram, 0x8000, [0x8D, 0x03, 0x10, 0x9D, 0x02, 0x20])
put(ram, 0x9000, [0x8D, 0x02, 0x10])
for trig in (0x1000, 0x2000, 0x3000):
    acc[trig] = 1
acc[0x1002] = 4
acc[0x2002] = 4
write(prefix + '.ram', bytes(ram))
write(prefix + '.lc', bytes(lc))
write(prefix + '.acc', bytes(acc))
ops = os.path.join(tmp, 'pat-ops.tsv')
with open(ops, 'w', encoding='utf-8') as f:
    f.write('op\tlen_min\tname\n')
    f.write('18\t1\tCLC\n16\t2\tASL\n0D\t3\tORA\n')
scan = os.path.join(tmp, 'pat-scan.tsv')
result = run('scan', '--image', prefix, '--ops', ops, '--out', scan)
if result.returncode != 0:
    fail('scan', result.returncode, result.stderr)
reach = os.path.join(tmp, 'pat-reach.tsv')
with open(reach, 'w', encoding='utf-8') as f:
    f.write('kind\tstart\tend\tnote\n')
    f.write('static\t8000\t8005\t-\n')
out = os.path.join(tmp, 'pat-out.tsv')
result = run('patches', '--image', prefix, '--ops', ops, '--scan', scan,
             '--reach', reach, '--out', out)
if result.returncode != 0:
    fail('patches exit', result.returncode, result.stderr)
expected = (
    'list\tbyte\toffset\trole\thow\twriter\n'
    '1000\t1002\t1\targ\twritten\t-\n'
    '1000\t1003\t2\top\tstatic\t8000\n'
    '2000\t2002\t1\targ\twritten,static\t8003\n'
)
got = open(out, encoding='utf-8').read()
if got != expected:
    fail('patches rows', repr(got))
first = open(out, 'rb').read()
result = run('patches', '--image', prefix, '--ops', ops, '--scan', scan,
             '--reach', reach, '--out', out)
if open(out, 'rb').read() != first:
    fail('patches not idempotent')
# Without --reach there are no static rows; the written rows stay.
out2 = os.path.join(tmp, 'pat-out2.tsv')
result = run('patches', '--image', prefix, '--ops', ops, '--scan', scan, '--out', out2)
if result.returncode != 0 or open(out2, encoding='utf-8').read() != (
        'list\tbyte\toffset\trole\thow\twriter\n'
        '1000\t1002\t1\targ\twritten\t-\n'
        '2000\t2002\t1\targ\twritten\t-\n'):
    fail('patches without reach', repr(result.stderr))
print('oplist patches: checks passed', file=sys.stderr)
T4
# --- T4 (end) ---

# --- T5: interp class ---
# interp.py summary --kb keeps the hand column class, and keeps a count-0 row (an
# op that never ran, described from its routine) whole when the op is not in the traces.
interp="$re/interp.py"
t5="$tmp/t5"
mkdir -p "$t5/kb"
cat > "$t5/t.trace" <<'TRACE'
# interp trace v1
1000 01 3 1 0112130000000000
1003 02 2 1 0200000000000000
TRACE
tr ' ' '\t' > "$t5/kb/ops.tsv" <<'EOT'
op count len_min len_max lens flow class routine name confidence evidence comment
01 99 1 1 1 - draw 9522 fill observed interp:old.trace hand-comment
04 0 3 3 3 - store 9C67 load_page inferred code:9C67 untraced
05 7 1 1 1 - menu - Hand observed interp:old.trace note
06 0 - - - - - - - - - -
EOT
"$interp" summary "$t5/t.trace" --kb "$t5/kb" > /dev/null 2> "$t5/err" || fail "T5: summary --kb failed"
tr ' ' '\t' > "$t5/want" <<'EOT'
op count len_min len_max lens flow class routine name confidence evidence comment
01 1 3 3 3 next draw - fill observed interp:t.trace hand-comment
02 1 2 2 2 - - - - - interp:t.trace -
04 0 3 3 3 - store 9C67 load_page inferred code:9C67 untraced
05 0 - - - - menu - Hand observed - note
EOT
cmp "$t5/kb/ops.tsv" "$t5/want" || fail "T5: class or untraced rows not kept"
cp "$t5/kb/ops.tsv" "$t5/first"
"$interp" summary "$t5/t.trace" --kb "$t5/kb" > /dev/null 2>&1
cmp "$t5/kb/ops.tsv" "$t5/first" || fail "T5: second run changed ops.tsv"
# --- T5 (end) ---

# --- T8: collect ---
# Synthetic knowledge base and work directory. Disk d1: track 0 sector 0 is
# copied to $2000 (full hit: a list at $2010 has a disk location); sector 1 is
# copied to $2400 with its first quarter changed (quarter hit: a list at $2480
# has one). Image Itest8: a list at $1000 (RAM only, BRK at $0FFF, X), a static
# list at $3000 (reach row), a list with op 5D (len_min -) at $5000, and a
# zero-page list at $0010 (BRK at $000F). Image Itest8b: the list at $1000 has
# op 19 instead of 18 (a patched op byte), the list at $3000 has length 6.
python3 - "$re" "$tmp" <<'T8' || fail "T8: collect checks"
import hashlib
import os
import subprocess
import sys

re_dir, tmp = sys.argv[1], sys.argv[2]
OPLIST = os.path.join(re_dir, 'oplist.py')
kbd = os.path.join(tmp, 'kb8')
work = os.path.join(tmp, 'work8')
os.makedirs(kbd)
os.makedirs(work)


def run(*args, ok=True):
    result = subprocess.run([sys.executable, OPLIST, *args], capture_output=True, text=True)
    if ok and result.returncode != 0:
        raise SystemExit(f'oplist {args[0]} failed: {result.stderr}')
    return result


def write(path, data):
    with open(path, 'wb') as f:
        f.write(data)


def tsv(path, rows):
    with open(path, 'w') as f:
        for row in rows:
            f.write('\t'.join(row) + '\n')


disk = bytearray(143360)
sector0 = bytearray((i * 7 + 3) & 0xFF for i in range(256))
sector0[0x0F] = 0x00
sector0[0x10:0x17] = bytes([0x18, 0x16, 0x05, 0x0D, 0x01, 0x02, 0xFF])
sector1 = bytearray((i * 5 + 1) & 0xFF for i in range(256))
sector1[0x7F] = 0x00
sector1[0x80:0x84] = bytes([0x18, 0x16, 0x05, 0xFF])
disk[0:256] = sector0
disk[256:512] = sector1
disk_path = os.path.join(tmp, 'd1.dsk')
write(disk_path, bytes(disk))
tsv(os.path.join(kbd, 'disks.tsv'), [
    ['disk', 'file', 'bytes', 'sha256', 'format'],
    ['d1', 'd1.dsk', str(len(disk)), hashlib.sha256(bytes(disk)).hexdigest(), 'dsk-dos33'],
])
tsv(os.path.join(kbd, 'images.tsv'), [['image', 'main_hash'], ['Itest8', '-'], ['Itest8b', '-']])
tsv(os.path.join(kbd, 'ops.tsv'), [
    ['op', 'count', 'len_min', 'class', 'name', 'confidence'],
    ['18', '1', '1', 'draw', 'one', 'observed'],
    ['19', '1', '1', 'menu', 'alt', 'observed'],
    ['16', '1', '2', 'text', 'two', 'observed'],
    ['0D', '1', '3', 'store', 'three', 'observed'],
    ['5D', '0', '-', 'store', 'nolen', 'hypothesis'],
])
ops = os.path.join(kbd, 'ops.tsv')

ram = bytearray(0x10000)
ram[0x2000:0x2100] = sector0
ram[0x2400:0x2500] = sector1
ram[0x2400:0x2440] = bytes(range(0x40))  # first quarter of the copy changed
ram[0x1000:0x1004] = bytes([0x18, 0x16, 0x09, 0xFF])
ram[0x3000:0x3004] = bytes([0x18, 0x16, 0x05, 0xFF])
ram[0x0FFF] = 0x00
ram[0x2FFF] = 0x00
ram[0x4FFF] = 0x00
ram[0x247F] = 0x00
ram[0x5000:0x5002] = bytes([0x5D, 0xFF])
ram[0x000F] = 0x00
ram[0x0010:0x0012] = bytes([0x18, 0xFF])
acc = bytearray(0x10000)
for addr in (0x0FFF, 0x200F, 0x4FFF, 0x247F, 0x000F):
    acc[addr] |= 1  # X
acc[0x2012] |= 4  # W: the list's argument byte at $2012 is written
prefix_a = os.path.join(work, 'Itest8')
write(prefix_a + '.ram', bytes(ram))
write(prefix_a + '.lc', bytes(0x4000))
write(prefix_a + '.acc', bytes(acc))
tsv(prefix_a + '.b1.reach.tsv', [
    ['kind', 'start', 'end', 'note'],
    ['oplist', '3000', '3003', '2 ops'],
])

# Image B: op 18 at $1000 is 19; the list at $3000 is 18 16 05 16 01 FF, X-flagged.
ram_b = bytearray(ram)
ram_b[0x1000] = 0x19
ram_b[0x3000:0x3006] = bytes([0x18, 0x16, 0x05, 0x16, 0x01, 0xFF])
acc_b = bytearray(acc)
acc_b[0x2FFF] |= 1
prefix_b = os.path.join(work, 'Itest8b')
write(prefix_b + '.ram', bytes(ram_b))
write(prefix_b + '.lc', bytes(0x4000))
write(prefix_b + '.acc', bytes(acc_b))

# A 5D list is not a row; the list at $1000 is scanned in both banks (one row).
for image, banks in (('Itest8', (1, 2)), ('Itest8b', (1, 2))):
    prefix = os.path.join(work, image)
    for bank in banks:
        run('scan', '--image', prefix, '--bank', str(bank), '--ops', ops,
            '--out', f'{prefix}.b{bank}.scan.tsv')
    args = ['patches', '--image', prefix, '--bank', '1', '--ops', ops,
            '--scan', f'{prefix}.b1.scan.tsv', '--out', f'{prefix}.b1.patches.tsv']
    if os.path.exists(f'{prefix}.b1.reach.tsv'):
        args += ['--reach', f'{prefix}.b1.reach.tsv']
    run(*args)
with open(f'{prefix_a}.b1.scan.tsv') as f:
    scan_text = f.read()
if 'unknown:5D' not in scan_text or '\tok' not in scan_text:
    raise SystemExit('T8: scan did not give ok and unknown:5D rows')

run('collect', '--kb', kbd, '--work', work, f'd1={disk_path}')
out = os.path.join(kbd, 'oplists.tsv')
with open(out) as f:
    lines = f.read().splitlines()
header = lines[0].split('\t')
if header != ['disk', 'track', 'sector', 'offset', 'ram', 'length', 'ops', 'class',
              'patched', 'refs', 'routine', 'name', 'confidence', 'evidence']:
    raise SystemExit(f'T8: header {header}')
rows = [dict(zip(header, line.split('\t'))) for line in lines[1:]]
got = [(r['disk'], r['ram'], r['length'], r['ops'], r['class'], r['patched'], r['confidence'])
       for r in rows]
want = [
    ('d1', '2010', '7', '18,16,0D', 'draw,store,text', '02', 'observed'),
    ('d1', '2480', '4', '18,16', 'draw,text', '-', 'observed'),
    ('-', '1000', '4', '?,16', 'text', '00', 'observed'),
    ('-', '3000', '4', '18,16', 'draw,text', '-', 'inferred'),
    ('-', '3000', '6', '18,16,16', 'draw,text', '-', 'observed'),
]
if got != want:
    raise SystemExit(f'T8: rows {got}\nwant {want}')
if (rows[1]['track'], rows[1]['sector'], rows[1]['offset']) != ('00', '01', '80'):
    raise SystemExit(f'T8: quarter-hit location is {rows[1]}')
if rows[0]['evidence'] != 'oplist:Itest8,+1':
    raise SystemExit(f'T8: disk row evidence {rows[0]["evidence"]!r}')
if rows[2]['evidence'] != 'oplist:Itest8,+1' or rows[3]['evidence'] != 'oplist:Itest8':
    raise SystemExit('T8: evidence of the ram rows is wrong')
if any('5D' in r['ops'] for r in rows):
    raise SystemExit('T8: a list with op 5D was written')
if 'skipped 1 zero-page' not in run('collect', '--kb', kbd, '--work', work,
                                    f'd1={disk_path}').stderr:
    raise SystemExit('T8: the zero-page list was not skipped and counted')
# Hand columns are keyed by location and length; a second run keeps them and the bytes.
fields = lines[1].split('\t')
fields[header.index('refs')] = 'call at 2000'
fields[header.index('routine')] = 'sub_x'
fields[header.index('name')] = 'name_x'
lines[1] = '\t'.join(fields)
with open(out, 'w') as f:
    f.write('\n'.join(lines) + '\n')
run('collect', '--kb', kbd, '--work', work, f'd1={disk_path}')
first = open(out, 'rb').read()
run('collect', '--kb', kbd, '--work', work, f'd1={disk_path}')
if open(out, 'rb').read() != first:
    raise SystemExit('T8: collect is not idempotent')
if '\tcall at 2000\tsub_x\tname_x\t' not in first.decode():
    raise SystemExit('T8: hand columns were not kept')
print('collect checks passed')
T8
# --- T8 (end) ---

echo "re-oplist-test: ok"
