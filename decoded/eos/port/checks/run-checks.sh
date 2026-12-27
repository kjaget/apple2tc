#!/bin/sh
# Runs the EOS port checks.
# Usage: run-checks.sh <build-dir> [name ...]
#        run-checks.sh --windows <dir> [name ...]
# With --windows, <dir> is the folder windows/build.sh filled, and the .exe files
# of <dir>\build\checks\Release run from WSL.
# With no name, runs every check. Output of each check goes to
# <build-dir>/eos-check-logs/<name>.log. Exit status 1 if any check failed.

windows=0
if [ "${1-}" = --windows ]; then
  windows=1
  shift
fi

if [ $# -lt 1 ]; then
  echo "usage: $0 [--windows] <build-dir> [name ...]" >&2
  exit 2
fi

build=$1
shift

# A Windows path (C:\...) is accepted too.
if [ "$windows" -eq 1 ]; then
  case $build in
    ?:*) build=$(wslpath -u "$build") ;;
  esac
fi

case $build in
  /*) ;;
  *) build=$(pwd)/$build ;;
esac

# Every path comes from the script's own directory and the build directory.
script_dir=$(cd "$(dirname "$0")" && pwd)
port=$(cd "$script_dir/.." && pwd)

all_names="data model rules flow playable-rules replay queries ui net"

if [ $# -eq 0 ]; then
  set -- $all_names
fi

# Inside apple2tc the port is a subdirectory of the build tree; standalone it is the root.
if [ -d "$build/decoded/eos/port/checks" ]; then
  P=$build/decoded/eos/port
else
  P=$build
fi
B=$P/checks
x=
vectors=$port/checks/vectors
if [ "$windows" -eq 1 ]; then
  win=$build
  build=$win/build
  B=$build/checks/Release
  x=.exe
  # The copy that was built (windows/build.sh), as a path Windows programs open.
  vectors=$(wslpath -w "$win/port/checks/vectors") || exit 2
  # Hands the look over to them (run_looks).
  export WSLENV="${WSLENV:+$WSLENV:}EOS_CHECK_LOOK"
fi
logdir=$build/eos-check-logs
mkdir -p "$logdir" || exit 2

run_check() {
  name=$1
  case $name in
    data) "$B/owi-data-check$x" ;;
    model) "$B/owi-model-check$x" ;;
    rules) "$B/owi-rules-check$x" --vectors "$vectors" --filter finance-construction-activities-settlement-opponents-events-scoring ;;
    flow) "$B/owi-flow-check$x" ;;
    playable-rules) "$B/owi-playable-rules-check$x" ;;
    replay) "$B/owi-settle-replay$x" --vectors "$vectors" ;;
    queries) run_group "$B"/owi-q_*$x ;;
    ui) run_looks "$B"/owi-ui_*$x ;;
    net)
      rc=0
      run_group "$B"/owi-n_*$x || rc=1
      # The program eos-relay, as a whole (not under Windows: its build is checked on Linux).
      if [ "$windows" -eq 1 ]; then
        echo "relay_program: left out with --windows (eos-relay is checked on Linux)"
      else
        bash "$port/checks/relay_program.sh" "$P" || rc=1
      fi
      return $rc ;;
    *) echo "unknown check: $name" >&2; return 2 ;;
  esac
}

# Runs every executable named; fails if there is none.
run_group() {
  rc=0
  found=0
  for exe in "$@"; do
    [ -x "$exe" ] || continue
    found=1
    echo "== $(basename "$exe")"
    "$exe" || rc=1
  done
  if [ "$found" -eq 0 ]; then
    echo "none: no checks found"
    return 1
  fi
  return $rc
}

# Runs every executable named once in each look of the front end (EOS_CHECK_LOOK, read in
# frontend/imgui/Headless.cpp), all at the same time: each is one thread and some 20 MB.
run_looks() {
  looks="Mission-Control Flight-Deck"
  pids=
  for exe in "$@"; do
    [ -x "$exe" ] || continue
    for look in $looks; do
      EOS_CHECK_LOOK=$(echo "$look" | tr - ' ') "$exe" > "$logdir/$(basename "$exe")-$look.log" 2>&1 &
      pids="$pids $!"
    done
  done
  if [ -z "$pids" ]; then
    echo "none: no checks found"
    return 1
  fi
  rc=0
  for exe in "$@"; do
    [ -x "$exe" ] || continue
    for look in $looks; do
      pids=${pids# }
      pid=${pids%% *}
      pids=${pids#"$pid"}
      result=passed
      wait "$pid" || { result="FAILED (exit $?)"; rc=1; }
      echo "== $(basename "$exe"), $look: $result"
      cat "$logdir/$(basename "$exe")-$look.log"
      rm -f "$logdir/$(basename "$exe")-$look.log"
    done
  done
  return $rc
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
