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

# The rules of P15 that are fields of the game (BalanceRules), switched off and on.
off=()
on=()
for rule in equal_goals=1 level_growth=10 last_level=2599 fall_chance=5 wide_ad_sum=1 same_time=1; do
  off+=(--base "game.${rule%=*}=0")
  on+=("game.$rule")
done
calm=() # the alternative to a price floor: smaller swings of the six commodities
for t in resources forestry agriculture biology pharmaceutics medical; do
  calm+=("technology.$t.spread=110")
done

for command in values strategies computers missions random market prices sizes modules scale; do
  table "$command" "$command"
done
for command in levels habits race; do
  table "$command" "$command"
done
table market_original market growth=original
table market_calm market "${calm[@]}"
for file in scenarios/*.txt; do
  table "play_$(basename "$file" .txt)" play "@$file"
done
table compare_rebalanced --base rebalanced=0 compare rebalanced=1
table compare_solar60 --base rebalanced=0 compare module.solar.power=60
table compare_original compare growth=original
table compare_calm compare "${calm[@]}"
table compare_cap --base game.last_level=0 compare game.last_level=2599
table compare_rotate compare rule.rotate=1
table compare_rules "${off[@]}" compare "${on[@]}"
table modules_original modules rebalanced=0
table modules_solar60 modules rebalanced=0 module.solar.power=60
table modules_no_cap modules game.last_level=0
