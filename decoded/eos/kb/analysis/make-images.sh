#!/bin/bash
# Rebuild the P2 work directory: memory images and access maps for every
# recording that images.tsv names (P2 T13 steps 3-6, P3 T1).
#
#   make-images.sh WORK [A2RUN]
#
# WORK is created if it does not exist. A2RUN defaults to
# cmake-build-release/tools/a2run/a2run in the repository root. The disk
# images are in EOS_DISK_DIR (default /home/ubuntu/eos/EOS_Crack) and are
# checked against disks.tsv first. Recordings are taken in recordings.tsv
# order, and only those that images.tsv uses. The images go to WORK/work.
set -euo pipefail

if [ $# -lt 1 ] || [ $# -gt 2 ]; then
  echo "usage: make-images.sh WORK [A2RUN]" >&2
  exit 2
fi

here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../../.." && pwd)
kb=$(cd "$here/.." && pwd)
disk_dir=${EOS_DISK_DIR:-/home/ubuntu/eos/EOS_Crack}

mkdir -p "$1"
work=$(cd "$1" && pwd)
a2run=${2:-$root/cmake-build-release/tools/a2run/a2run}
if [ ! -x "$a2run" ]; then
  echo "make-images.sh: $a2run is not an executable" >&2
  exit 2
fi
a2run=$(cd "$(dirname "$a2run")" && pwd)/$(basename "$a2run")

"$kb/check-disks.sh"

# Recordings that images.tsv uses: first_recording, and the recording part
# of each seen entry (recording:frame, a final +N ignored).
used=$(awk -F'\t' '
  NR > 1 {
    if ($5 != "") print $5
    n = split($7, s, ",")
    for (i = 1; i <= n; i++) {
      if (s[i] == "") continue
      sub(/:[^:]*$/, "", s[i])
      print s[i]
    }
  }' "$kb/images.tsv" | sort -u)

selected=$(awk -F'\t' -v used="$(echo "$used" | tr "\n" " ")" '
  BEGIN { n = split(used, u, " "); for (i = 1; i <= n; i++) want[u[i]] = 1 }
  NR > 1 && ($1 in want) { print $1 "\t" $3 }
' "$kb/recordings.tsv")

count_used=$(echo "$used" | grep -c . || true)
count_selected=$(echo "$selected" | grep -c . || true)
if [ "$count_used" != "$count_selected" ]; then
  echo "make-images.sh: a recording used by images.tsv is not in recordings.tsv" >&2
  exit 1
fi

disks=("d1=$disk_dir/d1_boot.dsk" "d2=$disk_dir/d2_archive.dsk" "d3=$disk_dir/d3_mission.dsk")
rerun=("$root/tools/re/rerun.py" --kb "$kb" --a2run "$a2run")
images=("$root/tools/re/images.py")

while IFS=$'\t' read -r id frames; do
  if ! [[ "$frames" =~ ^[0-9]+$ ]]; then
    echo "make-images.sh: $id: frames is not a number" >&2
    exit 1
  fi
  # 1. disk log of the recording
  "${rerun[@]}" "${disks[@]}" "$id" -- --disk-log="$work/$id.log"
  # 2. the frames to snapshot, with and without the kinds
  "${images[@]}" frames "$work/$id.log" --frames "$frames" --kinds > "$work/$id.kinds"
  "${images[@]}" frames "$work/$id.log" --frames "$frames" > "$work/$id.frames"
  # 3. snapshots and access maps at those frames
  mkdir -p "$work/$id.snap"
  "${rerun[@]}" "${disks[@]}" "$id" -- --snapshot-frames="$work/$id.frames" \
    --snapshot-dir="$work/$id.snap" --access-map
  # 4. images into work/, then drop the raw snapshots
  "${images[@]}" build --kb "$kb" --recording "$id" --snap "$work/$id.snap" \
    --kinds "$work/$id.kinds" --out "$work/work"
  rm -rf "$work/$id.snap"
  echo "$id: $frames frames, $(wc -l < "$work/$id.frames") snapshot frames"
done <<< "$selected"
