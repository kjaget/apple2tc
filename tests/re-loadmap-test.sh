#!/bin/bash
# Test of tools/re/loadmap.py on a synthetic disk log. Needs no disk images from
# outside the repository, no emulator and no build; runs from any directory.
set -euo pipefail

here=$(cd "$(dirname "$0")" && pwd)
lm="$here/../tools/re/loadmap.py"
kb="$here/../tools/re/kb.py"

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT

fail() { echo "FAIL: $*" >&2; exit 1; }

# Three bursts:
#   burst 1: 40 events at frames 100..139, one per frame
#   burst 2: 3 events at frames 300, 301, 305
#   burst 3: 1 event at frame 1000
python3 - "$tmp/log" <<'PY'
import sys
frames = list(range(100, 140)) + [300, 301, 305, 1000]
with open(sys.argv[1], "w", encoding="ascii", newline="\n") as f:
    f.write("# a2host disk log v1\n")
    f.write("frame\tcycle\tdrive\timage\ttrack\tsector\tphys\n")
    for i, frame in enumerate(frames):
        f.write(f"{frame}\t{frame * 100}\t1\tsynthetic.dsk\t00\t{i % 16:02X}\t{i % 16:02X}\n")
PY

# 1. bursts with the default gap of 60: three bursts with the expected rows.
out=$("$lm" bursts "$tmp/log")
[ "$(echo "$out" | head -n 1)" = $'burst\tfirst\tlast\tevents\timages' ] || fail "bursts header: $out"
[ "$(echo "$out" | tail -n +2)" = $'1\t100\t139\t40\tsynthetic.dsk\n2\t300\t305\t3\tsynthetic.dsk\n3\t1000\t1000\t1\tsynthetic.dsk' ] \
  || fail "bursts rows: $out"

# 2. A gap of 400 merges bursts 1 and 2 (161 frames apart), not 3 (695 apart).
out=$("$lm" bursts "$tmp/log" --gap 400)
[ "$(echo "$out" | tail -n +2 | wc -l)" -eq 2 ] || fail "bursts --gap 400 is not two bursts: $out"
[ "$(echo "$out" | sed -n 2p | cut -f4)" = "43" ] || fail "merged burst does not have 43 events: $out"

# 3. Snapshot frames with the defaults (gap 60, margin 2, every 16).
#    Burst 1 (40 events, frames 100..139): events at positions 16 and 32 are
#    frames 115 and 131, and the last event is frame 139. Each plus margin 2:
#    117, 133, 141. Burst 2 (300, 301, 305): no position is a multiple of 16,
#    so only the last event counts: 305 + 2 = 307. Burst 3: 1000 + 2 = 1002.
out=$("$lm" snapframes "$tmp/log" | tr '\n' ' ')
[ "$out" = "117 133 141 307 1002 " ] || fail "snapframes defaults: [$out]"

# 4. --every 1000 leaves only the last event of each burst.
out=$("$lm" snapframes "$tmp/log" --every 1000 | tr '\n' ' ')
[ "$out" = "141 307 1002 " ] || fail "snapframes --every 1000: [$out]"

# 5. Over --max: nothing on stdout, a message on stderr, status 1.
set +e
out=$("$lm" snapframes "$tmp/log" --max 3 2>"$tmp/err5")
rc=$?
set -e
[ "$rc" -eq 1 ] || fail "snapframes --max 3 exited $rc, expected 1"
[ -z "$out" ] || fail "snapframes --max 3 printed to stdout: $out"
grep -q 'raise --max' "$tmp/err5" || fail "snapframes --max 3 did not say to raise --max"

# 6. A log whose first line is wrong is refused with status 2.
printf 'not a log\n' >"$tmp/bad"
set +e
"$lm" bursts "$tmp/bad" >/dev/null 2>&1
rc=$?
set -e
[ "$rc" -eq 2 ] || fail "bursts on a bad log exited $rc, expected 2"

# An empty log (header only) prints no snapshot frames and exits 0.
head -n 2 "$tmp/log" >"$tmp/empty"
out=$("$lm" snapframes "$tmp/empty")
[ -z "$out" ] || fail "snapframes on an empty log printed: $out"

