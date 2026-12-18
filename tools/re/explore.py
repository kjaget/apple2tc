#!/usr/bin/env python3
"""Fork explorer: expand saved machine states key by key and record what is new.

A root is a node at depth 0: a state reached from power-on by a prefix of a
probe-stamped key file (a .pkeys file), or a state file given as it is. A node
is a state file (OUT/states/NODE.a2st) with its poll count. A run restores a
node, delivers one key at the first poll, stops at the next poll and saves the
state. Its state is a new node (status new), a node that exists already (dup:
the state hash, with the exclude files' bytes zeroed, is the same), or nothing
(fail: a2run exited with an error; timeout: the stop was not reached). A round
is one `run` call: it expands the best unexpanded nodes (score, then depth,
then node id) until N runs are done. A run's score is its new_code: the number
of code keys (an executed address and the three bytes there, from the access
maps of the run's snapshots) not seen in an earlier run.

  explore.py probe --waits FILE --stop-at S
  explore.py root OUT ID (--pkeys FILE --count K | --state FILE) --a2run A2
             --waits FILE [--max-frames F] -- A2RUN_ARGS
  explore.py run OUT --a2run A2 --waits FILE --keys K,K,... --runs N
             [--max-depth D] [--max-frames F] [--exclude FILE]...
             [--probe-extra FILE] [-j J] -- A2RUN_ARGS
  explore.py path OUT NODE --dir DIR
  explore.py keys OUT.pkeys --path K.K.K (--pkeys FILE --count K | --polls P)
  explore.py export OUT
  explore.py summary OUT

Files in OUT: roots.tsv, nodes.tsv, runs.tsv, code.tsv, states/NODE.a2st,
roots/ID.pkeys, out/RUN.txt (probe output), snaps/RUN/ (runs with new code
only), waits.tsv and probe-extra.txt (what the probes are made of; `path`
uses them). Exit 2 for bad input, 1 when an a2run of a root fails.

`keys` writes a probe-stamped key file for a path of keys from a state or
from a root's key file, without a run. Its stamps: with --pkeys, the header
and the first K lines of FILE are copied and P0 = (stamp of line K) + 1, or
1 when K is 0; with --polls P, the header is HEADER and P0 = P. Key i (from 0)
of --path gets stamp P0 + 1 + 2i. It prints `stop S`, S = P0 + 2n for n path
keys. A path of `-` has no keys.
"""

import argparse
import concurrent.futures
import os
import re
import shutil
import subprocess
import sys

import checkpoint
import kb
import statefile

HEADER = '# probe-stamped keys; explore.py'
HEADER_PREFIX = '# probe-stamped keys'
ROOT_COLS = ['root', 'kind', 'source', 'count', 'stop', 'node']
NODE_COLS = ['node', 'root', 'parent', 'run', 'depth', 'hash', 'polls', 'score', 'expanded']
RUN_COLS = ['run', 'round', 'parent', 'key', 'status', 'node', 'new_code', 'frames', 'ckpts']
CODE_COLS = ['key', 'run']
SNAP_EVERY = 20
RAM_SIZE = 0x10000
LC_SIZE = 0x4000
FLAG_X = 1
ID_RE = re.compile(r'[A-Za-z0-9_-]+')


def die(message, status=2):
    kb.die(message, status)


