#!/usr/bin/env python3
"""Re-run a recording listed in a knowledge base's recordings.tsv.

This script is general: any knowledge base made by kb.py can list its
recordings in recordings.tsv (format: section 3.3 of the load-map plan, see
docs/decompiling/reverse-engineering.md).

  rerun.py --kb DIR --a2run PATH [--keys PATH] [--dry-run] ID=IMAGE [ID=IMAGE ...]
           RECORDING [-- EXTRA ...]

The row for RECORDING gives the frame count, the key file and the disk ids.
Each disk id is mapped to the image path given on the command line. The
command is: PATH, then the row's extra_args, then --frames=, --key-file=, the
--disk1=/--disk1-alt=/--disk2=/--disk2-alt= options, and finally everything
after `--`. Later options override earlier ones, so EXTRA can change the frame
count. --keys PATH replaces the row's key file with PATH (resolved against the
current directory); without it the command is unchanged. With --dry-run the
command is printed and not run. Otherwise it runs, and rerun.py exits with the
command's status.
"""

import argparse
import os
import shlex
import subprocess
import sys

import kb

REC_HEADER = kb.HEADER_ONLY_FILES['recordings.tsv']
DISK_OPTIONS = (
    ('disk1', '--disk1='),
    ('disk1_alt', '--disk1-alt='),
    ('disk2', '--disk2='),
    ('disk2_alt', '--disk2-alt='),
)


def split_at_dashes(argv):
    """Split argv at the first `--`: (options and arguments, extra a2run arguments)."""
    if '--' in argv:
        i = argv.index('--')
        return argv[:i], argv[i + 1:]
    return argv, []


def load_recording(kb_dir, recording):
    """Return the recordings.tsv row for recording as a dict; exit 2 if it is not there."""
    path = os.path.join(kb_dir, 'recordings.tsv')
    if not os.path.exists(path):
        kb.die(f'error: {path}: missing', 2)
    header, rows = kb.read_tsv(path)
    if header != REC_HEADER:
        kb.die(f'error: {path}: header is not the one in section 3.3', 2)
    for row in rows:
        if len(row) != len(REC_HEADER):
            kb.die(f'error: {path}: malformed row {row!r}', 2)
    matches = [row for row in rows if row[0] == recording]
    if not matches:
        kb.die(f'error: no recording {recording!r} in {path}', 2)
    if len(matches) > 1:
        kb.die(f'error: recording {recording!r} is listed more than once in {path}', 2)
    return dict(zip(REC_HEADER, matches[0]))


def build_command(a2run, kb_dir, row, images, extra, keys=None):
    """Return the argument list for one run of the recording row.

    keys, when given, is the key file to use instead of the row's one.
    """
    command = [a2run]
    if row['extra_args'] != '-':
        command.extend(row['extra_args'].split())
    if not row['frames'].isdigit():
        kb.die(f'error: recording {row["recording"]!r}: frames is not a number', 2)
    command.append(f'--frames={row["frames"]}')
    if keys is not None:
        command.append('--key-file=' + os.path.abspath(keys))
    elif row['keys'] != '-':
        command.append('--key-file=' + os.path.normpath(os.path.join(kb_dir, row['keys'])))
    for column, option in DISK_OPTIONS:
        disk_id = row[column]
        if disk_id == '-':
            continue
        if disk_id not in images:
            kb.die(f'error: recording {row["recording"]!r} needs an image for disk id '
                   f'{disk_id!r}; give {disk_id}=PATH', 2)
        command.append(option + images[disk_id])
    command.extend(extra)
    return command


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    head, extra = split_at_dashes(argv)

    parser = argparse.ArgumentParser(
        description='Re-run a recording from recordings.tsv with an a2run binary.')
    parser.add_argument('--kb', required=True, metavar='DIR', help='knowledge-base directory')
    parser.add_argument('--a2run', required=True, metavar='PATH', help='the a2run binary')
    parser.add_argument('--keys', metavar='PATH', default=None,
                        help='key file to use instead of the one in the recordings.tsv row')
    parser.add_argument('--dry-run', action='store_true',
                        help='print the command and do not run it')
    parser.add_argument('items', nargs='+', metavar='ID=IMAGE RECORDING',
                        help='disk id and image path, then the recording id')
    args = parser.parse_args(head)

    *pairs, recording = args.items
    images = dict(kb.parse_disk_args(pairs))
    row = load_recording(args.kb, recording)
    command = build_command(args.a2run, args.kb, row, images, extra, args.keys)

    if args.dry_run:
        print(shlex.join(command))
        return 0
    try:
        return subprocess.run(command, check=False).returncode
    except OSError as err:
        kb.die(f'error: cannot run {args.a2run}: {err}', 2)
    return 2


if __name__ == '__main__':
    sys.exit(main())