# ---- T5: locate ----------------------------------------------------------
# Two synthetic images, a knowledge base made by kb.py, a log, and snapshots
# made by hand. Each event tests one case; the comments say which.
python3 - "$tmp" <<'GEN'
import hashlib
import pathlib
import sys

out = pathlib.Path(sys.argv[1])

def sector(tag):
    return b"".join(hashlib.sha256(f"{tag}:{i}".encode()).digest() for i in range(8))

def image(name):
    data = bytearray()
    for t in range(35):
        for s in range(16):
            if name == "x" and (t, s) == (0, 0):
                data += bytes(256)               # uniform: all zeros
            else:
                data += sector(f"{name}{t}.{s}")
    return bytes(data)

X = image("x")
Y = image("y")
(out / "x.dsk").write_bytes(X)
(out / "y.dsk").write_bytes(Y)

def xs(t, s):
    return X[(t * 16 + s) * 256:(t * 16 + s + 1) * 256]

def ys(t, s):
    return Y[(t * 16 + s) * 256:(t * 16 + s + 1) * 256]

(out / "snap").mkdir()
# Frame 3 has T01 S02 at $0A00. Frame 8 has it at $0800. An event at frame 5
# must use frame 8, so it must come out at $0800.
ram3 = bytearray(65536)
ram3[0x0A00:0x0B00] = xs(1, 2)
(out / "snap" / "00000003.ram").write_bytes(bytes(ram3))
(out / "snap" / "00000003.lc").write_bytes(bytes(16384))

ram8 = bytearray(65536)
ram8[0x0800:0x0900] = xs(1, 2)     # located, ordinary address
ram8[0x1234:0x1334] = xs(1, 3)     # located, odd address
ram8[0x2000:0x2100] = xs(1, 4)     # ambiguous: two copies
ram8[0x3000:0x3100] = xs(1, 4)
ram8[0x0400:0x0500] = ys(0, 5)     # located on the other disk
# T01 S05 is deliberately not put anywhere: absent.
lc8 = bytearray(16384)
lc8[0x1000:0x1100] = xs(1, 6)      # bank 2 at $D000 (offset 4096)
lc8[0x2100:0x2200] = xs(1, 7)      # high half at $E100 (offset 8192 + 256)
(out / "snap" / "00000008.ram").write_bytes(bytes(ram8))
(out / "snap" / "00000008.lc").write_bytes(bytes(lc8))

# Log: (frame, image, track, logical sector). Cycles are frame * 1000.
phys = [0x0, 0xD, 0xB, 0x9, 0x7, 0x5, 0x3, 0x1, 0xE, 0xC, 0xA, 0x8, 0x6, 0x4, 0x2, 0xF]
events = [
    (5, "x.dsk", 1, 2), (5, "x.dsk", 1, 3), (6, "x.dsk", 1, 4), (6, "x.dsk", 1, 5),
    (7, "x.dsk", 1, 6), (7, "x.dsk", 1, 7), (8, "y.dsk", 0, 5),
    (9, "x.dsk", 0, 0),                # uniform
    (20, "x.dsk", 2, 0),               # after the last snapshot
]
with open(out / "log", "w", encoding="ascii", newline="\n") as f:
    f.write("# a2host disk log v1\n")
    f.write("frame\tcycle\tdrive\timage\ttrack\tsector\tphys\n")
    for frame, image_name, track, sec in events:
        f.write(f"{frame}\t{frame * 1000}\t1\t{image_name}\t{track:02X}\t{sec:02X}\t{phys[sec]:02X}\n")
GEN

kbt="$tmp/kb5"
"$kb" init --kb "$kbt" x="$tmp/x.dsk" y="$tmp/y.dsk" >/dev/null
"$lm" locate --kb "$kbt" --recording syn --log "$tmp/log" --snap "$tmp/snap" \
  --out "$tmp/loads5.tsv" x="$tmp/x.dsk" y="$tmp/y.dsk" 2>"$tmp/err5b" ||
  fail "locate exited $?"

# The stderr summary.
[ "$(cat "$tmp/err5b")" = "locate: 9 events, 5 located, 1 uniform, 1 absent, 1 ambiguous, 1 no-snapshot" ] ||
  fail "locate summary: $(cat "$tmp/err5b")"

