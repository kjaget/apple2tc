#!/bin/sh
# Runs the EOS port checks.
# Usage: run-checks.sh <build-dir> [name ...]
# With no name, runs every check. Output of each check goes to
# <build-dir>/eos-check-logs/<name>.log. Exit status 1 if any check failed.

if [ $# -lt 1 ]; then
  echo "usage: $0 <build-dir> [name ...]" >&2
  exit 2
fi

build=$1
shift

# Resolve the build directory before changing to the repository root.
case $build in
  /*) ;;
  *) build=$(pwd)/$build ;;
esac

script_dir=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$script_dir/../../../.." && pwd)
cd "$root" || exit 2

all_names="data vector model rules flow scene playthrough visual app-flow playable-rules gameplay-scene startup gate embed"

if [ $# -eq 0 ]; then
  set -- $all_names
fi

B=$build/decoded/eos/port/checks
logdir=$build/eos-check-logs
mkdir -p "$logdir" || exit 2

run_check() {
  name=$1
  case $name in
    data) "$B/eos-data-check" ;;
    vector) "$B/eos-vector-check" --check decoded/eos/port/checks/vectors ;;
    model) "$B/eos-model-check" ;;
    rules) "$B/eos-rules-check" --filter finance-construction-activities-settlement-opponents-events-scoring ;;
    flow) "$B/eos-flow-check" ;;
    scene) "$B/eos-scene-check" ;;
    playthrough) "$B/eos-playthrough-check" ;;
    visual) "$B/eos-visual-state-check" ;;
    app-flow) "$B/eos-app-flow-check" ;;
    playable-rules) "$B/eos-playable-rules-check" ;;
    gameplay-scene) "$B/eos-gameplay-scene-check" ;;
    startup)
      mkdir -p "$logdir/startup" || return 1
      "$build/decoded/eos/port/eos-modern-run" --headless --frames=2000 \
        --hash-frames="$logdir/startup/hashes.txt" || return 1
      distinct=$(awk '{print $3}' "$logdir/startup/hashes.txt" | sort -u | wc -l)
      echo "distinct hashes: $distinct"
      [ "$distinct" -ge 3 ]
      ;;
    gate) python3 decoded/eos/port/checks/gate.py ;;
    embed)
      sha256sum decoded/eos/port/data/generated/* > "$logdir/embed.before" || return 1
      python3 decoded/eos/port/data/embed_data.py || return 1
      sha256sum decoded/eos/port/data/generated/* > "$logdir/embed.after" || return 1
      cmp "$logdir/embed.before" "$logdir/embed.after"
      ;;
    *) echo "unknown check: $name" >&2; return 2 ;;
  esac
}

passed=0
failed=0
status=0
for name in "$@"; do
  case " $all_names " in
    *" $name "*) ;;
    *) echo "unknown check: $name" >&2; exit 2 ;;
  esac
  log=$logdir/$name.log
  run_check "$name" > "$log" 2>&1
  rc=$?
  if [ "$rc" -eq 0 ]; then
    echo "PASS $name"
    passed=$((passed + 1))
  else
    echo "FAIL $name (exit $rc)"
    failed=$((failed + 1))
    status=1
  fi
done

echo "$passed passed, $failed failed"
exit $status
