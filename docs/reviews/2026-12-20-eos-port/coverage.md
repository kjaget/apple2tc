# P9/P10 acceptance audit (T1)

Evidence paths are relative to `decoded/eos/port` unless prefixed `kb/`. Confidence: observed (run) or inferred (read).
Debug build of `eos-modern-run`, `eos-playthrough-check`, `eos-scene-check` succeeded; `eos-playthrough-check` printed
`playthrough passed: 2 display modes, 2 missions, 4 players, 8 action flows, save/restart and mission end; 19 startup routes, 12/42 gameplay routes/screens`.

## Verdicts

| crit | verdict | evidence | findings |
| --- | --- | --- | --- |
| (a) add_a2_program, a2host/a2io, no engine6502 | met | CMakeLists.txt:3,24-27 `add_a2_program(eos-modern ...)`, `target_link_libraries(... a2host a2io)`; `ldd eos-modern-run` shows no engine library (observed) | - |
| (b) all runtime data generated, no .dsk | met | data/generated/{assets,records,startup_assets}.hpp, manifest.tsv 27 rows; .dsk read only by data/embed_data.py:14-16 at generation time (inferred) | - |
| (c) counts, round trips, manifest, second generation unchanged | partly | eos-data-check, manifest.tsv with round_trip_bytes exist; no idempotence check and no run script (no checks/run-checks.sh) | COV-14 |
| (d) vectors, 8 recordings, 12 forced routes | partly | checks/eos_scene_check.cpp:67-135 (8 recordings), gate.py:34 (12 routes); vectors core.tsv 17 rows are inferred semantic replays (kb/notes/port-gaps.md) | COV-16 |
| (e) integer widths, Megacredits, no `_imm`/register API | partly | model/Megacredits.hpp, no `_imm`/register/6502 address grep hits; but game/Turn.cpp:14-49 uses byte offsets into `pad_1a` (kSavings=0, kReady=174) | COV-12 |
| (f) no protection/boot/RWTS/overlay/disk code | met | grep of rwts, copy protect, overlay, disk swap in port code: only `boot` as the start screen name (observed) | - |
| (g) Game owns GameState; layer rules; ports | met | game/Game.hpp:143 `state_`; grep of apple2tc/a2/engine includes in game, model, state, ui, ports, services: none; ports/{Audio,Clock,Input,Presenter,SaveStorage,Scene}.hpp (observed) | - |
| (h) removing UI waits leaves state sequence unchanged | partly | ImmediateClock vs NormalClock compared in checks/eos_scene_check.cpp:154 and startup_scene_check.cpp:62; Application timing is presentation-only (ui/Application.hpp comment); no full-game state-sequence comparison | COV-13 |
| (i) every focused target and repository suite pass | not met | no checks/run-checks.sh, no add_test, no EOS entry in tests/run-tests.sh (grep) | COV-14 |
| (j) cold GUI launch: splash, opening animation, B/C | not met | opening is a static picture (README.md); presentation.md:124 says 228 steps; only GUI attempt saw OPENING then black (kb/notes/playability.md) | COV-04, COV-15 |
| (k) B and C reach same setup | partly | playthrough.tsv display-b/display-c rows reach TitleMenu; only the title menu is shown, since colour changes no state; no render difference by mode | COV-02 |
| (l) seven missions, four slots, valid names, validated state | partly | game/Setup.cpp validSetup (name 1-18 printable), startNewGame validates; playthrough runs 2 missions only; mission 7 / Make M-Disk blocked (Application.cpp:460) | COV-11 |
| (m) every ui-routes.tsv route opens a screen or emits a command | not met | kb ui-routes 274 records, 127 implemented, 147 blocked; GamePresenter::routeCount hard-codes {42,12} and is never compared (ui/GamePresenter.cpp:569) | COV-10, COV-11, COV-01 |
| (n) every P9 action kind mutates through its service, atomic rejection | partly | game/Turn.cpp applyAction handles all 10 LegalActionKind; acceptAction copies state, validates, then commits (Turn.cpp:acceptAction); operands have no input path in UI | COV-08 |
| (o) Next Quarter runs computer actions and settlement, news/summary, Players/Main or end | partly | Game::nextQuarter runs both; AI is a coin flip, settlement steps are markers; no news/summary screen in the renderer | COV-05, COV-06, COV-02 |
| (p) save, Old Game, restart, load restore phase, mission, players, RNG, state | partly | Game::checkpoint/restore, eos-model-check; saveGame/restartGame are check-only, the app has no Save route; RNG is not EOS's | COV-03, COV-07 |
| (q) scripted and manual routes recorded | not met | scripted: playthrough.tsv (32 rows) + 8 .pkeys flows drive presenters not the shipped app; manual: GUI attempt failed (playability.md) | COV-13, COV-15 |
| (r) all checks, gate.py, idempotence, suite pass | not met | gate.py exists, no idempotence check and no suite hookup | COV-14 |

Counts: met 4 ((a),(b),(f),(g)); partly 9 ((c),(d),(e),(h),(k),(l),(n),(o),(p)); not met 5 ((i),(j),(m),(q),(r)).

## Facts confirmed

| fact | result | evidence |
| --- | --- | --- |
| eos-modern uses only Application | confirmed | a2/A2Host.cpp, a2/A2HostInternal.hpp hold `ui::Application`; no GamePresenter in a2/ or engine/ (COV-01) |
| renderer draws 3 startup screens + title line | confirmed | a2/A2HostRenderer.cpp:30-94 (COV-02) |
| PlayerTurn offers only Next Quarter | confirmed | ui/Application.cpp:486-488 (`kPlayerTurn && item == 0`) |
| playthrough check drives presenters | confirmed | checks/playthrough_check.cpp:213-220 (COV-13) |
| opening static, not 228 steps | confirmed | README.md; kb/notes/presentation.md:124 (COV-04) |
| AI is a coin flip, module 0 | confirmed | game/opponents/Opponents.hpp:47; game/Turn.cpp nextQuarter (COV-05) |
| settlement steps are markers | confirmed | game/settlement/Settlement.hpp (COV-06) |
| RNG is not EOS's | confirmed | game/Turn.cpp:51-72 vs model/Rng.cpp (COV-07) |
| action operands have no input screen | confirmed | setAmount/setActionContext only in checks (COV-08) |
| ChooseColor never offered | confirmed | no ui/a2 use (COV-09) |
| `eos-modern-run --headless --frames=20000 --hash-frames=F` 0.3 s | not re-run | the coordinator measured it; this audit did not repeat it |

## Deferred without a gap entry (kb/notes/port-gaps.md, playability.md)

Opening animation (only in README); computer-player AI; ten of fourteen settlement steps; EOS RNG; operand input screens; colour choice; Save route in UI; GUI wiring of GamePresenter; renderer for gameplay screens; ui-routes completeness check; idempotence check and run-checks.sh; mission 7 and Old Game in the app (route-5B-7-1, route-5C-8-0 are in ui-routes but not named in gaps). Logged as COV-18.