# The rows, exactly.
want=$'recording\tframe\tcycle\tgroup\tdisk\ttrack\tsector\tram_lo\tram_hi\tbank\tevidence
syn\t5\t5000\tb1\tx\t01\t02\t0800\t08FF\tmain\tsnap:8
syn\t5\t5000\tb1\tx\t01\t03\t1234\t1333\tmain\tsnap:8
syn\t6\t6000\tb1\tx\t01\t04\t-\t-\t-\tambiguous:2
syn\t6\t6000\tb1\tx\t01\t05\t-\t-\t-\tabsent
syn\t7\t7000\tb1\tx\t01\t06\tD000\tD0FF\tlc2\tsnap:8
syn\t7\t7000\tb1\tx\t01\t07\tE100\tE1FF\thi\tsnap:8
syn\t8\t8000\tb1\ty\t00\t05\t0400\t04FF\tmain\tsnap:8
syn\t9\t9000\tb1\tx\t00\t00\t-\t-\t-\tuniform
syn\t20\t20000\tb1\tx\t02\t00\t-\t-\t-\tno-snapshot'
[ "$(cat "$tmp/loads5.tsv")" = "$want" ] || fail "loads.tsv from locate: $(cat "$tmp/loads5.tsv")"

# A missing .lc is refused.
mkdir "$tmp/snapbad"
cp "$tmp/snap/00000008.ram" "$tmp/snapbad/"
set +e
"$lm" locate --kb "$kbt" --recording syn --log "$tmp/log" --snap "$tmp/snapbad" \
  --out "$tmp/x.tsv" x="$tmp/x.dsk" y="$tmp/y.dsk" >/dev/null 2>&1
rc=$?
set -e
[ "$rc" -eq 2 ] || fail "locate with a missing .lc exited $rc, expected 2"

# An image that is not the one the knowledge base describes is refused.
cp "$tmp/x.dsk" "$tmp/x-changed.dsk"
printf '\x01' | dd of="$tmp/x-changed.dsk" bs=1 seek=5000 conv=notrunc status=none
set +e
"$lm" locate --kb "$kbt" --recording syn --log "$tmp/log" --snap "$tmp/snap" \
  --out "$tmp/x.tsv" x="$tmp/x-changed.dsk" y="$tmp/y.dsk" >/dev/null 2>&1
rc=$?
set -e
[ "$rc" -eq 2 ] || fail "locate with a changed image exited $rc, expected 2"

# ---- T6: apply and report ------------------------------------------------
# Uses the T5 knowledge base (copied) and the T5 locate output.
kb6="$tmp/kb6"
cp -r "$kbt" "$kb6"

out=$("$lm" apply --kb "$kb6" "$tmp/loads5.tsv")
[ "$out" = "apply: 9 loads rows added, 0 loads rows upgraded, 1 overlays added, 9 sectors changed" ] ||
  fail "apply first run: $out"
[ "$(wc -l < "$kb6/loads.tsv")" -eq 10 ] || fail "loads.tsv has $(wc -l < "$kb6/loads.tsv") lines, expected 10"

# The overlay: distinct sectors sorted by disk, track, sector, runs as ranges.
want_ov=$'overlay\tcontent_hash\tram_lo\tram_hi\tbank\tsource_sectors\tevidence
L01\t-\t0400\t1333\tmain\tx:00:00,x:01:02-07,x:02:00,y:00:05\tP1:syn'
[ "$(cat "$kb6/overlays.tsv")" = "$want_ov" ] || fail "overlays.tsv: $(cat "$kb6/overlays.tsv")"

# Sectors: the nine read ones are loaded and point at L01; the rest are unread.
python3 - "$kb6/sectors.tsv" <<'CHK' || fail "sectors.tsv after apply"
import sys
read = {("x", "00", "00"), ("x", "01", "02"), ("x", "01", "03"), ("x", "01", "04"),
        ("x", "01", "05"), ("x", "01", "06"), ("x", "01", "07"), ("x", "02", "00"),
        ("y", "00", "05")}
rows = [line.split("\t") for line in open(sys.argv[1], encoding="utf-8").read().split("\n")[1:] if line]
for r in rows:
    key = (r[0], r[1], r[2])
    if key in read:
        assert r[7] == "loaded" and r[8] == "L01" and r[9] == "observed" and r[10] == "loads.tsv", r
    else:
        assert r[7] == "unread" and r[8] == "-" and r[9] == "-" and r[10] == "-", r
