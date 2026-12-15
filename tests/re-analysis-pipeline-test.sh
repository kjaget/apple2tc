#!/bin/bash
# The whole P2 pipeline on the tracked dsk/dos33.dsk (P2 T12): frames, two runs
# (disk log, then snapshots with access flags), images, reach for both language-card
# banks, up to three rounds of dispatch with reach, gaps, datafind, and coverage;
# then the P3 steps: text, signatures, coverage --rebuild, zero-page use and
# fingerprint (P3 T14). Nothing in it is game-specific: it checks that the pipeline is general.
set -euo pipefail

if [ "$#" -ne 1 ]; then
  echo "Usage: $0 <build-dir>" >&2
  exit 2
fi

build=$(cd "$1" && pwd)
cd "$(dirname "$0")"
here=$(pwd)
a2run=$build/tools/a2run/a2run
re=$here/../tools/re
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() {
  echo "FAIL: $*" >&2
  exit 1
}

python3 - "$re" "$a2run" "$here/../dsk/dos33.dsk" "$tmp" <<'PY' || fail "P2 pipeline (see above)"
import filecmp
import os
import shutil
import subprocess
import sys

re_dir, a2run, dsk, tmp = sys.argv[1:5]
PY = sys.executable
ROUNDS = 3
DISKS = [f'dos={dsk}']


def fail(what, detail=''):
    raise SystemExit(f'FAIL {what} {detail}')


def run(cmd, stdout_path=None, check=True):
    if stdout_path:
        with open(stdout_path, 'w', encoding='utf-8', newline='\n') as f:
            result = subprocess.run(cmd, stdout=f, stderr=subprocess.PIPE, text=True)
    else:
        result = subprocess.run(cmd, capture_output=True, text=True)
    if check and result.returncode != 0:
        fail('command failed', f'{" ".join(cmd)}\n{result.stderr}')
    return result


def tool(name, *args, stdout_path=None):
    return run([PY, os.path.join(re_dir, name), *args], stdout_path=stdout_path)


def read_tsv(path):
    if not os.path.exists(path):
        return [], []
    with open(path, encoding='utf-8') as f:
        lines = f.read().splitlines()
    if not lines:
        return [], []
    header = lines[0].split('\t')
    return header, [line.split('\t') for line in lines[1:] if line]


def write_lines(path, lines):
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        for line in lines:
            f.write(line + '\n')


def reach_claims(path):
    """(obs bytes, claimed bytes) of a reach.py output."""
    _, rows = read_tsv(path)
    obs, claimed = set(), set()
    for kind, start, end, _note in rows:
        if kind not in ('obs', 'static'):
            continue
        span = range(int(start, 16), int(end, 16) + 1)
        claimed.update(span)
        if kind == 'obs':
            obs.update(span)
    return obs, claimed


def pipeline(d):
    """Steps 1-5 of T12, then reach, dispatch, gaps, datafind and coverage. Returns the KB dir."""
    kb = os.path.join(d, 'kb')
    work = os.path.join(d, 'work')
    os.makedirs(work)
    tool('kb.py', 'init', '--kb', kb, *DISKS)
    with open(os.path.join(kb, 'recordings.tsv'), 'a', encoding='utf-8') as f:
        f.write('boot\t-\t600\tdos\t-\t-\t-\t-\tboot only\n')

    def rerun(*extra):
        return run([PY, os.path.join(re_dir, 'rerun.py'), '--kb', kb, '--a2run', a2run,
                    *DISKS, 'boot', '--', *extra])

    log = os.path.join(d, 'log')
    rerun(f'--disk-log={log}', f'--hash-frames={d}/h1')
    frames = os.path.join(d, 'frames')
    kinds = os.path.join(d, 'kinds')
    # --periodic 20: with the default (50000) this boot is one interval from frame 101 to
    # 599, its code is loaded and run inside it, and every executed flag is dropped.
    tool('images.py', 'frames', log, '--frames', '600', '--periodic', '20', stdout_path=frames)
    tool('images.py', 'frames', log, '--frames', '600', '--periodic', '20', '--kinds',
         stdout_path=kinds)
    snap = os.path.join(d, 'snap')
    os.makedirs(snap)
    rerun(f'--snapshot-frames={frames}', f'--snapshot-dir={snap}', '--access-map',
          f'--hash-frames={d}/h2')
    if not filecmp.cmp(f'{d}/h1', f'{d}/h2', shallow=False):
        fail('taking snapshots changed the run')
    tool('images.py', 'build', '--kb', kb, '--recording', 'boot', '--snap', snap,
         '--kinds', kinds, '--out', work)

    _, image_rows = read_tsv(os.path.join(kb, 'images.tsv'))
    ids = [row[0] for row in image_rows]
    for image_id in ids:
        analyse_image(work, image_id)

    # Not in the plan's steps: coverage.py only sees the read sectors that loads.tsv
    # places in RAM, and without this step loads.tsv is empty and the report is vacuous.
    loads = os.path.join(d, 'loads.tsv')
    tool('loadmap.py', 'locate', '--kb', kb, '--recording', 'boot', '--log', log,
         '--snap', snap, '--out', loads, *DISKS)
    tool('loadmap.py', 'apply', '--kb', kb, loads)

    tool('coverage.py', 'collect', '--kb', kb, '--work', work, *DISKS)
    tool('coverage.py', 'classify', '--kb', kb)
    tool('coverage.py', 'report', '--kb', kb, '--list-unclaimed', '--top', '40',
         stdout_path=os.path.join(d, 'coverage.txt'))
    return kb, work, ids


