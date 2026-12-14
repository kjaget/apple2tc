#!/bin/bash
# Verify the EOS disk images against this knowledge base.
# Set EOS_DISK_DIR if the images are somewhere else.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
dir=${EOS_DISK_DIR:-/home/ubuntu/eos/EOS_Crack}
exec python3 "$here/../../../tools/re/kb.py" check --kb "$here" \
  d1="$dir/d1_boot.dsk" d2="$dir/d2_archive.dsk" d3="$dir/d3_mission.dsk"