assert sum(1 for r in rows if (r[0], r[1], r[2]) in read) == 9
CHK

# The report, before any second recording.
report_want=$'x: sectors=560 uniform=1 read=8 read_located=4 read_unlocated_nonuniform=3 unread_nonuniform=552
y: sectors=560 uniform=0 read=1 read_located=1 read_unlocated_nonuniform=0 unread_nonuniform=559'
[ "$("$lm" report --kb "$kb6")" = "$report_want" ] || fail "report: $("$lm" report --kb "$kb6")"
want_list=$'x\t01\t04\tambiguous:2\nx\t01\t05\tabsent\nx\t02\t00\tno-snapshot'
[ "$("$lm" report --kb "$kb6" --list-unlocated | tail -n 3)" = "$want_list" ] || fail "report --list-unlocated"

# Applying the same files again changes nothing.
cp "$kb6/loads.tsv" "$tmp/b.loads"; cp "$kb6/overlays.tsv" "$tmp/b.ov"; cp "$kb6/sectors.tsv" "$tmp/b.sec"
out=$("$lm" apply --kb "$kb6" "$tmp/loads5.tsv")
[ "$out" = "apply: 0 loads rows added, 0 loads rows upgraded, 0 overlays added, 0 sectors changed" ] || fail "apply again: $out"
cmp -s "$tmp/b.loads" "$kb6/loads.tsv" && cmp -s "$tmp/b.ov" "$kb6/overlays.tsv" &&
  cmp -s "$tmp/b.sec" "$kb6/sectors.tsv" || fail "apply again changed a file"

# A second recording with the same sector set reuses L01 and adds its name.
sed 's/^syn\t/syn2\t/' "$tmp/loads5.tsv" >"$tmp/loads-syn2.tsv"
out=$("$lm" apply --kb "$kb6" "$tmp/loads-syn2.tsv")
[ "$out" = "apply: 9 loads rows added, 0 loads rows upgraded, 0 overlays added, 0 sectors changed" ] || fail "apply syn2: $out"
[ "$(tail -n 1 "$kb6/overlays.tsv")" = $'L01\t-\t0400\t1333\tmain\tx:00:00,x:01:02-07,x:02:00,y:00:05\tP1:syn,syn2' ] ||
  fail "overlay evidence after syn2: $(tail -n 1 "$kb6/overlays.tsv")"

# A third recording whose located range differs: a conflict, and the overlay is left alone.
python3 - "$tmp/loads5.tsv" "$tmp/loads-syn3.tsv" <<'SYN3'
import sys
src, dst = sys.argv[1], sys.argv[2]
lines = open(src, encoding="utf-8").read().split("\n")
out = []
for line in lines:
    if line.startswith("syn\t"):
        f = line.split("\t")
        f[0] = "syn3"
        if f[4] == "y":
            f[7], f[8] = "0500", "05FF"
        line = "\t".join(f)
    out.append(line)
open(dst, "w", encoding="utf-8", newline="\n").write("\n".join(out))
SYN3
set +e
out=$("$lm" apply --kb "$kb6" "$tmp/loads-syn3.tsv" 2>"$tmp/err6c")
rc=$?
set -e
[ "$rc" -eq 0 ] || fail "apply with a conflict exited $rc"
[ "$(cat "$tmp/err6c")" = "CONFLICT overlay L01: range main:0400-1333 differs from main:0500-1333" ] ||
  fail "conflict message: $(cat "$tmp/err6c")"
[ "$out" = "apply: 9 loads rows added, 0 loads rows upgraded, 0 overlays added, 0 sectors changed" ] || fail "apply syn3: $out"
[ "$(tail -n 1 "$kb6/overlays.tsv")" = $'L01\t-\t0400\t1333\tmain\tx:00:00,x:01:02-07,x:02:00,y:00:05\tP1:syn,syn2' ] ||
  fail "conflict changed the overlay row"