def analyse_image(work, image_id):
    """Reach for both banks, dispatch rounds, gaps, datafind, keys: per bank files in WORK."""
    prefix = os.path.join(work, image_id)
    for bank in (1, 2):
        b = f'{work}/{image_id}.b{bank}'
        seeds = set()
        tables = set()
        reach_file = f'{b}.reach.tsv'
        seeds_file = f'{b}.seeds'

        def reach(out):
            cmd = [PY, os.path.join(re_dir, 'reach.py'), '--image', prefix,
                   '--bank', str(bank), '--out', out]
            if seeds:
                write_lines(seeds_file, [f'{s:04X}' for s in sorted(seeds)])
                cmd += ['--seeds', seeds_file]
            run(cmd)

        reach(reach_file)
        for rnd in range(1, ROUNDS + 1):
            _, claimed = reach_claims(reach_file)
            new = set()
            for sub in ('indirect', 'rts', 'ptrtab'):
                out = f'{b}.{sub}.{rnd}.tsv'
                seed_out = f'{b}.{sub}.{rnd}.seeds'
                tool('dispatch.py', sub, '--image', prefix, '--bank', str(bank),
                     '--reach', reach_file, '--seeds-out', seed_out, stdout_path=out)
                _, rows = read_tsv(out)
                for row in rows:
                    if row[0] == 'table':
                        tables.add('\t'.join(row))
                if os.path.exists(seed_out):
                    with open(seed_out, encoding='utf-8') as f:
                        for line in f.read().split():
                            addr = int(line, 16)
                            if addr not in claimed:
                                new.add(addr)
            seeds.update(new)
            if not new:
                break
            reach(reach_file)
        # The last dispatch may have added seeds: make the reach output reflect them.
        reach(reach_file)
        with open(f'{b}.tables.tsv', 'w', encoding='utf-8', newline='\n') as f:
            f.write('kind\tstart\tend\tnote\n')
            for row in sorted(tables):
                f.write(row + '\n')
        tool('dispatch.py', 'keys', '--image', prefix, '--bank', str(bank),
             '--reach', reach_file, stdout_path=f'{b}.keys.tsv')
        tool('gaps.py', '--image', prefix, '--bank', str(bank), '--reach', reach_file,
             '--tables', f'{b}.tables.tsv', stdout_path=f'{b}.gaps.tsv')
        tool('datafind.py', 'strings', '--image', prefix, '--bank', str(bank),
             '--reach', reach_file, stdout_path=f'{b}.strings.tsv')
        tool('datafind.py', 'tables', '--image', prefix, '--bank', str(bank),
             '--reach', reach_file, stdout_path=f'{b}.data.tsv')


