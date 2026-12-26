#!/bin/sh
# Draws every picture of the two looks again, one script after the other (each uses several cores).
# Usage: art/draw-looks.sh [OUTDIR]
# OUTDIR: else frontend/skin/data, which the program is built from. Fetches the map data first if
# it is not there, and draws the module sprites (art/round3) if they are not.
set -eu
art=$(cd "$(dirname "$0")" && pwd)
out=${1:-$art/../frontend/skin/data}
mkdir -p "$out"
[ -f "$art/geodata/florida_mask.npy" ] || python3 -I "$art/geodata/fetch.py"
[ -d "$art/round3/sprites" ] || python3 "$art/round3/render.py"
for script in skin/pieces skin/name skin/marks skin/cargo skin/patches vehicles/render \
  backdrops/ground backdrops/moons backdrops/globes backdrops/render; do
  start=$(date +%s)
  python3 "$art/$script.py" "$out" > /dev/null
  echo "$script: $(($(date +%s) - start)) s"
done
