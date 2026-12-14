# EOS knowledge base

This is the EOS knowledge base, started by P0 of the
[EOS understanding plan](../../../docs/plans/2026-12-14-eos-understanding-plan.md)
(the P0 steps are in
[the P0 plan](../../../docs/plans/2026-12-14-eos-p0-knowledge-base-plan.md)).
It is the main record of what is known about the three Earth Orbit Stations
disks: every sector, its class, and, as the work goes on, the loads, overlays,
labels and variables that the evidence supports. The files are tab-separated
text so that `git diff` shows each change. The tool that creates and checks
them is [`tools/re/kb.py`](../../../tools/re/kb.py), which is general.

## The disks

The three images are:

* `d1_boot.dsk`
* `d2_archive.dsk`
* `d3_mission.dsk`

They are expected in `EOS_DISK_DIR`, which defaults to
`/home/ubuntu/eos/EOS_Crack`. The images are not in the repository. `disks.tsv`
holds their sizes and SHA-256 hashes, so `./check-disks.sh` can confirm that
the images are the ones this knowledge base describes. It prints one `OK`
line per disk and exits with status 0. Set `EOS_DISK_DIR` if the images are
somewhere else.

## Rules

1. **Bytes loaded from disk are keyed by disk coordinate**, as
   `(disk, track, sector, offset)`. A RAM address is worked out from the load
   map (P1). The same RAM range holds different overlays at different times,
   but a disk coordinate always means the same byte. Bytes created at run time
   (unpacked, relocated or self-modified) are keyed by
   `(overlay content hash, offset)`.
2. **Every entry has provenance.** It records the command, recording or probe
   that reproduces it, as `docs/neptune.md` does. Each entry also has a
   confidence level: `observed` (executed or read in a recording), `static`
   (reached by disassembly), `inferred` (from a heuristic or a pattern) or
   `hypothesis` (a name or meaning not yet confirmed).
3. **Tools add to the knowledge base; they do not overwrite it.** When a new
   finding contradicts an existing entry, the tool reports the conflict for a
   person to resolve. When later evidence confirms or refutes an entry, its
   confidence is raised or the entry is marked `refuted`, and the new evidence
   is added. The old claim stays in the history, so it is clear what was
   believed, and why it changed. Text formats (TSV, or one record per line)
   keep `git diff` readable.
4. **The original images are read-only inputs.** If the game writes to a disk
   (saved games on the mission disk, for example), it writes to a copy. Each
   write is recorded as an observation of the save format, and the hashes
   above never change.

Do be aware of cases where guesses are confirmed or refuted based on further
information, though.

## File formats

All knowledge-base files are tab-separated text:

* The first line is the header row: the column names below, separated by tabs.
* After the header, a line that starts with `#` is a comment and is ignored.
* An empty field is written as `-`, never left blank.
* Lines end with `\n`. The file ends with `\n`.
* Hex values are upper case, with no `$` or `0x` prefix, and zero-padded to
  the width given.

### disks.tsv

Header:

```
disk	file	bytes	sha256	format
```

| Column | Meaning | Example |
| --- | --- | --- |
| `disk` | A short id chosen by whoever runs `init` (letters, digits, `_`, `-`) | `d1` |
| `file` | The image's file name, without its directory | `d1_boot.dsk` |
| `bytes` | File size in decimal | `143360` |
| `sha256` | Full SHA-256 of the file, 64 lower-case hex digits (as `sha256sum` prints it) | `df9b…3a4b` |
| `format` | Always `dsk-dos33` in P0 | `dsk-dos33` |

### sectors.tsv

Header:

```
disk	track	sector	phys	offset	hash	fill	class	overlay	confidence	evidence
```

One row per sector, 560 rows per disk (35 tracks × 16 sectors). Rows are
ordered by disk (in the order of the `init` arguments), then track, then
`sector`.

