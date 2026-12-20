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

**The game files are the authority, not the manual.** Where the disks and the
manual (`eos.pdf`) disagree, the disk value is what the game uses, and it is the
one to use in any decompiled code. The disagreements found so far (module costs,
a power sign, a mission date, a module the manual does not list, and corrections
to our own earlier notes) are in
[`notes/manual-differences.md`](notes/manual-differences.md); later phases add to it.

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
| `class` | See *Sector classes* below | text | `unread` |
| `overlay` | The load group (`L01`, ...) that first read the sector, or `-` | | `-` |
| `confidence` | `observed` once a recording read the sector (P1), else `-` | | `-` |
| `evidence` | `loads.tsv` once a recording read the sector (P1), else `-` | | `-` |

`fill` is a plain fact about the bytes, not a classification. A sector of
zeros can still be loaded and used as a buffer, so P0 does not call it
`empty`. (P2 uses `empty` for a loaded sector whose bytes are all the same; see
the classes below.)

#### Sector classes

| Class | Set by | Meaning |
| --- | --- | --- |
| `unread` | P0 | Never read by any recording |
| `loaded` | P1 | Read by a recording; role not yet known |
| `boot` | by hand | The first sector read (`notes/boot.md`) |
| `empty` | P2 (`coverage.py classify`) | Loaded, and every byte is the same; `evidence` is `fill=XX` |
| `code` | P2 | At least 75% of the claimed bytes are code (`code-obs`, `code-static`, `code-inferred`) |
| `data` | P2 | At least 75% are data (`data-obs`, `table`) |
| `text` | P2 | At least 75% are `text` claims |
| `mixed` | P2 | No one kind reaches 75% of the claimed bytes: code and data (or text) both make up a real share |

`classify` gives a sector its class from `claims.tsv` (`confidence` is
`observed` when at least 75% of the bytes of the class are `code-obs` or
`data-obs`, else `inferred`; `evidence` is `claims.tsv`). It changes only
sectors whose class is `unread` or whose evidence came from a tool, and a sector
with fewer than 64 claimed bytes keeps its class. The `text` and `data` classes
depend on the `text` and `table` claims, which the P2 notes say are not yet
reliable (`notes/code-map.md`, section 5), so treat those two classes with that
in mind.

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

### images.tsv (P2)

```
image	main_hash	lc_hash	kind	first_recording	first_frame	seen
```

One row per distinct memory image (`images.py build`). `image` is `I` followed
by the first 8 hex digits of the SHA-256 of main RAM (the first `$C000` bytes
of the `.ram` file), then the 16,384 bytes of the `.lc` file. `main_hash` and
`lc_hash` are the first 16 hex digits of the SHA-256 of each part. `kind` is how
the first sighting was chosen: `start`, `pre`, `settle`, `steady`, `periodic`
or `final` (see `images.py frames --kinds`). `seen` lists `recording:frame`
pairs, separated by commas (the first 20, then `+N`). The file has 378 rows
after P2 T13.

### access.tsv (P2)

```
disk	track	sector	start	end	flags	evidence
```

Byte ranges inside one sector, with the access flags seen there (`coverage.py
collect`, from the `.acc` files of `--access-map`). `start` and `end` are 2 hex
digits, inclusive, with `start <= end`. Adjacent offsets with equal flags are one
row; offsets with no flag have no row. `flags` are letters in this order: `X`
opcode, `x` operand byte of an executed instruction, `R` read, `B` indexed base,
`W` written. `evidence` is `P2:<n>`, where `n` is the number of images that
contributed.

### claims.tsv (P2)

```
disk	track	sector	start	end	kind	evidence
```

What the tools claim each byte range is (`coverage.py collect`). `kind` is one
of:

| Kind | Meaning |
| --- | --- |
| `code-obs` | executed (`X` or `x` flag) |
| `code-static` | found by static tracing from executed code (`reach.py`) |
| `code-inferred` | a gap candidate with a cross-reference (`gaps.py`) |
| `data-obs` | read as data (`R` or `B` flag) and not code |
| `record` | a byte inside an array of records in `tables.tsv` (P3 T3) |
| `sig` | a byte of a row in `sigs.tsv` (P3 T3) |
| `text` | a `strings.tsv` row that is not `refuted` (evidence `textfind:<format>`; P3 T3) |
| `oplist-obs` | an op list after a `BRK` whose `BRK` byte has an `X` flag in that image (P4 T3) |
| `oplist-static` | an op list after a `BRK` that `reach.py --oplists` reached statically (P4 T3) |

