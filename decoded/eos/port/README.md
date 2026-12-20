# EOS modern C++ port

P9 is a clean-sheet C++17 reimplementation of Earth Orbit Stations. Its staged
directories are:

* `data/generated/`: deterministic embedded game data and its manifest.
* `model/` and `state/`: value types, the game state, RNG and persistence.
* `game/`: domain rules and the `Game`/`Controller` application flow.
* `ports/`: host-independent input, presentation, audio, clock and save ports,
  plus the Apple II compatibility adapter.
* `checks/`: focused data, vector, model, rule, flow and scene checks.

The build adds focused check targets for each stage and the
`eos-modern`/`eos-modern-run` application targets. The knowledge-base recordings
and generated C programs are differential oracles only; no generated C source
is copied into or translated as the modern implementation.

Startup displays the disk-derived hi-res EA splash for three seconds, then
the hi-res shuttle picture for sixteen seconds. A key skips the shuttle hold;
the following display question accepts C or B. The picture is static rather
than reproducing the original animation.

Run the closed P8/P9 input gate from the repository root:

```sh
python3 decoded/eos/port/checks/gate.py
```
