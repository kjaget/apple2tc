# GameState ownership and save format (RF-03, review T19)

Classes: `mutable` (saved), `definition` (resolved from `kGameStates[play.mission]`
in `data/generated/records.hpp`, never saved), `provenance` (copy of source bytes,
no reader), `obsolete` (removed). Confidence is `inferred` (read from the code)
unless marked `observed`.

| Member (`state/State.hpp`) | Class | Readers and writers (evidence) |
| --- | --- | --- |
| `mission` | definition | read `game/Turn.cpp:508-510` (goal_a, goal_b, quarter_limit); never written outside `game_state_from_record` (grep of `.mission`, `state_.mission`) |
| `planets` | definition | read `game/Turn.cpp:319` (size only); no writer |
| `module_definitions` | definition | read `game/Turn.cpp:43,78,213,350`, `checks/playable_rules_check.cpp:99`; no writer |
| `technologies` (id, name, value_*, const_64, level_number, ids) | definition | read `game/Turn.cpp:216-219` |
| `technologies[].level_letter_opaque`, `pad_34` | mutable | written by trade technology `game/Turn.cpp:279-280` |
| `vehicle_definitions` | definition | read `game/Setup.cpp:51`, `game/Turn.cpp:174-178`; no writer |
| `players[].name, cash, last_quarter_cash, pad_1a, flags_opaque, charges_1` | mutable | `game/Setup.cpp:146-152`, `game/Turn.cpp:239,374,384,407-430`, settlement `game/settlement/Settlement.hpp:173-174` |
| `players[].id, pad_1cc, charges_2` | definition | no writer (grep `pad_1cc`, `charges_2`) |
| `source_gap_1e00`, `source_gap_2800`, `source_tail_3c00`, `source_opaque` | provenance, removed from `GameState` | only `state/State.cpp` (copy) and `state/serialization.cpp` (stream) used them (grep) |
| `stations`, `vehicles`, `probes`, `accounts`, `market_values`, `progress`, `events`, `news` | mutable | `game/Setup.cpp`, `game/Turn.cpp`, `game/settlement/Settlement.hpp` |
| `score`, `quarter`, `random` | mutable | `game/Turn.cpp:515-520`, `game/Setup.cpp` (seedRandom), settlement |
| `play` (version, mission, seed, kinds, colors, ended, winners) | mutable | `game/Setup.cpp:139-153,213-216`, `game/Turn.cpp:513-520` |

`players[].id`, planet, module, technology and vehicle ids equal the table index
(`validate` checks it), so they are definitions too.

## Save format, version 2.0

The stream is: `play` first, then technology levels (`level_letter_opaque`,
`pad_34`), players (name, cash, last_quarter_cash, pad_1a, flags_opaque,
charges_1), then stations, vehicles, probes, accounts, market values, progress,
events, news, score, quarter, random state. `load` reads `play`, rejects
`play.mission >= 8` (kInvalidEncoding), starts from
`game_state_from_record(play.mission)` and overlays the saved fields. It decodes
into a local state, so any error leaves the caller's state unchanged.

Version 1 blobs (major 1) fail with `kIncompatibleMajorVersion` before any decode
(the user approved dropping them). `validate` now bounds `play.mission` for every
`play.version`, because the mission selects the definitions.

Blob size (`game_state_from_record(0)`, no stations): 38853 bytes (v1) to 2996
bytes (v2), observed with a scratch program linking `state/*.cpp` and `model/*.cpp`.
