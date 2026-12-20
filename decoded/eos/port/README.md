# EOS modern C++ port

P9 is a clean-sheet C++17 reimplementation of Earth Orbit Stations. Its staged
directories are:

* `data/generated/`: deterministic embedded game data and its manifest.
* `model/` and `state/`: value types, the game state, RNG and persistence.
* `game/` and `services/`: domain rules, `Game`/`Controller` and the rule
  services (`services/Rules.hpp`).
* `ports/`: host-independent input, presentation, audio, clock and save ports
  (`Presenter`, `Scene`, `View`, `FileSaveStorage`).
* `ui/`: the navigation model (`Application`, `GameplayMenus`, `ViewModel`);
  menu captions and screen titles come from `kb/ui-routes.tsv` and
  `kb/ui-titles.tsv` through `data/generated/`.
* `app/`: `Session` owns the controller and the application and connects them
  to a host's `HostPorts` (presenter, audio, save storage). It knows no host:
  time arrives through `tick()` and keys through `input()`.
* `a2/` and `engine/`: the Apple II host (`eos-modern` links `a2host`) and the
  6502 engine adapter. Only these two directories include `apple2tc/` headers.
* `checks/`: focused data, vector, model, rule, flow, scene, visual and
  playthrough checks, run by `checks/run-checks.sh`.

Layer rules: `model/`, `state/` and `game/` include no `ports/`, `ui/`, `app/`,
`a2/`, `engine/` or `apple2tc/` header; `ui/` and `app/` include no `a2/`,
`engine/` or `apple2tc/` header. Both rules held on the T21 base (grep count 0).
`checks/eos_scene_check.cpp` is outside these rules and still includes an
`apple2tc/` header (`checks/eos_scene_check.cpp:14`).

`eos-port-core` (a static library in `CMakeLists.txt`) holds everything except
the host; the apps and every check link it.

The build adds focused check targets for each stage and the
`eos-modern`/`eos-modern-run` application targets. The knowledge-base recordings
and generated C programs are differential oracles only; no generated C source
is copied into or translated as the modern implementation.

Run the checks (all 14 names, or the names given):

```sh
cmake -G Ninja -B cmake-build-debug -DCMAKE_BUILD_TYPE=Debug
ninja -j8 -C cmake-build-debug eos-modern eos-modern-run eos-data-check \
  eos-vector-check eos-model-check eos-rules-check eos-flow-check eos-scene-check \
  eos-playthrough-check eos-visual-state-check eos-app-flow-check \
  eos-playable-rules-check eos-gameplay-scene-check
decoded/eos/port/checks/run-checks.sh cmake-build-debug
```

`run-checks.sh` prints `PASS`/`FAIL` per name and `N passed, M failed`; logs go
to `<build>/eos-check-logs/`. The names are `data vector model rules flow scene
playthrough visual app-flow playable-rules gameplay-scene startup gate embed`.
`startup` runs `eos-modern-run --headless --frames=2000` and needs at least
three distinct hashes; `embed` reruns `data/embed_data.py` and must change no
generated file. On the T21 base both Debug and Release print `14 passed, 0 failed`
and `startup` shows 3 distinct hashes. `eos-startup-scene-check` is not built
or run by `run-checks.sh`; its source still aborts at `startup_scene_check.cpp:99`
(T0 report, not rebuilt in T21).

Saves go to `EOS_SAVE_DIR` when set (`ports/FileSaveStorage.cpp:35`). Save
format: major version 2; version-1 blobs are rejected without changing state
(T19).

Startup displays the disk-derived hi-res EA splash for three seconds, then
the hi-res shuttle picture for sixteen seconds. A key skips the shuttle hold;
the following display question accepts C or B. The picture is static rather
than reproducing the original animation.

Run the closed P8/P9 input gate from the repository root:

```sh
python3 decoded/eos/port/checks/gate.py
```