def check_run(kb, work, ids, d):
    """The checks of T12 step 4, on one finished run."""
    sys.path.insert(0, re_dir)
    import op6502

    # Every executed opcode is legal in op6502 (this checks the table against the emulator).
    checked = 0
    illegal = []
    for image_id in ids:
        prefix = os.path.join(work, image_id)
        with open(prefix + '.ram', 'rb') as f:
            ram = f.read()
        with open(prefix + '.lc', 'rb') as f:
            lc = f.read()
        # An image from the first snapshot of the run has no .acc: its flags are discarded (T3).
        if not os.path.exists(prefix + '.acc'):
            continue
        with open(prefix + '.acc', 'rb') as f:
            acc = f.read()
        for index, flags in enumerate(acc):
            if not flags & 1:
                continue
            opcode = ram[index] if index < 0xC000 else lc[index - 0xC000]
            checked += 1
            if not op6502.OPS[opcode].legal:
                illegal.append((image_id, hex(index), opcode))
    if illegal:
        fail('illegal executed opcodes', illegal[:10])
    print(f'checked {checked} executed opcodes: all legal')

    _, access = read_tsv(os.path.join(kb, 'access.tsv'))
    _, claims = read_tsv(os.path.join(kb, 'claims.tsv'))
    for row in access + claims:
        if int(row[3], 16) > int(row[4], 16):
            fail('a row with start > end', row)

    code_obs = [r for r in claims if r[5] == 'code-obs']
    if not code_obs:
        fail('no code-obs row')

    flags_at = {}
    for disk, track, sector, start, end, letters, _ in access:
        for o in range(int(start, 16), int(end, 16) + 1):
            flags_at[(disk, track, sector, o)] = letters
    for disk, track, sector, start, end, _kind, _ in code_obs:
        for o in range(int(start, 16), int(end, 16) + 1):
            letters = flags_at.get((disk, track, sector, o), '')
            if 'X' not in letters and 'x' not in letters:
                fail('code-obs byte without X or x', (disk, track, sector, hex(o)))

    # The known-flag analysis never loses an executed instruction.
    for image_id in ids:
        for bank in (1, 2):
            b = f'{work}/{image_id}.b{bank}'
            obs_flags, _ = reach_claims(f'{b}.reach.tsv')
            prefix = os.path.join(work, image_id)
            out = f'{b}.noflags.tsv'
            run([PY, os.path.join(re_dir, 'reach.py'), '--image', prefix, '--bank', str(bank),
                 '--no-flags', '--out', out] + (
                    ['--seeds', f'{b}.seeds'] if os.path.exists(f'{b}.seeds') else []))
            obs_nf, _ = reach_claims(out)
            if obs_flags != obs_nf:
                fail('obs claims differ with and without --no-flags', (image_id, bank))
    return code_obs


def measure(d, kb):
    """Bytes by claim kind, and the unclaimed read non-uniform bytes, from coverage."""
    _, claims = read_tsv(os.path.join(kb, 'claims.tsv'))
    counts = {}
    for row in claims:
        size = int(row[4], 16) - int(row[3], 16) + 1
        counts[row[5]] = counts.get(row[5], 0) + size
    report = open(os.path.join(d, 'coverage.txt'), encoding='utf-8').read()
    return counts, report.splitlines()[0]


def compare_runs(first, second):
    for name in ('access.tsv', 'claims.tsv', 'images.tsv', 'sectors.tsv'):
        if not filecmp.cmp(os.path.join(first, 'kb', name), os.path.join(second, 'kb', name),
                           shallow=False):
            fail('two runs differ', name)


def derived(d, kb, work):
    """P3 T14 step 2: text, signatures, coverage rebuild, zero-page use and fingerprint.

    Returns the coverage report line before and after --rebuild."""
    tool('textfind.py', 'write', '--kb', kb, *DISKS)
    tool('sigscan.py', 'disks', '--kb', kb, '--out', os.path.join(kb, 'sigs.tsv'), *DISKS)
    before = run([PY, os.path.join(re_dir, 'coverage.py'), 'report', '--kb', kb]).stdout
    tool('coverage.py', 'collect', '--kb', kb, '--work', work, '--rebuild', *DISKS)
    tool('coverage.py', 'classify', '--kb', kb, '--rebuild')
    after = run([PY, os.path.join(re_dir, 'coverage.py'), 'report', '--kb', kb]).stdout
    tool('zpuse.py', '--work', work, stdout_path=os.path.join(d, 'zpuse.tsv'))
    tool('fingerprint.py', '--kb', kb, '--only-unexplained', *DISKS,
         stdout_path=os.path.join(d, 'fingerprint.tsv'))
    return before.splitlines()[0], after.splitlines()[0]