def probe_text(waits, stop_at, extra=''):
    """The explore probe: count polls, deliver keys, stop at STOP_AT, list checkpoints."""
    rows = checkpoint.read_table(waits, checkpoint.WAITS_HEADER, 'waits file')
    polls, ckpts, seen = [], [], set()
    for row in rows:
        site = row['site']
        if not checkpoint.HEX4.fullmatch(site):
            die(f'error: site {site!r} is not four hex digits')
        if site in seen:
            die(f'error: site {site} is listed more than once')
        seen.add(site)
        if row['role'] == 'poll':
            polls.append((site.upper(), row['guard']))
        elif row['role'] == 'ckpt':
            ckpts.append((site.upper(), row['guard']))
        else:
            die(f'error: site {site}: role {row["role"]!r} is not poll or ckpt')
        checkpoint.parse_guard(site, row['guard'])
    if not ckpts:
        die('error: the waits file has no ckpt row')
    polls.sort()
    ckpts.sort()
    out = [f'# explore probe: waits {os.path.basename(waits)}, stop at {stop_at}',
           'counter polls', 'counter n', '']
    for site, guard in polls:
        address = int(site, 16)
        gb = checkpoint.parse_guard(site, guard)
        params = ', '.join(f'g{i} = peek8(${address + i:04X})' for i in range(len(gb)))
        cond = ' && '.join(f'g{i} == ${b:02X}' for i, b in enumerate(gb))
        body = ['inc polls', 'key polls', f'if (polls >= {stop_at}) {{', '  stop', '}']
        out.append(f'probe poll_{site}({params}) {{')
        if cond:
            out.append(f'  if ({cond}) {{')
            out.extend(f'    {line}' for line in body)
            out.append('  }')
        else:
            out.extend(f'  {line}' for line in body)
        out.append('}')
        out.append(f'install poll_{site} at ${site}')
        out.append('')
    terms = []
    for site, guard in ckpts:
        address = int(site, 16)
        term = f'pc == ${site}'
        for i, b in enumerate(checkpoint.parse_guard(site, guard)):
            term += f' && peek8(${address + i:04X}) == ${b:02X}'
        terms.append(f'({term})')
    out.append('probe ckpt() {')
    out.append(f'  if ({" || ".join(terms)}) {{')
    out.append('    inc n')
    out.append('    printf("C %u %u %04X\\n", n, polls, pc)')
    out.append('  }')
    out.append('}')
    for site, _ in ckpts:
        out.append(f'install ckpt at ${site}')
    text = '\n'.join(out) + '\n'
    if extra:
        text += extra
        if not extra.endswith('\n'):
            text += '\n'
    return text


def cmd_probe(args):
    sys.stdout.write(probe_text(args.waits, args.stop_at))
    return 0


# ---- tables -----------------------------------------------------------------

def table_path(out, name):
    return os.path.join(out, name)


def load_table(out, name, cols):
    path = table_path(out, name)
    if not os.path.exists(path):
        return []
    header, rows = kb.read_tsv(path)
    if header != cols:
        die(f'error: {path}: unexpected header')
    return [dict(zip(cols, r)) for r in rows]


def save_table(out, name, cols, rows):
    kb.write_tsv(table_path(out, name), cols, [[str(r[c]) for c in cols] for r in rows])


class Store:
    """The four tables of an exploration directory."""

    def __init__(self, out):
        self.out = out
        self.roots = load_table(out, 'roots.tsv', ROOT_COLS)
        self.nodes = load_table(out, 'nodes.tsv', NODE_COLS)
        self.runs = load_table(out, 'runs.tsv', RUN_COLS)
        self.code = {r['key']: r['run'] for r in load_table(out, 'code.tsv', CODE_COLS)}

    def save_roots(self):
        save_table(self.out, 'roots.tsv', ROOT_COLS, self.roots)

    def save_nodes(self):
        save_table(self.out, 'nodes.tsv', NODE_COLS, self.nodes)

    def save_runs(self):
        save_table(self.out, 'runs.tsv', RUN_COLS, self.runs)

    def save_code(self):
        rows = [{'key': k, 'run': v} for k, v in sorted(self.code.items())]
        save_table(self.out, 'code.tsv', CODE_COLS, rows)

    def node(self, node_id):
        for n in self.nodes:
            if n['node'] == str(node_id):
                return n
        die(f'error: no node {node_id}')

    def next_node(self):
        return max([int(n['node']) for n in self.nodes], default=0) + 1

    def next_run(self):
        return max([int(r['run']) for r in self.runs], default=0) + 1

    def state_path(self, node_id):
        return os.path.join(self.out, 'states', f'{node_id}.a2st')


def stored_text(out, name, given, what):
    """Keep GIVEN (a file path or None) as OUT/NAME; return the stored text ('' if none)."""
    path = os.path.join(out, name)
    stored = None
    if os.path.exists(path):
        with open(path, encoding='utf-8') as f:
            stored = f.read()
    if given is None:
        return stored or ''
    try:
        with open(given, encoding='utf-8') as f:
            text = f.read()
    except OSError as err:
        die(f'error: cannot read {what} {given}: {err.strerror}')
    if stored is not None and stored != text:
        die(f'error: {what} {given} differs from the one in {out}')
    os.makedirs(out, exist_ok=True)
    with open(path, 'w', encoding='utf-8') as f:
        f.write(text)
    return text


