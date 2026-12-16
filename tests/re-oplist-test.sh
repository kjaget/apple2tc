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

echo "re-oplist-test: ok"