def p3_checks(d, kb):
    """P3 T14 step 3: signature rows, hi strings, zero-page sites and the fingerprint header."""
    _, sigs = read_tsv(os.path.join(kb, 'sigs.tsv'))
    for sig, offset in (('nib62-write', '29'), ('nib62-read', '96')):
        if not any(r[0] == sig and r[1] == 'dos' and r[2] == '00' and r[3] == '04'
                   and r[4] == offset for r in sigs):
            fail('sigs.tsv has no row', (sig, 'dos', '00', '04', offset))
    _, strings = read_tsv(os.path.join(kb, 'strings.tsv'))
    hi = sum(1 for r in strings if r[5] == 'hi')
    print(f'strings.tsv: {len(strings)} rows, {hi} of them hi')
    # Floor: half of the measured hi count on dos33.dsk (97, was 185 before T18b).
    if hi < 48:
        fail('hi strings below the floor of 48 (half of the measured 97)', hi)
    header, zp = read_tsv(os.path.join(d, 'zpuse.tsv'))
    if header[:2] != ['zz', 'izy'] or not any(int(r[1]) > 0 for r in zp):
        fail('zpuse.py lists no izy zero-page address', header)
    with open(os.path.join(d, 'fingerprint.tsv'), encoding='utf-8') as f:
        first = f.readline().rstrip('\n')
    if not first.startswith('disk\ttrack\tsector\tclass\t'):
        fail('fingerprint.py prints no header', first)


d1 = os.path.join(tmp, 'run1')
d2 = os.path.join(tmp, 'run2')
os.makedirs(d1)
os.makedirs(d2)
kb1, work1, ids1 = pipeline(d1)
print(f'images: {len(ids1)}')
code_obs = check_run(kb1, work1, ids1, d1)
counts, report_line = measure(d1, kb1)
print('measured bytes by claim kind:', {k: counts[k] for k in sorted(counts)})
print('coverage:', report_line)
print(f'code-obs rows: {len(code_obs)}')
# Floor with room: measured 1331 code-obs bytes on the first real run; half of that.
if counts.get('code-obs', 0) < 665:
    fail('code-obs bytes below the floor of 665 (half of the measured 1331)',
         counts.get('code-obs', 0))
# The coverage report must see read sectors and claimed bytes, or it checks nothing.
fields = dict(f.split('=') for f in report_line.split(': ', 1)[1].split())
if int(fields['read_nonuniform']) == 0 or int(fields['claimed']) == 0:
    fail('coverage report sees no read non-uniform sectors or no claimed bytes', report_line)

kb2, work2, ids2 = pipeline(d2)
compare_runs(d1, d2)
print('second run: access.tsv, claims.tsv, images.tsv and sectors.tsv identical')

# P3 T14: the P3 data tools on the same disk, in both runs.
before1, after1 = derived(d1, os.path.join(d1, 'kb'), work1)
p3_checks(d1, os.path.join(d1, 'kb'))
before2, after2 = derived(d2, os.path.join(d2, 'kb'), work2)
p3_checks(d2, os.path.join(d2, 'kb'))
print('coverage before --rebuild:', before1)
print('coverage after --rebuild:', after1)
if (before1, after1) != (before2, after2):
    fail('the two runs report different coverage', (before1, after1, before2, after2))
# The P3 outputs must repeat too: the rebuilt claims, the strings, the signatures and the sectors.
for name in ('access.tsv', 'claims.tsv', 'images.tsv', 'sectors.tsv', 'strings.tsv', 'sigs.tsv'):
    if not filecmp.cmp(os.path.join(d1, 'kb', name), os.path.join(d2, 'kb', name), shallow=False):
        fail('two runs differ after the P3 steps', name)
for name in ('zpuse.tsv', 'fingerprint.tsv'):
    if not filecmp.cmp(os.path.join(d1, name), os.path.join(d2, name), shallow=False):
        fail('two runs differ after the P3 steps', name)
print('P3 steps: strings.tsv, sigs.tsv, zpuse, fingerprint and the rebuilt coverage identical')
PY

echo "re-analysis-pipeline-test: ok"
