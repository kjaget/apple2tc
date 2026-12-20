#!/usr/bin/env python3
"""Build a subagent prompt file for one task of an EOS phase plan.

The coordinator used to type each prompt (rules + task section, verbatim) into
the Agent call. That costs top-rate output tokens and stays in the
coordinator's context for the rest of the session. This script cuts the same
text out of the plan instead; the Agent call then only names the file.

The prompt holds, in order: a header line (task, worktree, branch), the plan's
rules section, the format subsections the task's **Reads:** line names
("section 3.4", "sections 3.2, 3.5 (...), 3.6"), the task section, the facts
file if given, the report rule and the attribution line.

Plan layout it expects (as eos-planner writes it):
  ## 2. Rules ...            -> rules, up to the next "## "
  ### 3.<k> ...              -> format subsections
  ### T<n> (<model>): ...    -> task; "### T10-T12 (sonnet): ..." covers T10..T12

Example:
  .claude/scripts/eos-task-prompt.py docs/plans/2026-12-17-eos-p8-hooks-plan.md T5 \\
      --worktree ../p8-wt/t5 --branch p8-t5 --facts $WORK/facts-t5.md \\
      --attribution 'Co-Authored-By: ...' -o $WORK/prompts/t5.md
Prints the model named in the task heading on stdout.
"""
import argparse
import re
import sys


def sections(lines, level):
    """Yield (heading, start, end) for headings of exactly `level` #'s."""
    pre = '#' * level + ' '
    idx = [i for i, l in enumerate(lines) if l.startswith(pre)]
    for k, i in enumerate(idx):
        end = len(lines)
        for j in range(i + 1, len(lines)):
            m = re.match(r'(#+) ', lines[j])
            if m and len(m.group(1)) <= level:
                end = j
                break
        yield lines[i], i, end


MODEL = r'(?:\((\w+)\)|[.:].*\u2014\s*(\w+))'


def heading_model(heading):
    """Model of '### T5 (sonnet): x' or of the older '### T5. x \u2014 sonnet'."""
    m = re.match(r'### T\d+[a-z]?(?:-T\d+)?\s*' + MODEL, heading)
    return (m.group(1) or m.group(2)) if m else None


def covers(heading, n):
    m = re.match(r'### T(\d+)(?:-T(\d+))?[\s.(:]', heading)
    if not m:
        return False
    return int(m.group(1)) <= n <= int(m.group(2) or m.group(1))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('plan')
    ap.add_argument('task', help='T<n>, or T<n><letter> for an added task')
    ap.add_argument('--worktree', required=True)
    ap.add_argument('--branch', required=True)
    ap.add_argument('--facts', help='file with facts from earlier tasks')
    ap.add_argument('--attribution', required=True)
    ap.add_argument('-o', '--out', required=True)
    a = ap.parse_args()

    lines = open(a.plan).read().split('\n')
    h2 = list(sections(lines, 2))
    h3 = list(sections(lines, 3))

    rules = [s for s in h2 if re.match(r'## \d+\. Rules', s[0])]
    if len(rules) != 1:
        sys.exit('no unique "## <n>. Rules" section')
    _, rs, re_ = rules[0]

    tm = re.fullmatch(r'T(\d+)([a-z]?)', a.task)
    if not tm:
        sys.exit('task must look like T5 or T2b')
    n, letter = int(tm.group(1)), tm.group(2)
    task = None
    for h, s, e in h3:
        if letter:
            if re.match(rf'### T{n}{letter}[\s.(]', h) and heading_model(h):
                task = (h, s, e)
        elif covers(h, n):
            task = (h, s, e)
    if not task:
        sys.exit(f'no "### {a.task} (<model>)" section')
    th, ts, te = task
    # A group heading ("### T11-T16: readers") may give the model per row in a table.
    model = heading_model(th) or 'unknown: see the table in the task section'

    body = '\n'.join(lines[ts:te])
    reads = re.search(r'\*\*Reads:\*\*(.*?)(?:\n\n|\Z)', body, re.S)
    fmt = []
    if reads:
        # Only clauses that start with "section(s)": "`x.md` section 5.1" is another file's.
        for clause in reads.group(1).split(';'):
            m = re.match(r'\s*(?:this plan\'s\s+)?sections?\s+(.*)', clause, re.S)
            if not m:
                continue
            for num in re.findall(r'\b(\d+\.\d+)\b', m.group(1)):
                if num not in fmt:
                    fmt.append(num)
    fmt_text = []
    for num in fmt:
        hit = [(s, e) for h, s, e in h3 if h.startswith(f'### {num} ')]
        if not hit:
            sys.exit(f'task reads section {num}, which the plan lacks')
        s, e = hit[0]
        fmt_text.append('\n'.join(lines[s:e]).rstrip())

    out = [f'Task: {a.task} of {a.plan.rsplit("/", 1)[-1]}. Worktree `{a.worktree}`, '
           f'branch `{a.branch}`. Work only there (relative paths are relative to it). '
           'This file is your whole brief: do not read the plan files.', '',
           '\n'.join(lines[rs:re_]).rstrip(), '']
    if fmt_text:
        out += ['## Formats this task uses', ''] + [t + '\n' for t in fmt_text]
    out += ['## Your task', '', body.rstrip(), '']
    if a.facts:
        out += ['## Facts from earlier tasks', '', open(a.facts).read().rstrip(), '']
    out += ['## Report', '',
            'Your final message goes to the coordinator, who checks it. Keep it under '
            '40 lines: the numbers the checks ask for, what differed from the steps, '
            'commit hashes, and anything that needs a decision. Put long tables in a '
            'file under `$WORK` and give its path instead.', '',
            'End commit messages with:', a.attribution, '']
    open(a.out, 'w').write('\n'.join(out))
    print(model)


if __name__ == '__main__':
    main()