The two `oplist` kinds count as `code` in `coverage.py report`, which adds
`oplist=N` after `code=`. Their rows come from `reach.py --oplists` and
`oplist.py`, not from a separate scan.

The P2 kind `table` (pointer tables) is gone: the P2 pointer-table claims were
refuted (`notes/code-map.md`, section 5), and `claims.tsv` has no `table` rows
after the P3 rebuild (T21). The P2 text claims from `datafind.py strings` are
gone too; text claims come from `strings.tsv` only.

A byte may have several rows. `evidence` is `<tool>:<n images>`, plus a note
where one exists. A claim is a claim, not a fact: the `static`, `inferred` and
`text` claims carry the warnings of `notes/code-map.md`, section 5, and
`code-obs` is the reliable kind.

### keys.tsv (P4 T6, by hand)

```
screen	slot	cells	handler	keys	action	confidence	evidence
```

One row per slot of each screen op, plus rows for the extra keys that 6502
code tests (`slot` `-`). `screen` is the op (2 hex digits) whose `xx 00` draws
the screen; `slot` is the slot number 0-11 set by op 09; `cells` is
`columns x rows` of the slot's grid (a cell number is `column << 4 | row`);
`handler` is the op that `BRK <handler> 01 FF` runs on select; `keys` is `nav`
(the fixed table at `$9766`: arrows/IJKM, Return/G, Space/W) or the extra keys a
handler tests; `action` is what selecting does. `confidence` and `evidence`
as everywhere. The key alphabet comes from op 08, not from a keyboard compare
that `dispatch.py keys` could find (`notes/bytecode.md`, section 4);
`notes/screens.md` has the screen tree and the 6502 tests of `$03`.

`keys.tsv` replaces the P2 key format, which nothing read. `slot` `-` rows are
keys that a 6502 test of the screen reads (`$462A` for the colour or
black-and-white key). Screens not read are listed in `notes/screens.md`,
section 3.

### oplists.tsv (P4 T8; hand columns T9)

```
disk	track	sector	offset	ram	length	ops	class	patched	refs	routine	name	confidence	evidence
```

One row per op list after a `BRK` (the `BRK` is the trigger; the list ends at
its `$FF`), written by `oplist.py collect` from the `scan`, `reach` and
`patches` outputs of each image. Variants of one list at one location (same
length and op offsets) are one row: differing op bytes are `?` in `ops`, and
the offsets of differing bytes go into `patched`. A list at `$0000-$00FF` is
skipped. `disk track sector offset` is the disk coordinate of the first op, or
`-` four times for a list only in RAM (then `ram` has `:1`/`:2` for a bank in
`$D000-$DFFF`). `class` is the sorted classes of the ops (`ops.tsv`). The hand
columns `refs`, `routine` and `name` are filled by T9 and kept by `collect`.
`confidence` is `observed` when the `BRK` byte has an `X` flag in some image,
else `inferred`.

Commands (run from the repository root, with `WORK` the image directory):

```
python3 tools/re/oplist.py scan --image $WORK/work/<id> --bank 1 --ops <ops file> --out $WORK/work/<id>.b1.scan.tsv
python3 tools/re/oplist.py patches --image $WORK/work/<id> --bank 1 --ops <ops file> --scan $WORK/work/<id>.b1.scan.tsv --reach $WORK/work/<id>.b1.reach.tsv --out $WORK/work/<id>.b1.patches.tsv
python3 tools/re/oplist.py collect --kb decoded/eos/kb --work $WORK/work d1=<image id> d2=<image id> d3=<image id>
```

`<ops file>` is a TSV with the columns `op` and `len_min` (the op byte in hex and
its length, `-` for an op of unknown length). `decode --image P --addr HEX --ops FILE`
decodes one list; `--help` of each subcommand has the rest. A scan row ends
`ok`, `unknown` or `overrun`.

### strings.tsv (P3)

```
disk	track	sector	offset	length	format	text	confidence	evidence
```

