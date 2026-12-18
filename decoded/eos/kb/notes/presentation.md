# EOS: what the game draws (P8 T5)

Status: P8 T5. Claims are marked **measured** (a run shows it) or **inferred**
(read from `ops.tsv` or the code); each `drawops.tsv` row has its own
`confidence` and `evidence`.

## 1. The scene log

`analysis/scene.probe` is added to a normal explore or recording run (the
standard run of P8 3.6). It writes three kinds of line, each with the key-poll
counter `polls` of the explore probe, the `frame` and the CPU `cycles` at that
moment:

| line | when |
| --- | --- |
| `O polls frame cycles depth ip HEX20` | the op call site `$9337` is about to run an op that has a row in `drawops.tsv`; `ip` is `peek16($E0)` in hex, `depth` is `$36`, HEX20 the 10 bytes from `ip` |
| `T polls frame cycles x y len HEX80` | the text core `$9FA4` is about to draw a string; x = `$5A`*2 + `$5B`, y = `$5C`, `len` the length byte of the string at `peek16($58)`, HEX80 its first 40 bytes |
| `S polls frame cycles slot cell op` | op 08 is about to run `BRK op 01 FF` (`$98F3`) for slot `$66`, cell `$67`; cell and op in hex |

All sites are guarded by the bytes of the resident code, as in
`interp-read.probe`. The explore probe also writes `C n polls pc` lines (a key
was accepted). Ops that are not in `drawops.tsv` are not logged, so the log is
small: about 4,000 lines for 100 keys.

How to run (from the repository root, `KB=decoded/eos/kb`; `REC` a recording,
PKEYS and S as in 3.6):

```
python3 tools/re/explore.py probe --waits $KB/waits.tsv --stop-at S > DIR/run.probe
cat $KB/analysis/scene.probe >> DIR/run.probe
python3 tools/re/rerun.py --kb $KB --a2run $A2 --keys PKEYS $IMG REC -- \
  --probe=DIR/run.probe --probe-out=DIR/out.txt
python3 tools/re/scenelog.py decode --spec $KB/drawops.tsv DIR/out.txt > DIR/dec.tsv
```

(measured) On `eos_menu_2` with S = 427139 (the 100th key has stamp 427138)
the run takes under a second and writes 3456 `O`, 411 `T`, 69 `S` and 100 `C`
lines; decoding drops no op. On `eos` (S = 199453) the probe does not change
the per-frame video hashes: two runs, with and without `scene.probe`, give
identical `--hash-frames` files (14,801 lines).

A **scene** is the part of the log between two accepted keys (`C` lines): what
the game drew in answer to one key. `scenelog.py scenes` cuts the decoded files
there and gives each distinct set of calls a signature.

## 2. The draw calls

`drawops.tsv` lists 85 ops by `kind`:

* **Colour state** (inferred): op 00 `c` sets `$54 = c AND $F0` and
  `$55 = c << 4`; the rectangle ops 01, 02, 03, the panel ops 0C, 0D and the
  masked picture 22 draw with these. A scene that fills a rectangle without
  an earlier 00 uses the colours left by the last 00 of an earlier scene.
* **draw** (01, 02, 03, 0B, 0C, 0D, 20-23, 26, 39, 46): rectangles (x in
  pixels as `u16`, y in rows), the selection box (02 EORs it, so it is drawn
  and erased by the same op), pictures (20 builds a bitmap, 21 and 22 copy it,
  26 blits) and icons (23, at the text position).
* **text** (14-19, 1C, 1F, 24, 25, 3C, 58, 63): 16 sets the text position
  (x pixels, y row), 17 sets x and moves y down by `dy` (measured: the `T`
  line x, y equal the position of the last 16 or 17). The string ops draw at
  that position: 18 left, 19 right-aligned, 1C centred, 3C and 1F wrapped; 14
  chooses an item of a list and 15 draws it. Every one of them reaches `$9FA4`,
  so the `T` line carries the text itself.
* **number** (1A, 1B, 1D, 1E, 3D): print a big-endian number in decimal by a
  nested 18 or 19, so each also gives a `T` line.
* **sound** (06): `count d1 d2`, a tone on the speaker.
* **screen** (30-77, one row per handler op): `op 00` draws that screen; the
  argument is `x8` (49 has two). The first screen call with argument 0 is the
  name of the scene in `scenes` output. 05 and 07 (control) redraw screens
  without naming one.
* **slot** (09, 0A): set up the slots and the selection box; with the `S` lines
  they say what a key can select.
* **control** (05, 07, 08, 6D): not draws themselves; 08 is the input loop.