# ---- a2run -------------------------------------------------------------------

def run_a2run(a2run, a2args, extra, tmp):
    """Run A2RUN with the given arguments; return its exit status."""
    cmd = [a2run] + a2args + extra
    with open(os.path.join(tmp, 'a2run.log'), 'wb') as log:
        return subprocess.run(cmd, stdin=subprocess.DEVNULL, stdout=log, stderr=log).returncode


def counter(sections, name, path):
    for line in statefile.info_lines(sections):
        parts = line.split()
        if len(parts) == 3 and parts[0] == 'counter' and parts[1] == name:
            try:
                return int(parts[2], 0)
            except ValueError:
                die(f'error: {path}: counter {name} is not a number')
    die(f'error: {path}: no counter {name}')


def write_keys(path, header, lines):
    with open(path, 'w') as f:
        f.write(header + '\n')
        for stamp, key in lines:
            f.write(f'{stamp} {key}\n')


def read_pkeys(path):
    """Return (header, [(stamp, key)]) of a .pkeys file."""
    try:
        with open(path) as f:
            lines = f.read().split('\n')
    except OSError as err:
        die(f'error: cannot read {path}: {err.strerror}')
    if not lines or not lines[0].startswith(HEADER_PREFIX):
        die(f'error: {path}: first line is not a probe-stamped keys header')
    keys = []
    for line in lines[1:]:
        if not line.strip():
            continue
        parts = line.split()
        if len(parts) != 2 or not all(p.isdigit() for p in parts):
            die(f'error: {path}: malformed key line {line!r}')
        keys.append((int(parts[0]), int(parts[1])))
    return lines[0], keys


def snap_list(path, max_frames):
    with open(path, 'w') as f:
        for frame in range(SNAP_EVERY, max_frames + 1, SNAP_EVERY):
            f.write(f'{frame}\n')


def code_keys(snapdir):
    """Return (ordered list of code keys in run order, number of frames) of a snapshot dir."""
    keys, seen = [], set()
    frames = 0
    stems = sorted({f.split('.')[0] for f in os.listdir(snapdir) if f.endswith('.acc')})
    for stem in stems:
        frames = max(frames, int(stem) + 1)
        with open(os.path.join(snapdir, stem + '.acc'), 'rb') as f:
            acc = f.read()
        with open(os.path.join(snapdir, stem + '.ram'), 'rb') as f:
            ram = f.read()
        with open(os.path.join(snapdir, stem + '.lc'), 'rb') as f:
            lc = f.read()
        for i, flags in enumerate(acc):
            if not flags & FLAG_X:
                continue
            if i < 0xC000:
                data = ram[i:i + 3]
            else:
                data = lc[i - 0xC000:i - 0xC000 + 3]
            key = f'{i:04X}:{data.hex().upper()}'
            if key not in seen:
                seen.add(key)
                keys.append(key)
    return keys, frames


# ---- root ---------------------------------------------------------------------

def split_rest(argv):
    """Split argv at the first '--'."""
    if '--' in argv:
        i = argv.index('--')
        return argv[:i], argv[i + 1:]
    return argv, []


