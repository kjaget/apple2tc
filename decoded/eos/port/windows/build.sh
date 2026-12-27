#!/bin/sh
# Builds the port with Visual Studio 2022, started from WSL.
# Usage: windows/build.sh [target ...]     (no target: owi, owi-net-bot, owi-relay and all checks)
#        windows/build.sh -h | --help      (prints this text)
# Copies the port and the SDL3 sources to %USERPROFILE%\eos-win\ (EOS_WIN_DIR
# overrides) and builds Release x64 there. EOS_SDL3_SRC names the SDL3 sources;
# else those of a Linux build of the port (build*/_deps/sdl3-src) are taken, and
# without them CMake fetches SDL3 itself. EOS_PACKAGE_DIR names a folder for the
# release zip (packaging/release.cmake); owi must be among the targets, and
# the default folder is then eos-win-release.
set -eu

# Options are looked at before anything is measured or copied.
for arg in "$@"; do
  case $arg in
    -h | --help)
      sed -n '2,/^set /s/^# \{0,1\}//p' "$0"
      exit 0
      ;;
    -*)
      echo "build.sh: unknown option $arg (--help prints the usage)" >&2
      exit 2
      ;;
  esac
done

port=$(cd "$(dirname "$0")/.." && pwd)

free=$(powershell.exe -NoProfile -Command \
  '[math]::Floor((Get-CimInstance Win32_OperatingSystem).FreePhysicalMemory / 1MB)' | tr -d '\r')
echo "host free RAM: $free GB"
if [ "$free" -lt 20 ]; then
  echo "build.sh: less than 20 GB free on the host, not building" >&2
  exit 1
fi

win=${EOS_WIN_DIR:-}
if [ -z "$win" ]; then
  profile=$(cd /mnt/c && cmd.exe /c 'echo %USERPROFILE%' | tr -d '\r')
  win=$profile\\eos-win${EOS_PACKAGE_DIR:+-release}
fi
case $win in
  ?:*) win=$(wslpath -u "$win") ;;
esac
mkdir -p "$win/port"
win=$(cd "$win" && pwd)

cmake=$(command -v cmake.exe || echo "/mnt/c/Program Files/CMake/bin/cmake.exe")

# A file that differs gets the time of the copy, not its own: else a file from another branch that is
# older than the last build would not be compiled again. A file that is the same stays untouched.
rsync -a --no-times --checksum --delete --exclude='/build*/' --exclude=/balance/build/ \
  --exclude=/art/ "$port/" "$win/port/"

sdl=${EOS_SDL3_SRC:-}
if [ -z "$sdl" ]; then
  for dir in "$port"/build*/_deps/sdl3-src; do
    if [ -f "$dir/CMakeLists.txt" ]; then
      sdl=$dir
      break
    fi
  done
fi

if [ $# -eq 0 ]; then
  set -- owi owi-net-bot owi-relay owi-data-check owi-model-check owi-rules-check owi-flow-check \
    owi-playable-rules-check owi-settle-replay
  for src in "$port"/checks/q_*.cpp "$port"/checks/ui_*.cpp "$port"/checks/n_*.cpp; do
    name=${src##*/}
    set -- "$@" "owi-${name%.cpp}"
  done
fi

# Windows programs cannot use a WSL current directory.
cd "$win"

if [ -n "$sdl" ]; then
  rsync -a --delete "$sdl/" "$win/sdl3-src/"
  "$cmake" -S "$(wslpath -w "$win/port")" -B "$(wslpath -w "$win")\\build" \
    -G "Visual Studio 17 2022" -A x64 \
    "-DFETCHCONTENT_SOURCE_DIR_SDL3:PATH=$(wslpath -w "$win/sdl3-src")"
else
  echo "no SDL3 sources found: CMake fetches them"
  "$cmake" -S "$(wslpath -w "$win/port")" -B "$(wslpath -w "$win")\\build" \
    -G "Visual Studio 17 2022" -A x64
fi

start=$(date +%s)
"$cmake" --build "$(wslpath -w "$win")\\build" --config Release --target "$@" \
  -- /m:6 /p:CL_MPCount=1
echo "build time: $(($(date +%s) - start)) s"
printf 'program: %s\\build\\Release\\owi.exe\n' "$(wslpath -w "$win")"

# EOS_PACKAGE_DIR: put the release zip of owi there.
if [ -n "${EOS_PACKAGE_DIR:-}" ]; then
  cpack=$(dirname "$(command -v "$cmake")")/cpack.exe
  rm -rf "$win/package"
  "$cpack" --config "$(wslpath -w "$win")\\build\\CPackConfig.cmake" -C Release \
    -B "$(wslpath -w "$win")\\package"
  mkdir -p "$EOS_PACKAGE_DIR"
  cp "$win"/package/*.zip "$EOS_PACKAGE_DIR/"
fi