| Column | Meaning | Format | Example |
| --- | --- | --- | --- |
| `disk` | Id from `disks.tsv` | text | `d1` |
| `track` | Track | 2 hex digits, `00`-`22` | `01` |
| `sector` | DOS 3.3 **logical** sector: its index within the track in the `.dsk` file | 2 hex digits, `00`-`0F` | `06` |
| `phys` | Physical sector (the number in the sector's address field on the real disk) | 2 hex digits | `03` |
| `offset` | Byte offset of the sector in the `.dsk` file: `(track*16 + sector) * 256` | 5 hex digits | `01600` |
| `hash` | First 16 hex digits (lower case) of the SHA-256 of the sector's 256 bytes | 16 hex digits | `3f2a…` |
| `fill` | If all 256 bytes are equal, that byte value; otherwise `-` | 2 hex digits or `-` | `00` |
| `class` | `unread` (never read in any recording), or `loaded` (read by a recording, role not yet known; P1). Later phases give real classes | text | `unread` |
| `overlay` | The load group (`L01`, ...) that first read the sector, or `-` | | `-` |
| `confidence` | `observed` once a recording read the sector (P1), else `-` | | `-` |
| `evidence` | `loads.tsv` once a recording read the sector (P1), else `-` | | `-` |

`fill` is a plain fact about the bytes, not a classification. A sector of
zeros can still be loaded and used as a buffer, so P0 does not call it
`empty`.

The physical sector comes from the DOS 3.3 logical-to-physical table, the same
one as `dos33_logical_to_phys` in `lib/a2io/disk2_tables.h` and in
`docs/disk/disk-formats.md`:

```python
DOS33_LOGICAL_TO_PHYS = [0x0, 0xD, 0xB, 0x9, 0x7, 0x5, 0x3, 0x1,
                         0xE, 0xC, 0xA, 0x8, 0x6, 0x4, 0x2, 0xF]
```

Example: logical sector `01` is physical sector `0D`.

### loads.tsv

Header:

```
recording	frame	cycle	group	disk	track	sector	ram_lo	ram_hi	bank	evidence
```

One row per disk-log event (P1): each time a recording's program started
reading a sector's data field. `frame` is the frame number the event happened
in (the same numbering as `--hash-frames`). `cycle` is for reference only; it
wraps. `group` is an overlay id from `overlays.tsv`. `disk` is a disk id.

`ram_lo` and `ram_hi` (4 hex digits; `ram_hi` = `ram_lo` + 255) give where the
sector ended up in RAM. `bank` is one of:

* `main`: `$0000-$BFFF`;
* `lc1`, `lc2`: `$D000-$DFFF` in language-card bank 1 or 2;
* `hi`: `$E000-$FFFF` (the high half of the language card).

If the location is unknown, `ram_lo`, `ram_hi` and `bank` are all `-` and
`evidence` says why: `uniform` (all 256 bytes equal, so a search cannot tell
the copies apart), `absent` (not found in the snapshot), `ambiguous:N` (found
in N places), or `no-snapshot`. Otherwise `evidence` is `snap:<frame>`, the
snapshot the location was found in.

### Files that start with only a header

`init` creates these with just their header line. Later phases fill them in.
Their columns are fixed now so that later phases do not need to agree on them
again.

| File | Header |
| --- | --- |
| `recordings.tsv` | `recording	keys	frames	disk1	disk1_alt	disk2	disk2_alt	extra_args	notes` |
| `loads.tsv` | `recording	frame	cycle	group	disk	track	sector	ram_lo	ram_hi	bank	evidence` |
| `overlays.tsv` | `overlay	content_hash	ram_lo	ram_hi	bank	source_sectors	evidence` |
| `labels.tsv` | `key	kind	name	confidence	evidence	comment` |
| `vars.tsv` | `addr	width	name	meaning	confidence	evidence` |

(The separators shown above are tab characters.)

### recordings.tsv

Header:

```
recording	keys	frames	disk1	disk1_alt	disk2	disk2_alt	extra_args	notes
```

The recordings that can be replayed (P1). One row per recording:

| Column | Meaning |
| --- | --- |
| `recording` | Id: letters, digits, `_`, `-` |
| `keys` | Key file, relative to this directory, or `-` |
| `frames` | Number of frames to run |
| `disk1`, `disk1_alt`, `disk2`, `disk2_alt` | Disk ids from `disks.tsv`, or `-` |
| `extra_args` | Further `a2run` options, separated by spaces, or `-` |
| `notes` | Free text, or `-` |

Replay a row with `tools/re/rerun.py --kb . --a2run PATH ID=IMAGE ... RECORDING`,
which takes the disk images on the command line (they are not in the
repository).

## How files change

`kb.py init` creates the files once. Later phases add tools that append rows
or change the `class`, `overlay`, `confidence` and `evidence` columns. `check`
verifies only the columns that come from the images (`disks.tsv` file, bytes
and sha256; `sectors.tsv` phys, offset, hash and fill). Until those tools
exist, edits by hand are allowed, but each changed row must have `evidence`
filled in, and the change is committed on its own with a message that says
what it is based on.