Text found by `textfind.py` in the encodings of P3 T5 (`format`: `hi`, `lo`,
`hiend`, `pascal`, `cstr`, `list`). `length` is the bytes on disk, including the
length byte or the terminator. `confidence` is `inferred` when the tool writes
the row; a person may change it to `observed` or `refuted`. `textfind.py write`
marks an inferred row it no longer produces as `refuted`, with `,retired` added
to its evidence (P3 T18b). Plan section 3.1 has the details.

### sigs.tsv (P3)

```
sig	disk	track	sector	offset	length	detail
```

Apple II signature tables found by `sigscan.py` (P3 T6): the hi-res and text row
tables, division and modulo by 7, the 6-and-2 nibble tables, pixel masks.
`length` is the matched bytes; `detail` is the part matched, for example
`y=00-7F`.

### structs.tsv (P3, by hand)

```
struct	field	offset	width	type	scale	meaning	confidence	evidence
```

Field layouts of the records (module, technology, shuttle, mission, planet,
player). `type` is one of `u8 s8 u16le s16le u16be s16be pstr bytes bits`. There
is no 32-bit type, so a 32-bit value is written as two fields (`cost_hi` and
`cost`). `scale` is the divisor for display (`10` for "600 means 60.0").

### tables.tsv (P3, by hand)

```
table	struct	disk	track	sector	offset	stride	count	ram	confidence	evidence
```

One row per array of records: where its first record is on disk, the record
size (`stride`) and number (`count`), and the RAM address it is seen at.

### transforms.tsv (P3, by hand)

```
transform	kind	sources	ram_lo	params	evidence
```

A stored coding that the tools undo to match RAM. `kind` `xor-even-counter`
XORs every even byte with a counter. `sources` are the disk sectors in stream
order. EOS has two: `t9600` (`$9600-$9FFF`, 10 sectors of d1 track 07) and
`t4000` (`$4000-$67FF`, 40 sectors of d1 tracks 07-09).

### refs.tsv (P3)

```
from	kind	to	evidence
```

References from code or data to known targets, written by `xref.py collect`
(P3 T13). `kind` is `abs`, `imm-pair`, `word-le`, `word-be` or `split`.

### ops.tsv (P3; `class` P4 T5)

```
op	count	len_min	len_max	lens	flow	class	routine	name	confidence	evidence	comment
```

One row per op of the `BRK` bytecode seen in the traces, written by `interp.py
summary` (P3 T11). `flow` is `next` when the next op at the same depth always
starts at `IP+USED`, `flow` when at least once it did not, and `-` when it is
never followed by an op at the same depth. `name`, `confidence` and `comment`
are hand columns; the tool keeps them.

`class` (P4 T5, by hand) groups the ops by what they do: `draw`, `text`,
`number`, `menu`, `input`, `disk`, `store`, `control`, `other`. Every op in the
file has one; `interp.py` keeps it like the other hand columns. Ops that were
never traced have count 0.

### drawops.tsv (P8 T5)

```
op	name	kind	args	confidence	evidence	comment
```

By hand: one row per op that draws, prints, makes a sound, or chooses what is
drawn (85 rows; the calculator ops 28-2F are not in it). `name` is the name of
`ops.tsv`. `kind` is `draw`, `text`, `number`, `sound`, `screen`, `slot` or
`control`. `args` is the arguments after the op byte as `name:type`, comma
separated, `-` for none; the types are `u8`, `x8` (hex), `u16`, `a16` (hex)
and the big-endian `u16be`, `u32be`, and their sizes sum to `ops.tsv`
`len_min` - 1 (op 08 has no length: `-`). `analysis/scene.probe` logs the ops of
this file, and `tools/re/scenelog.py` decodes the log with it
([`notes/presentation.md`](notes/presentation.md) section 1). When a row is
added, `scene.probe` must get the op in its `sc_op` list.

### scene-paths.tsv (P8 T7, by hand)

```
id	target	recording	count	pokes	path	confidence	evidence	comment
```

