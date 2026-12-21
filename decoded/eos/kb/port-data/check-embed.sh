#!/bin/sh
# Reruns the port data generator and fails if any generated file changes.
# Usage: check-embed.sh [image-dir [output-dir]]
dir=$(cd "$(dirname "$0")" && pwd)
out=${2:-$dir/../../port/data/generated}
out=$(cd "$out" && pwd) || exit 2
before=$(mktemp) || exit 2
after=$(mktemp) || exit 2
trap 'rm -f "$before" "$after"' EXIT
set -- ${1:+--image-dir "$1"} --output-dir "$out"
(cd "$out" && sha256sum *) > "$before" || exit 1
python3 "$dir/embed_data.py" "$@" || exit 1
(cd "$out" && sha256sum *) > "$after" || exit 1
cmp "$before" "$after" && echo "embed: generated files unchanged"