def cmd_root(args, a2args):
    if not ID_RE.fullmatch(args.id):
        die(f'error: root id {args.id!r} is not letters, digits, - and _')
    if (args.pkeys is None) == (args.state is None):
        die('error: give exactly one of --pkeys and --state')
    if args.pkeys is not None and args.count is None:
        die('error: --pkeys needs --count')
    store = Store(args.out)
    if any(r['root'] == args.id for r in store.roots):
        die(f'error: root {args.id} exists')
    os.makedirs(os.path.join(args.out, 'states'), exist_ok=True)
    stored_text(args.out, 'waits.tsv', args.waits, 'waits file')
    node_id = store.next_node()
    dest = store.state_path(node_id)
    if args.state is not None:
        sections = statefile.read_state(args.state)
        shutil.copyfile(args.state, dest)
        kind, source, count, stop = 'state', os.path.basename(args.state), '-', '-'
    else:
        header, keys = read_pkeys(args.pkeys)
        if args.count > len(keys):
            die(f'error: {args.pkeys} has {len(keys)} key lines, fewer than --count {args.count}')
        keys = keys[:args.count]
        stop_at = (keys[-1][0] + 1) if keys else 1
        os.makedirs(os.path.join(args.out, 'roots'), exist_ok=True)
        write_keys(os.path.join(args.out, 'roots', f'{args.id}.pkeys'), header, keys)
        tmp = os.path.join(args.out, 'tmp', f'root-{args.id}')
        shutil.rmtree(tmp, ignore_errors=True)
        os.makedirs(tmp)
        with open(os.path.join(tmp, 'probe.txt'), 'w') as f:
            f.write(probe_text(args.waits, stop_at))
        status = run_a2run(args.a2run, a2args, [
            f'--probe={tmp}/probe.txt', f'--probe-out={tmp}/out.txt',
            f'--key-file={args.out}/roots/{args.id}.pkeys', f'--frames={args.max_frames}',
            f'--save-state={tmp}/state.a2st'], tmp)
        if status != 0:
            die(f'error: a2run for root {args.id} exited with status {status}', 1)
        sections = statefile.read_state(f'{tmp}/state.a2st')
        if counter(sections, 'polls', 'root state') < stop_at:
            die(f'error: root {args.id} did not reach polls {stop_at} in {args.max_frames} frames', 1)
        shutil.move(f'{tmp}/state.a2st', dest)
        shutil.rmtree(tmp, ignore_errors=True)
        kind, source, count, stop = 'keys', os.path.basename(args.pkeys), args.count, stop_at
    polls = counter(sections, 'polls', 'root state')
    store.roots.append({'root': args.id, 'kind': kind, 'source': source, 'count': count,
                        'stop': stop, 'node': node_id})
    store.nodes.append({'node': node_id, 'root': args.id, 'parent': '-', 'run': '-',
                        'depth': 0, 'hash': statefile.state_hash(sections, []),
                        'polls': polls, 'score': '-', 'expanded': 0})
    store.save_roots()
    store.save_nodes()
    shutil.rmtree(os.path.join(args.out, 'tmp'), ignore_errors=True)
    return 0


# ---- run ----------------------------------------------------------------------

def child_run(job):
    """Run one child; return a dict with status, state, snapshot keys, frames, ckpts."""
    a2run, a2args, header, parent_state, parent_polls, key, tmp, max_frames, probe = job
    shutil.rmtree(tmp, ignore_errors=True)
    os.makedirs(os.path.join(tmp, 'snap'))
    write_keys(f'{tmp}/child.pkeys', header, [(parent_polls + 1, key)])
    with open(f'{tmp}/probe.txt', 'w') as f:
        f.write(probe)
    snap_list(f'{tmp}/frames.txt', max_frames)
    status = run_a2run(a2run, a2args, [
        f'--restore={parent_state}', f'--probe={tmp}/probe.txt', f'--probe-out={tmp}/out.txt',
        f'--key-file={tmp}/child.pkeys', f'--frames={max_frames}',
        f'--save-state={tmp}/state.a2st', f'--snapshot-frames={tmp}/frames.txt',
        f'--snapshot-dir={tmp}/snap', '--snapshot-final', '--access-map'], tmp)
    res = {'tmp': tmp, 'exit': status, 'keys': [], 'frames': 0, 'ckpts': 0, 'sections': None}
    if status != 0:
        return res
    res['sections'] = statefile.read_state(f'{tmp}/state.a2st')
    res['keys'], res['frames'] = code_keys(f'{tmp}/snap')
    if os.path.exists(f'{tmp}/out.txt'):
        with open(f'{tmp}/out.txt') as f:
            res['ckpts'] = sum(1 for line in f if line.startswith('C '))
    return res