Hand-made routes to screen ops. `target` is the screen op a route reaches;
`recording` and `count` name the root (a prefix of that recording's `.pkeys`);
`pokes` are the bytes poked into the root state (`ADDR=HEX`, or `-`); `path`
is the keys after the root (`explore.py keys`). Only `t7-49` has pokes (root
`eos_menu_0`, count 212, bank 1 of `$D000`). The 12 rows were run in P8 T9 and
their targets were checked in the last segment of each run.

### scenes.tsv (P8 T9, derived)

```
sig	screen	screens	count	runs	run	seg	polls	first_frame	last_frame	next_frame	ncalls	calls	texts	slots
```

Derived, not by hand: the output of `tools/re/scenelog.py scenes --spec
drawops.tsv RUN=DECODED ...`, with one `RUN=DECODED` per decoded probe log, in
this order: the 8 recordings of `recordings.tsv` that have a `.pkeys` (probed
with `analysis/scene.probe`), then the 457 explore paths (`x-` and `s-` ids of
`explore.tsv` that are not a prefix of another path of their set and root,
sorted by id), then the 12 `scene-paths.tsv` ids. The run order of the rows is
the order of first occurrence. The file has 945 rows, one per distinct `sig`.
A scene is the rows between two `key` rows; `sig` is a hash of the scene's
calls and arguments, not of its key. Rebuild with the same command: the output
is identical on every run. Scenes are not hand-checked; what a scene draws is
in `drawops.tsv` and `screens.tsv`.

### screens.tsv (P8 T14, hand-made)

```
op	name	group	scene	reached	draws	slots	keys	sound	confidence	evidence	comment
```

Hand-made catalogue of the 44 EOS screen operations: all `ops.tsv` rows whose
class is `menu` and name starts with `screen_`, plus op `39` (`menu_bar`).
Rows are sorted by op and cover the start, construction, and activities groups.
`scene` is `-` or a scene signature from `scenes.tsv`; `reached` is `rec`,
`path`, `forced`, or `no`. `draws` summarizes draw calls, `slots` and `keys`
describe selection layouts and routes, and `sound` lists tone calls. Evidence
and confidence explain how each hand-written row was established.

### ui-titles.tsv (P10 T24, by hand)

```
screen	line	text	confidence	evidence
```

The title and text rows each screen of the port shows. `screen` is the port's
key, `gameplay:<GameplayScreen enumerator>` (`gameplay:-` is the default) or
`app:<ScreenId enumerator>`; `line` 0 is the title and 1.. the text rows in
order. `inferred` rows quote a string from `strings.tsv` or a scene note
(`evidence` names the row or section); `hypothesis` rows keep the port's own
string (`evidence` names the port line). `port/data/embed_data.py` turns the
file into `port/data/generated/ui_titles.hpp`.

### labels.tsv

```
key	kind	name	confidence	evidence	comment
```

Names of places, added by hand (P2 T14). `key` is `disk:track:sector:offset`.
`kind` is one of `code`, `table`, `data`, `text` or
`graphic`. `confidence` is one of the four levels of the rules above. Each row
needs an `evidence` that says how to see it again. The file has 46 rows after
P3 T21.
Code with no disk location is keyed `ram:ADDR:BANK:HASH`, the key of `routines.tsv` (P7).

### dispatch.tsv, routines.tsv, calls.tsv (P7 T6)

`dispatch.tsv` (by `analysis/brk_ops.py`): `op addr bank check evidence`.
`bank` is 1, 2 or `-`; `check` is the first 4 bytes at `addr` (8 hex digits).
Several rows of one op are alternatives.

`routines.tsv` (`routines.py collect`): `key ram bank seen entry bytes variants
images image own tags subsys confidence evidence comment`. `key` is
`disk:track:sector:offset` or `ram:ADDR:BANK:HASH` (BANK `1`, `2` or `-`).
`entry` is the sorted entry kinds. `variants` is the number of distinct body
hashes; `images` the count; `image` the smallest image id of the most common
variant (for disassembly). `own` and `tags` are sorted and `,`-joined. The
hand columns `subsys`, `confidence`, `evidence` and `comment` are kept by
`collect`. Sorted: coordinate keys in `disks.tsv` order, track, sector, offset;
then `ram:` keys.
`collect` merges the X flags of every image that holds the same page (same disk
placement, or the same bytes for a page with no placement) before it scans, so a
routine that ran across an image's window is seen whole.
An entry found only as an orphan is dropped when another routine's body, in any image, holds the same instruction at that address and bank; its images and edges go to that routine.
A page whose X flags do not fit its bytes in one image (an executed opcode inside another executed instruction) gives no X flags of its own from that image, and a target of a static `JSR` is an entry only when the `JSR` ran.

`calls.tsv` (derived, may be rebuilt): `from kind to images`. Kinds in the
order `jsr`, `jmp`, `opr`, `op`, `list`, `r`, `w`, `rw`, `io`, `ind`. `to` is a
routine key; `op:XX`; a list key (the `oplists.tsv` coordinate of the first
op, else `ram:` and its `ram` column); `ADDR`; `C0XX`; or `zp:XX`. Sorted by
`from` in `routines.tsv` order, kind, `to`.

A routine key (and a `list` target) may come from a near placement: a page of
the image that is a disk sector with at most 16 bytes changed at run time is
placed on that sector by a 16-byte run of code bytes, so the key is the sector
coordinate even though the page is not an exact copy.

### notes/ and analysis/

* `notes/boot.md` (P1): which stages load what, and why some sectors could not
  be located.
* `notes/code-map.md` (P2 T14, P3 T20 in section 7): where the code, data and
  text are, disk by disk, with measured and inferred claims marked apart; the
  hand check of 25 claims; the largest unclaimed ranges; the keys and dispatch
  tables; what is not known.
* `notes/data.md` (P3 T17-T19, T17b, T18, T18b): the state record and its
  arrays (section 1); text and references, with the two hand checks of
  `strings.tsv` (section 2); the sectors that are not explained, in groups (3);
  the mission disk and saving (4).
* `notes/bytecode.md` (P3 T20): the `BRK` bytecode: the op list format, the op
  lengths and flow, the input loop and key table, the text ops.
* `notes/manual-differences.md` (P3 T17b): where the disks disagree with the
  manual. The disk is the authority.
* `analysis/`: the scripts and output for findings that no general tool makes
  yet. `brk_ops.py` reads the `BRK` handler's tables from an image and writes
  `brk-ops.txt`, one row per op routine per image and bank, with a header comment
  that says how the file was made. The probes are `interp-trace.probe` (P3 T15,
  logs each op at the dispatcher), `interp-read.probe` (P3 T20) and
  `disk-write.probe` (P3 T17b). `make-images.sh` (P3 T1) rebuilds the work
  directory of the images.

### Files whose columns were fixed in P0

`init` created these with just their header line, and fixed their columns so
that later phases did not need to agree on them again. All four have rows now
(P3 T21).

| File | Header |
| --- | --- |
| `recordings.tsv` | `recording	keys	frames	disk1	disk1_alt	disk2	disk2_alt	extra_args	notes` |
| `loads.tsv` | `recording	frame	cycle	group	disk	track	sector	ram_lo	ram_hi	bank	evidence` |
| `overlays.tsv` | `overlay	content_hash	ram_lo	ram_hi	bank	source_sectors	evidence` |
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

`kb.py init` creates the files once. The P1 and P2 tools add rows to what they
own (`loadmap.py apply`, `images.py build`, `coverage.py collect`) and change the
`class`, `overlay`, `confidence` and `evidence` columns of `sectors.tsv`
(`coverage.py classify`). Each keeps what is already there, and running it again
with the same input changes nothing. `check` verifies only the columns that
come from the images (`disks.tsv` file, bytes and sha256; `sectors.tsv` phys,
offset, hash and fill). Edits by hand are allowed (`labels.tsv` and
`notes/`, for example), but each changed row must have `evidence` filled in, and
the change is committed on its own with a message that says what it is based on.

**Derived files may be rebuilt (P3, plan section 2.5).** `claims.tsv` and
`access.tsv` are written from the work directory by `coverage.py collect`; they
are derived, and nobody edits them by hand. `sigs.tsv` and `ops.tsv` are derived
too (`sigscan.py`, `interp.py`). When a tool's rules change, these files are
rebuilt from empty (`coverage.py collect --rebuild`, then `classify --rebuild`).
The old rows stay in git history, and the commit message says what was refuted.
Files with hand content (`labels.tsv`, `structs.tsv`, `tables.tsv`, `vars.tsv`,
`transforms.tsv`, the `confidence` column of `strings.tsv`, the hand columns of
`ops.tsv`) are never rebuilt: the tools that write them keep what is there and
add to it.