# A # line in any of the three files: refused with status 1, nothing changed.
kb8="$tmp/kb8"
cp -r "$kbt" "$kb8"
"$lm" apply --kb "$kb8" "$tmp/loads5.tsv" >/dev/null
printf '# a note\n' >>"$kb8/sectors.tsv"
cp "$kb8/loads.tsv" "$tmp/c.loads"; cp "$kb8/overlays.tsv" "$tmp/c.ov"; cp "$kb8/sectors.tsv" "$tmp/c.sec"
set +e
"$lm" apply --kb "$kb8" "$tmp/loads-syn2.tsv" >/dev/null 2>&1
rc=$?
set -e
[ "$rc" -eq 1 ] || fail "apply with a # line exited $rc, expected 1"
cmp -s "$tmp/c.loads" "$kb8/loads.tsv" && cmp -s "$tmp/c.ov" "$kb8/overlays.tsv" &&
  cmp -s "$tmp/c.sec" "$kb8/sectors.tsv" || fail "apply with a # line changed a file"

# ---- T1: locate --window, and apply upgrades ----------------------------
# A knowledge base with one disk, w, and snapshots at frames 20, 25, 51 and 54.
#   Read P (w T01 S03) at frame 20. It is in the snapshot at 25 only, once.
#   Read Q (w T01 S04) at frame 50. In the snapshot at 51 it is twice; at 54 once.
# So for P: window 0 and 3 are absent (the first candidate is frame 20, which
# has nothing), window 10 locates it at frame 25. For Q: window 0 is ambiguous
# (the first snapshot at or after 50 is 51), window 10 locates it at 54.
python3 - "$tmp" <<'WIN'
import hashlib
import pathlib
import sys

out = pathlib.Path(sys.argv[1])


def sector(tag):
    return b"".join(hashlib.sha256(f"{tag}:{i}".encode()).digest() for i in range(8))


image = b"".join(sector(f"w{t}.{s}") for t in range(35) for s in range(16))
(out / "w.dsk").write_bytes(image)
P = image[(1 * 16 + 3) * 256:(1 * 16 + 4) * 256]
Q = image[(1 * 16 + 4) * 256:(1 * 16 + 5) * 256]

(out / "wsnap").mkdir()
for frame in (20, 25, 51, 54):
    ram = bytearray(65536)
    lc = bytearray(16384)
    if frame == 25:
        ram[0x0900:0x0A00] = P
    if frame == 51:
        ram[0x0500:0x0600] = Q
        ram[0x0700:0x0800] = Q
    if frame == 54:
        ram[0x0B00:0x0C00] = Q
    (out / "wsnap" / f"{frame:08d}.ram").write_bytes(bytes(ram))
    (out / "wsnap" / f"{frame:08d}.lc").write_bytes(bytes(lc))

with open(out / "wlog", "w", encoding="ascii", newline="\n") as f:
    f.write("# a2host disk log v1\n")
    f.write("frame\tcycle\tdrive\timage\ttrack\tsector\tphys\n")
    f.write("20\t20000\t1\tw.dsk\t01\t03\t0B\n")
    f.write("50\t50000\t1\tw.dsk\t01\t04\t0D\n")
WIN

kbw="$tmp/kbw"
"$kb" init --kb "$kbw" w="$tmp/w.dsk" >/dev/null
"$lm" locate --kb "$kbw" --recording w --log "$tmp/wlog" --snap "$tmp/wsnap" \
  --out "$tmp/w0.tsv" w="$tmp/w.dsk" 2>/dev/null || fail "locate window 0 exited $?"
"$lm" locate --kb "$kbw" --recording w --log "$tmp/wlog" --snap "$tmp/wsnap" --window 0 \
  --out "$tmp/w00.tsv" w="$tmp/w.dsk" 2>/dev/null || fail "locate --window 0 exited $?"
cmp -s "$tmp/w0.tsv" "$tmp/w00.tsv" || fail "--window 0 is not the default"
"$lm" locate --kb "$kbw" --recording w --log "$tmp/wlog" --snap "$tmp/wsnap" --window 3 \
  --out "$tmp/w3.tsv" w="$tmp/w.dsk" 2>/dev/null || fail "locate window 3 exited $?"
"$lm" locate --kb "$kbw" --recording w --log "$tmp/wlog" --snap "$tmp/wsnap" --window 10 \
  --out "$tmp/w10.tsv" w="$tmp/w.dsk" 2>"$tmp/errw10" || fail "locate window 10 exited $?"