def cmd_run(args, a2args):
    store = Store(args.out)
    if not store.nodes:
        die('error: no root in the output directory')
    try:
        keys = [int(k) for k in args.keys.split(',')]
    except ValueError:
        die(f'error: --keys {args.keys!r} is not a comma list of decimal numbers')
    stored_text(args.out, 'waits.tsv', args.waits, 'waits file')
    extra = stored_text(args.out, 'probe-extra.txt', args.probe_extra, 'probe-extra file')
    waits = os.path.join(args.out, 'waits.tsv')
    excludes = statefile.load_excludes(args.exclude)
    hashes = {}
    for n in store.nodes:
        sections = statefile.read_state(store.state_path(n['node']))
        hashes[n['node']] = statefile.state_hash(sections, excludes)
    by_hash = {}
    for n in store.nodes:
        by_hash.setdefault(hashes[n['node']], n['node'])
    header = HEADER
    round_no = max([int(r['round']) for r in store.runs], default=0) + 1
    done = 0
    code_run = {}
    pool = concurrent.futures.ThreadPoolExecutor(max_workers=max(1, args.jobs))

    def pick():
        best = None
        for n in store.nodes:
            if n['expanded'] == '1' or int(n['depth']) >= args.max_depth:
                continue
            if n['parent'] == '-':
                key = (0, 0, 0, int(n['node']))
            else:
                key = (1, -int(n['score']), int(n['depth']), int(n['node']))
            if best is None or key < best[0]:
                best = (key, n)
        return best[1] if best else None

    while done < args.runs:
        parent = pick()
        if parent is None:
            break
        pid = parent['node']
        parent_polls = int(parent['polls'])
        stop_at = parent_polls + 2
        probe = probe_text(waits, stop_at, extra)
        run_ids = [store.next_run() + i for i in range(len(keys))]
        jobs = [(args.a2run, a2args, header, store.state_path(pid), parent_polls, k,
                 os.path.join(args.out, 'tmp', str(rid)), args.max_frames, probe)
                for k, rid in zip(keys, run_ids)]
        results = list(pool.map(child_run, jobs))
        for k, rid, res in zip(keys, run_ids, results):
            tmp = res['tmp']
            status, node, new_code, frames = 'fail', '-', 0, 0
            polls = None
            if res['exit'] == 0:
                frames = res['frames']
                polls = counter(res['sections'], 'polls', 'run state')
                fresh = [c for c in res['keys'] if c not in store.code]
                new_code = len(fresh)
                for c in fresh:
                    store.code[c] = str(rid)
                if polls < stop_at:
                    status = 'timeout'
                else:
                    h = statefile.state_hash(res['sections'], excludes)
                    if h in by_hash:
                        status, node = 'dup', by_hash[h]
                    else:
                        status = 'new'
                        node = str(store.next_node())
                        by_hash[h] = node
                        hashes[node] = h
                        shutil.move(f'{tmp}/state.a2st', store.state_path(node))
                        store.nodes.append({
                            'node': node, 'root': parent['root'], 'parent': pid, 'run': rid,
                            'depth': int(parent['depth']) + 1, 'hash': h, 'polls': polls,
                            'score': new_code, 'expanded': 0})
                os.makedirs(os.path.join(args.out, 'out'), exist_ok=True)
                if os.path.exists(f'{tmp}/out.txt'):
                    shutil.copyfile(f'{tmp}/out.txt', os.path.join(args.out, 'out', f'{rid}.txt'))
                if new_code > 0:
                    os.makedirs(os.path.join(args.out, 'snaps'), exist_ok=True)
                    dest = os.path.join(args.out, 'snaps', str(rid))
                    shutil.rmtree(dest, ignore_errors=True)
                    shutil.move(f'{tmp}/snap', dest)
            store.runs.append({'run': rid, 'round': round_no, 'parent': pid, 'key': k,
                               'status': status, 'node': node, 'new_code': new_code,
                               'frames': frames, 'ckpts': res['ckpts']})
            shutil.rmtree(tmp, ignore_errors=True)
        parent['expanded'] = '1'
        done += len(keys)
        store.save_nodes()
        store.save_runs()
        store.save_code()
    pool.shutdown()
    shutil.rmtree(os.path.join(args.out, 'tmp'), ignore_errors=True)
    store.save_nodes()
    store.save_runs()
    store.save_code()
    return 0


# ---- path, export, summary -----------------------------------------------------

def steps(store, node_id):
    """Return (root row, [(parent node row, key)]) from the root to NODE_ID."""
    chain = []
    node = store.node(node_id)
    runs = {r['run']: r for r in store.runs}
    while node['parent'] != '-':
        run = runs[str(node['run'])]
        chain.append((store.node(node['parent']), int(run['key'])))
        node = store.node(node['parent'])
    chain.reverse()
    root = [r for r in store.roots if r['node'] == node['node']][0]
    return root, chain


