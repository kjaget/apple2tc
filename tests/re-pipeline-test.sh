#!/bin/bash
# The load-map pipeline end to end on the tracked dsk/dos33.dsk (P1 T7):
# recordings.tsv -> rerun -> disk log -> snapframes -> snapshots -> locate ->
# apply -> report. Nothing here is EOS; it checks that the pipeline is general.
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

# run_pipeline DIR: steps 1-5 of the plan, all output under DIR.
run_pipeline() {
  local dir=$1
  mkdir -p "$dir"
  python3 "$re/kb.py" init --kb "$dir/kb" dos=../dsk/dos33.dsk >/dev/null ||
    fail "kb.py init"
  printf 'boot\t-\t600\tdos\t-\t-\t-\t-\tboot only\n' >>"$dir/kb/recordings.tsv"

  python3 "$re/rerun.py" --kb "$dir/kb" --a2run "$a2run" dos=../dsk/dos33.dsk boot -- \
    --disk-log="$dir/log" --hash-frames="$dir/h1" >"$dir/rerun1.out" 2>&1 ||
    fail "rerun with --disk-log"

  python3 "$re/loadmap.py" snapframes "$dir/log" >"$dir/frames" || fail "snapframes"
  [ -s "$dir/frames" ] || fail "snapframes printed no frames"

  mkdir "$dir/snap"
  python3 "$re/rerun.py" --kb "$dir/kb" --a2run "$a2run" dos=../dsk/dos33.dsk boot -- \
    --snapshot-frames="$dir/frames" --snapshot-dir="$dir/snap" --hash-frames="$dir/h2" \
    >"$dir/rerun2.out" 2>&1 || fail "rerun with snapshots"
  cmp -s "$dir/h1" "$dir/h2" || fail "taking snapshots changed the run"

  python3 "$re/loadmap.py" locate --kb "$dir/kb" --recording boot --log "$dir/log" \
    --snap "$dir/snap" --out "$dir/loads" dos=../dsk/dos33.dsk 2>"$dir/locate.err" ||
    fail "locate"
  python3 "$re/loadmap.py" apply --kb "$dir/kb" "$dir/loads" >"$dir/apply.out" || fail "apply"
}

run_pipeline "$tmp/run1"

# 6. Checks on the knowledge base.
python3 - "$tmp/run1" "$re/loadmap.py" <<'PY' || fail "pipeline checks (see above)"
import subprocess
import sys

run = sys.argv[1]
loadmap = sys.argv[2]
kb = f"{run}/kb"

def tsv(name):
    with open(f"{kb}/{name}", encoding="utf-8") as f:
        lines = f.read().split("\n")
    return [line.split("\t") for line in lines[1:] if line]

events = sum(1 for line in open(f"{run}/log", encoding="utf-8")
             if line and not line.startswith("#")) - 1
loads = tsv("loads.tsv")
assert len(loads) == events, f"loads.tsv has {len(loads)} rows, the log has {events} events"
located = [r for r in loads if r[7] != "-"]
assert located, "no row has a location"
for r in located:
    assert int(r[8], 16) == int(r[7], 16) + 255, r
sectors = tsv("sectors.tsv")
read_keys = {(r[5], r[6]) for r in loads}
for r in sectors:
    if (r[1], r[2]) in read_keys:
        assert r[7] == "loaded", r
report = subprocess.run([sys.executable, loadmap, "report", "--kb", kb],
                        capture_output=True, text=True, check=True).stdout
dos_line = [line for line in report.splitlines() if line.startswith("dos: sectors=560")]
assert dos_line, report

# 8. Measured numbers: how much of what was read is located. Uniform sectors are
# never located, so read_located and read_unlocated_nonuniform together are the
# read non-uniform sectors. The check is at least half of them, as the plan says.
fields = dict(item.split("=") for item in dos_line[0].split(": ", 1)[1].split())
read_located = int(fields["read_located"])
unlocated = int(fields["read_unlocated_nonuniform"])
share = read_located / (read_located + unlocated)
print(f"measured: {sum(1 for r in loads if r[7] != '-')} of {len(loads)} events located; "
      f"{read_located} of {read_located + unlocated} read non-uniform sectors "
      f"({100 * share:.1f}%) located")
assert share >= 0.5, f"only {100 * share:.1f}% of read non-uniform sectors are located"
PY

# 7. A second run, in a second directory, gives the same loads.tsv.
run_pipeline "$tmp/run2"
cmp -s "$tmp/run1/kb/loads.tsv" "$tmp/run2/kb/loads.tsv" ||
  fail "two runs of the pipeline give different loads.tsv"

echo "re-pipeline-test: ok"
