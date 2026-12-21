# EOS modern C++ port

A clean-sheet C++17 reimplementation of Earth Orbit Stations. It builds on its
own: no file under this directory uses a path outside it, and it includes no
apple2tc header or library. Knowledge-base references in evidence comments
(`decoded/eos/kb/...`) are plain text.

## Build

The port needs CMake 3.20 or newer, Ninja, a C++17 compiler and, on Linux, the
packages `libx11-dev libxi-dev libxcursor-dev libxtst-dev libasound2-dev
mesa-common-dev libglvnd-dev`.

SDL3 is taken from the system when version 3.4 or newer is installed. Otherwise
CMake fetches SDL 3.4.22 (`release-3.4.22`, SHA256-pinned) and builds it static.
Dear ImGui is vendored under `external/imgui/`. `EOS_BUILD_APP` (default ON)
turns the SDL3 application on or off.

From this directory (or pass `-S` with its path):

```sh
cmake -G Ninja -S . -B build -DCMAKE_BUILD_TYPE=Debug
ninja -j6 -C build $(ninja -C build -t targets all | grep -E '^eos[-_][A-Za-z0-9_-]+: phony' | cut -d: -f1) eos-modern
```

Build explicit targets, as above. A bare `ninja` builds everything at once,
which is slow and can exhaust memory on a small machine. The application is
`build/eos-modern`. Its first build compiles SDL3 (about 470 steps).

The application asks for vsync and also caps its own frame rate at the
display's refresh rate, because vsync is unavailable under WSL2/WSLg (Mesa's
d3d12 driver), where an uncapped loop ran at ~500 frames/s and ended in a GPU
timeout. Set `EOS_FRAME_STATS=1` to print the frame rate and draw size once a
second.

## Directories

* `CMakeLists.txt`: the `eos_port` project; the `eos-port-core`, `eos-frontend`,
  `eos-imgui`, `eos-imgui-backends` and `eos-modern` targets; `checks/` is added
  as a subdirectory.
* `external/imgui/`: Dear ImGui sources and SDL3/OpenGL3 backends, unmodified.
* `model/`: value types (`Megacredits`, `Rng`, `PlayerType`, record types).
* `state/`: the game state (`State`) and its save format (`serialization.cpp`).
* `game/`: the rules. `game/queries/` holds the read-only queries the frontend
  calls; `Controller` applies `Command`s. Rule modules: `activities`,
  `construction`, `events`, `finance`, `opponents`, `scoring`, `settlement`.
* `services/`: `Rules.hpp`, the rule services used by `game/`.
* `app/`: `GameSession` owns the `game::Controller`, applies intents, and
  provides `save()` (bytes) and `load(blob)`. It does no file I/O.
* `frontend/`: `UiState`, `Intents`, `Format` (no ImGui).
  `frontend/imgui/` holds the headless harness, the widgets and
  `eos_imconfig.h`. `frontend/screens/` holds one `<Name>.{hpp,cpp}` per screen.
  `frontend/host/` holds `Main.cpp`, `FileDialogs.*` and `Frame.hpp`, the only
  SDL users.
* `data/generated/`: deterministic embedded game data (`texts.hpp`,
  `records.hpp`, `assets.hpp`, `startup_assets.hpp`) and `manifest.tsv`,
  checked in. `data/StartupAssets.hpp` wraps `generated/startup_assets.hpp`.
* `checks/`: the check programs, `run-checks.sh`, the vectors and the flows.

## Layer rules

1. `model/`, `state/` and `game/` (with `game/queries/`) include no
   `frontend/`, `app/` or third-party (ImGui, SDL) header and do no file I/O.
2. `app/` includes no `frontend/` or ImGui header.
3. Only `frontend/` includes ImGui headers, and only `frontend/host/` includes
   SDL headers.
4. `frontend/` holds no game rule: every number it shows comes from a
   `game::queries` function, and every change goes through a `game::Command`.

The checks can be verified with these greps, run from this directory. Each
should print nothing (or, for the last one, only `checks/`):

```sh
grep -rnE '#include *[<"][^>"]*(frontend/|imgui|SDL)' model state game
grep -rnE '#include *[<"][^>"]*(frontend/|imgui)' app
grep -rnE '#include *[<"][^>"]*SDL' --exclude-dir=external . | grep -v 'frontend/host/'
grep -rlE '#include *[<"][^>"]*imgui' --exclude-dir=external --exclude-dir=frontend .
```

Rule 4 is a design rule that the greps cannot check. `checks/` is outside
rules 1-3: the `checks/ui_*.cpp` programs include `frontend/imgui/Headless.hpp`
and the frontend headers, because they drive the screens headless. The
fourth grep lists them.

## Saves

The `.eos` file is the save format: a blob starting with the magic `EOSP` and
the format version, major 5 (`state/serialization.cpp:14`). A blob of another
major version is rejected without changing the state. The file dialog adds the
`.eos` suffix when the name has none (`frontend/host/FileDialogs.cpp:30`).
The `EOS_SAVE_DIR` environment variable is no longer read; the save location is
whatever the file dialog chooses.

## Checks

`checks/run-checks.sh <build-dir> [name ...]` runs the named checks, or all
eight when no name is given, and prints `PASS`/`FAIL` per name and a
`N passed, M failed` line. Each check's output goes to
`<build-dir>/eos-check-logs/<name>.log`. The `build-dir` is the build folder
and the script finds the port from its own location, so it works inside
apple2tc and standalone.

| Name | Runs |
| --- | --- |
| `data` | `eos-data-check`: embedded data against `manifest.tsv` |
| `vector` | `eos-vector-check --check checks/vectors` |
| `model` | `eos-model-check` |
| `rules` | `eos-rules-check --vectors checks/vectors --filter ...` (core vectors) |
| `flow` | `eos-flow-check`: the `checks/flows` scripts |
| `playable-rules` | `eos-playable-rules-check` |
| `queries` | every `eos-q_*` program |
| `ui` | every `eos-ui_*` program |

Before this phase the port's checks also included a startup check, a
generated-data check (`embed`) and the input gate. They now live on the
knowledge-base side: see the next section.

## Generated data and the KB side

The port keeps only the generator's output. The generator, the embed check and
the input gate live in the knowledge base:

* `decoded/eos/kb/port-data/embed_data.py --image-dir DIR --output-dir DIR`
  writes `data/generated/`. The image directory defaults to
  `/home/ubuntu/eos/EOS_Crack`, which is outside the port; pass `--image-dir`
  to use another copy of the disk images.
* `decoded/eos/kb/port-data/check-embed.sh [image-dir [output-dir]]` reruns the
  generator and fails if any generated file changes.
* `python3 decoded/eos/kb/port-data/gate.py` runs the closed P8/P9 input gate.

A generator run twice changes no tracked file.

## Playtest

Manual checks for each screen are in `PLAYTEST.md`.