def cmd_path(args):
    store = Store(args.out)
    root, chain = steps(store, args.node)
    node = store.node(args.node)
    root_keys, header = [], HEADER
    if root['kind'] == 'keys':
        header, root_keys = read_pkeys(os.path.join(args.out, 'roots', f'{root["root"]}.pkeys'))
        stop = int(root['stop'])
    else:
        stop = int(node['polls'])
    lines = list(root_keys) + [(int(p['polls']) + 1, k) for p, k in chain]
    if chain:
        stop = int(chain[-1][0]['polls']) + 2
    os.makedirs(args.dir, exist_ok=True)
    write_keys(os.path.join(args.dir, f'{args.node}.pkeys'), header, lines)
    waits = os.path.join(args.out, 'waits.tsv')
    extra = stored_text(args.out, 'probe-extra.txt', None, 'probe-extra file')
    with open(os.path.join(args.dir, f'{args.node}.probe'), 'w') as f:
        f.write(probe_text(waits, stop, extra))
    if root['kind'] == 'state':
        print(f'restore {root["root"]}.a2st', file=sys.stderr)
    return 0


def parse_path_keys(text):
    """Return the keys of a --path value: decimal keys 0-257 joined by '.', or '-'."""
    if text == '-':
        return []
    keys = []
    for part in text.split('.'):
        if not re.fullmatch(r'[0-9]+', part) or int(part) > 257:
            die(f'error: --path {text!r}: {part!r} is not a key 0-257')
        keys.append(int(part))
    return keys


def cmd_keys(args):
    keys = parse_path_keys(args.path)
    if (args.pkeys is None) == (args.polls is None):
        die('error: give exactly one of --pkeys and --polls')
    if args.pkeys is not None:
        if args.count is None:
            die('error: --pkeys needs --count')
        header, lines = read_pkeys(args.pkeys)
        if args.count < 0 or args.count > len(lines):
            die(f'error: {args.pkeys} has {len(lines)} key lines, not {args.count} (--count)')
        lines = lines[:args.count]
        p0 = lines[-1][0] + 1 if lines else 1
    else:
        if args.polls < 0:
            die('error: --polls must not be negative')
        header, lines, p0 = HEADER, [], args.polls
    lines = lines + [(p0 + 1 + 2 * i, k) for i, k in enumerate(keys)]
    write_keys(args.out, header, lines)
    print(f'stop {p0 + 2 * len(keys)}')
    return 0


def run_paths(store):
    """Return {run id: (root id, [keys from the root])}."""
    nodes = {n['node']: n for n in store.nodes}
    runs = {r['run']: r for r in store.runs}
    cache = {}

    def keys_of(node_id):
        if node_id in cache:
            return cache[node_id]
        n = nodes[node_id]
        if n['parent'] == '-':
            result = (n['root'], [])
        else:
            root, keys = keys_of(n['parent'])
            result = (root, keys + [runs[str(n['run'])]['key']])
        cache[node_id] = result
        return result

    return {r['run']: (keys_of(r['parent'])[0], keys_of(r['parent'])[1] + [r['key']])
            for r in store.runs}


def cmd_export(args):
    store = Store(args.out)
    paths = run_paths(store)
    print('run\troot\tpath\tstatus\tnew_code')
    for r in sorted(store.runs, key=lambda r: int(r['run'])):
        if int(r['new_code']) > 0:
            root, keys = paths[r['run']]
            print(f'{r["run"]}\t{root}\t{".".join(keys)}\t{r["status"]}\t{r["new_code"]}')
    return 0


def cmd_summary(args):
    store = Store(args.out)
    print(f'runs {len(store.runs)}')
    print(f'nodes {len(store.nodes)}')
    print(f'expanded {sum(1 for n in store.nodes if n["expanded"] == "1")}')
    print(f'code {len(store.code)}')
    counts = {}
    for r in store.runs:
        counts[r['status']] = counts.get(r['status'], 0) + 1
    for status in sorted(counts):
        print(f'status {status} {counts[status]}')
    round_of = {r['run']: int(r['round']) for r in store.runs}
    rounds = sorted({int(r['round']) for r in store.runs})
    first_round = {}
    for key, run in store.code.items():
        first_round.setdefault(round_of.get(run, 0), []).append(key)
    before = 0
    for rd in rounds:
        n_runs = sum(1 for r in store.runs if int(r['round']) == rd)
        new = sum(int(r['new_code']) for r in store.runs if int(r['round']) == rd)
        print(f'round {rd} runs {n_runs} new_code {new} code_before {before}')
        before += len(first_round.get(rd, []))
    return 0


