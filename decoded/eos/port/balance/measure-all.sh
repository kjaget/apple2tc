#!/bin/bash
# Measures every table and single number of FINDINGS.md again, each into a file of its own.
#   ./measure-all.sh OUT_DIR                 about 7 minutes with 30 threads
#   ./measure-all.sh OUT_DIR --games 0.2     a quick look; any option of balance.py
# To see what a change of the rules or of the simulated player did, compare two such folders
# with diff -r.
set -eu
if [ $# -lt 1 ]; then
  echo "usage: measure-all.sh OUT_DIR [option of balance.py ...]" >&2
  exit 1
fi
mkdir -p "$1"
out=$(cd "$1" && pwd)
options=("${@:2}")
cd "$(dirname "$0")"

table() { # FILE COMMAND [CHANGE ...]
  echo "$1"
  python3 balance.py "${options[@]}" "${@:2}" > "$out/$1.txt"
}

all=(@proposals/modules.txt @proposals/market.txt @proposals/rules.txt)
calm=() # the alternative to a price floor: smaller swings of the six commodities
for t in resources forestry agriculture biology pharmaceutics medical; do
  calm+=("technology.$t.spread=110")
done

for command in values strategies computers missions random market prices sizes modules scale; do
  table "$command" "$command"
done
for command in levels habits race; do # with the values and the floor decided on 2026-12-23
  table "$command" "$command" @proposals/modules.txt @proposals/market.txt
done
table market_original market growth=original
table market_floor market @proposals/market.txt
table market_calm market "${calm[@]}"
for file in scenarios/*.txt; do
  table "play_$(basename "$file" .txt)" play "@$file"
done
table compare_modules compare @proposals/modules.txt
table compare_solar60 compare module.solar.power=60
table compare_floor compare @proposals/market.txt
table compare_original compare growth=original
table compare_calm compare "${calm[@]}"
table compare_cap compare rule.level_cap=2599
table compare_rotate compare rule.rotate=1
table compare_all compare "${all[@]}"
table compare_decided compare @proposals/modules.txt @proposals/market.txt
table compare_questions --base @proposals/modules.txt --base @proposals/market.txt \
  compare @proposals/questions.txt
table modules_proposal modules @proposals/modules.txt
table modules_solar60 modules module.solar.power=60
table modules_cap modules rule.level_cap=2599
table modules_all modules "${all[@]}"