# The rows, exactly, for each window.
data_rows() { tail -n +2 "$1"; }
[ "$(data_rows "$tmp/w0.tsv")" = $'w\t20\t20000\tb1\tw\t01\t03\t-\t-\t-\tabsent\nw\t50\t50000\tb1\tw\t01\t04\t-\t-\t-\tambiguous:2' ] ||
  fail "window 0 rows: $(data_rows "$tmp/w0.tsv")"
[ "$(data_rows "$tmp/w3.tsv")" = $'w\t20\t20000\tb1\tw\t01\t03\t-\t-\t-\tabsent\nw\t50\t50000\tb1\tw\t01\t04\t-\t-\t-\tambiguous:2' ] ||
  fail "window 3 rows: $(data_rows "$tmp/w3.tsv")"
[ "$(data_rows "$tmp/w10.tsv")" = $'w\t20\t20000\tb1\tw\t01\t03\t0900\t09FF\tmain\tsnap:25\nw\t50\t50000\tb1\tw\t01\t04\t0B00\t0BFF\tmain\tsnap:54' ] ||
  fail "window 10 rows: $(data_rows "$tmp/w10.tsv")"
[ "$(cat "$tmp/errw10")" = "locate: 2 events, 2 located, 0 uniform, 0 absent, 0 ambiguous, 0 no-snapshot" ] ||
  fail "window 10 summary: $(cat "$tmp/errw10")"

# Apply the window-0 result, then the window-10 result over it, for the read P
# only: its row goes from absent to located, which is one upgrade.
head -n 1 "$tmp/w10.tsv" >"$tmp/p10.tsv"
awk -F'\t' 'NR>1 && $2=="20"' "$tmp/w10.tsv" >>"$tmp/p10.tsv"
head -n 1 "$tmp/w0.tsv" >"$tmp/p0.tsv"
awk -F'\t' 'NR>1 && $2=="20"' "$tmp/w0.tsv" >>"$tmp/p0.tsv"

kbu="$tmp/kbu"
cp -r "$kbw" "$kbu"
out=$("$lm" apply --kb "$kbu" "$tmp/p0.tsv")
[ "$out" = "apply: 1 loads rows added, 0 loads rows upgraded, 1 overlays added, 1 sectors changed" ] ||
  fail "apply window-0 P: $out"
out=$("$lm" apply --kb "$kbu" "$tmp/p10.tsv")
[ "$out" = "apply: 0 loads rows added, 1 loads rows upgraded, 0 overlays added, 0 sectors changed" ] ||
  fail "apply window-10 P over window-0 P: $out"
[ "$(data_rows "$kbu/loads.tsv" | grep -c '	0900	09FF	main	')" -eq 1 ] ||
  fail "upgraded loads row is not at 0900: $(cat "$kbu/loads.tsv")"

# Applying the same window-10 file again changes nothing.
cp "$kbu/loads.tsv" "$tmp/u.loads"
out=$("$lm" apply --kb "$kbu" "$tmp/p10.tsv")
[ "$out" = "apply: 0 loads rows added, 0 loads rows upgraded, 0 overlays added, 0 sectors changed" ] ||
  fail "apply window-10 P again: $out"
cmp -s "$tmp/u.loads" "$kbu/loads.tsv" || fail "second apply changed loads.tsv"

# Two located rows for the same read that differ: a conflict; the existing row is kept.
sed 's/\t0900\t09FF\tmain\tsnap:25/\t0A00\t0AFF\tmain\tsnap:25/' "$tmp/p10.tsv" >"$tmp/p10x.tsv"
out=$("$lm" apply --kb "$kbu" "$tmp/p10x.tsv" 2>"$tmp/errwc")
[ "$out" = "apply: 0 loads rows added, 0 loads rows upgraded, 0 overlays added, 0 sectors changed" ] ||
  fail "apply conflicting P: $out"
grep -q '^CONFLICT loads w frame 20 w T01 S03: main:0900-09FF differs from main:0A00-0AFF$' "$tmp/errwc" ||
  fail "no CONFLICT line: $(cat "$tmp/errwc")"
cmp -s "$tmp/u.loads" "$kbu/loads.tsv" || fail "conflict changed loads.tsv"

echo "re-loadmap-test: ok"