def main(argv=None):
    argv, a2args = split_rest(sys.argv[1:] if argv is None else argv)
    parser = argparse.ArgumentParser(
        description='Fork explorer over saved states (arguments after -- go to a2run).')
    sub = parser.add_subparsers(dest='command', required=True)

    p = sub.add_parser('probe', help='write the explore probe to stdout')
    p.add_argument('--waits', required=True, metavar='FILE', help='waits file')
    p.add_argument('--stop-at', required=True, type=int, metavar='S',
                   help='stop at the first poll with polls >= S')
    p.set_defaults(func=cmd_probe)

    p = sub.add_parser('root', help='add a root: a key prefix run from power-on, or a state')
    p.add_argument('out', metavar='OUT')
    p.add_argument('id', metavar='ID')
    p.add_argument('--pkeys', metavar='FILE', help='probe-stamped key file')
    p.add_argument('--count', type=int, metavar='K', help='use the first K key lines')
    p.add_argument('--state', metavar='FILE', help='a state file used as it is')
    p.add_argument('--a2run', required=True, metavar='A2')
    p.add_argument('--waits', required=True, metavar='FILE')
    p.add_argument('--max-frames', type=int, default=6000, metavar='F')
    p.set_defaults(func=cmd_root, uses_a2=True)

    p = sub.add_parser('run', help='expand nodes, best first, until N runs are done')
    p.add_argument('out', metavar='OUT')
    p.add_argument('--a2run', required=True, metavar='A2')
    p.add_argument('--waits', required=True, metavar='FILE')
    p.add_argument('--keys', required=True, metavar='K,K,...', help='decimal key codes')
    p.add_argument('--runs', required=True, type=int, metavar='N')
    p.add_argument('--max-depth', type=int, default=30, metavar='D')
    p.add_argument('--max-frames', type=int, default=6000, metavar='F')
    p.add_argument('--exclude', action='append', default=[], metavar='FILE',
                   help='exclude file ignored by the state hash (repeatable)')
    p.add_argument('--probe-extra', metavar='FILE', help='text appended to the probe')
    p.add_argument('-j', dest='jobs', type=int, default=1, metavar='J',
                   help='children run at once (default 1)')
    p.set_defaults(func=cmd_run, uses_a2=True)

    p = sub.add_parser('path', help='write the key file and probe that lead to a node')
    p.add_argument('out', metavar='OUT')
    p.add_argument('node', metavar='NODE')
    p.add_argument('--dir', required=True, metavar='DIR')
    p.set_defaults(func=cmd_path)

    p = sub.add_parser('keys', help='write a probe-stamped key file for a path, print its stop',
                       description='Write a probe-stamped key file for a path of keys and print '
                       '`stop S`. With --pkeys, the header and the first K lines of FILE are '
                       'copied and P0 is the stamp of line K plus 1 (1 when K is 0); with '
                       '--polls P, the header is the explore header and P0 is P. Key i (from 0) '
                       'gets stamp P0 + 1 + 2i; S = P0 + 2n for n keys. Exit 2 for bad input.')
    p.add_argument('out', metavar='OUT.pkeys')
    p.add_argument('--path', required=True, metavar='K.K.K',
                   help='decimal keys 0-257 joined by ., or - for none')
    p.add_argument('--pkeys', metavar='FILE', help='probe-stamped key file to copy from')
    p.add_argument('--count', type=int, metavar='K', help='copy the first K key lines of FILE')
    p.add_argument('--polls', type=int, metavar='P', help='start stamps after P polls')
    p.set_defaults(func=cmd_keys)

    p = sub.add_parser('export', help='print the runs with new code')
    p.add_argument('out', metavar='OUT')
    p.set_defaults(func=cmd_export)

    p = sub.add_parser('summary', help='print counts')
    p.add_argument('out', metavar='OUT')
    p.set_defaults(func=cmd_summary)

    args = parser.parse_args(argv)
    if getattr(args, 'uses_a2', False):
        return args.func(args, a2args)
    if a2args:
        die('error: arguments after -- are only for root and run')
    return args.func(args)


if __name__ == '__main__':
    sys.exit(main())
