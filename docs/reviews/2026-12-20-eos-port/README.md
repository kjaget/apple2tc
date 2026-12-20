# P9/P10 port review: findings index (T8)

Generated from the seven `*.tsv` files in this directory (384 rows; the coverage, conformance, boundary, game, host, checks and inventory reviews). Coordinator-facing summary; the `.tsv` files are the source of truth.

## Baseline

```
PASS data
PASS vector
PASS model
PASS rules
PASS flow
PASS scene
PASS playthrough
PASS visual
PASS app-flow
PASS playable-rules
PASS gate
PASS embed
12 passed, 0 failed
distinct hashes (--frames=2000): 1
checkpoint blob: none (EOS_SAVE_DIR=/home/ubuntu/eos/p9p10-review-work/save empty after run)
```

- T11 merged: 131 runtime `assert(` converted to `EOS_REQUIRE` (the earlier count of 140 included 9 `static_assert`); Debug and Release run-checks: 12 passed, 0 failed.
- T0: `eos-startup-scene-check` and `eos-gameplay-scene-check` build but fail their own requirements (`startup_scene_check.cpp:99`, `gameplay_scene_check.cpp:41`), so they are not in `run-checks.sh`.

## Counts by file and severity

| file | wc -l | rows | critical | high | medium | low |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| boundary.tsv | 28 | 27 | 0 | 9 | 8 | 10 |
| checks.tsv | 31 | 30 | 2 | 9 | 13 | 6 |
| conformance.tsv | 36 | 35 | 1 | 14 | 14 | 6 |
| coverage.tsv | 19 | 18 | 0 | 11 | 5 | 2 |
| game.tsv | 32 | 31 | 0 | 4 | 12 | 15 |
| host.tsv | 26 | 25 | 0 | 5 | 11 | 9 |
| inventory.tsv | 219 | 218 | 0 | 0 | 0 | 218 |
| **total** | 384 | 384 | 3 | 52 | 63 | 266 |

`wc -l` counts include the header line of each file; rows = wc -l minus 1.

## Counts by fix_task

fix_task values are reviewers' guesses; the coordinator maps them to tasks after user review.

| fix_task | rows | critical + high |
| --- | ---: | ---: |
| T10 | 32 | 9 |
| T11 | 6 | 4 |
| T12 | 12 | 4 |
| T13 | 22 | 10 |
| T14 | 4 | 1 |
| T15 | 15 | 4 |
| T6 | 2 | 1 |
| T9 | 23 | 11 |
| new | 38 | 11 |
| none | 230 | 0 |
| **total** | 384 | 55 |

## Critical and high rows

| id | file:line | severity | finding | fix_task |
| --- | --- | --- | --- | --- |
| CHK-11 | decoded/eos/port/checks/eos_scene_check.cpp:66 | critical | Verdict tautological (eos-scene-check): checkSceneCases (lines 66-148) compares 20 hard-coded cases with themselves: it builds a SceneState from the case and asserts scene/slot count equal the same case's fields, and 'test.confidence && test.evidence' only tests non-null pointers; it never reads screens.tsv or any recording, so the 'observed' labels are unverified. | T13 |
| CHK-12 | decoded/eos/port/checks/eos_scene_check.cpp:324 | critical | Side effects sit inside assert() (newGame, saveGame, loadGame, restartGame, process, storage.write, engine_load_state): under NDEBUG (Release) they are not executed, so the eos-scene-check Release build tests nothing for save/load/restart and passes silently. | T9 |
| CNF-12 | decoded/eos/port/game/settlement/Settlement.hpp:164 | critical | Settlement::interest multiplies in uint64 then static_casts to uint32 and calls from_ticks_unchecked, truncating on overflow instead of returning a typed error; the spec forbids truncation. | T9 |
| BND-01 | decoded/eos/port/a2/A2HostInternal.hpp:65 | high | a2 includes game/Controller.hpp and ui/Application.hpp (lines 8,14) and A2HostState owns Controller and Application as a singleton, so any new host must copy the orchestration. | T15 |
| BND-02 | decoded/eos/port/engine/EosEngine.cpp:7 | high | engine/ reaches game and ui only through the a2 internal header (A2HostInternal.hpp) and calls A2HostState::instance().controller()/application() directly in engine_save_state and engine_load_state. | T15 |
| BND-03 | decoded/eos/port/a2/A2Host.cpp:115 | high | Command dispatch (GameUiCommand to Controller), Old-Game load and sound choice live in a2 handleApplication, so a new host would re-implement UI orchestration. | T15 |
| BND-04 | decoded/eos/port/a2/A2Host.cpp:111 | high | Controller results are discarded: process() return values are cast to void so a rejected command never reaches Application::commandRejected. | T15 |
| BND-06 | decoded/eos/port/ports/SaveStorage.hpp:46 | high | FileSaveStorage (standard library only) is declared in ports/ but implemented in a2/A2HostSave.cpp, so a host that does not link a2 cannot use it. | T10 |
| BND-08 | decoded/eos/port/a2/A2HostRenderer.cpp:39 | high | The renderer ignores its argument state and reads A2HostState::instance() (scene, text and hi-res pages), so it cannot be used as a stand-alone Presenter. | T13 |
| BND-09 | decoded/eos/port/a2/A2HostRenderer.cpp:59 | high | presentStartup switches on ui::ScreenId (kBoot, kOpening, kDisplayMode) and the screen-to-scene mapping sceneFor() also lives in a2, so a2 depends on ui view-model enums. | T10 |
| BND-10 | decoded/eos/port/ports/Presenter.hpp:8 | high | Presenter::present takes SceneCommand, an unrelated scene model, so Application.view() (ScreenView) never reaches a host; hosts must translate ScreenId themselves. | T10 |
| BND-11 | decoded/eos/port/ui/ViewModel.hpp:13 | high | ScreenId, DisplayMode, MenuItem and ScreenView live in ui/, so ports cannot name them and a2 must include ui headers to present anything. | T10 |
| CHK-01 | decoded/eos/port/checks/eos_probe_adapter.cpp:52 | high | Verdict tautological (eos-vector-check) for the port: it includes no game/ or state/ code and only compares vectors/core.tsv with captures produced by a rule re-implementation inside the check itself (and written by its own --write mode). | T13 |
| CHK-02 | decoded/eos/port/checks/eos_rules_check.cpp:428 | high | Verdict weak (eos-rules-check): only 17 vectors, 3 'observed' (the rest 'inferred'); one finance row, one settlement row, no RNG-consuming routine, no shuttle/research/trade/charge vectors. | T13 |
| CHK-03 | decoded/eos/port/checks/eos_rules_check.cpp:106 | high | check_finance_row ignores the row's operation and amounts: it always applies kDeposit with fixed 100 and 500 and compares only the balances, so a wrong withdraw/loan implementation or a wrong deposit of any other amount cannot fail it. | T13 |
| CHK-09 | decoded/eos/port/checks/data_parity.cpp:212 | high | Verdict tautological (eos-data-check) for embedded assets: round_trip_asset(EmbeddedAsset) copies the array and compares the copy with the original, and the state round trip compares generated structs with generated source_bytes; it never reads the disk images, manifest.tsv or the source hashes. | T14 |
| CHK-13 | decoded/eos/port/checks/eos_scene_check.cpp:- | high | The 140 assert( matches in checks are 131 runtime assert() calls (63 scene, 30 app_flow, 19 startup_scene, 14 gameplay_scene, 5 visual_state) plus 9 static_assert (8 in eos_model_check.cpp, 1 in app_flow_check.cpp); the 131 vanish under NDEBUG in Release, and eos-scene-check prints no final message so a Release run is indistinguishable from success. | T11 |
| CHK-16 | decoded/eos/port/checks/CMakeLists.txt:- | high | Four check sources are never built or run: app_flow_check.cpp, startup_scene_check.cpp, gameplay_scene_check.cpp and playable_rules_check.cpp (65 asserts and the only checks of the 228-step opening, the 12 gameplay routes and the playable rules). | T12 |
| CHK-17 | decoded/eos/port/checks/playthrough_check.cpp:157 | high | Verdict weak (eos-playthrough-check): it drives StartupPresenter and GamePresenter directly, not the shipped Application/A2Host; it reports gameplay coverage 12/42 routes/screens and its startup steps use runOpening(ImmediateClock), so Application's timing, input mapping and rendering are not covered by it. | T13 |
| CHK-21 | decoded/eos/port/checks/state_trace.cpp:72 | high | verify_checkpoint_exclusions tests the check's own canonical_checkpoint_hash helper (vector_codec.cpp), not the port's State save/serialization, so 'canonical checkpoint exclusions ok' says nothing about the port. | T13 |
| CHK-24 | decoded/eos/port/checks/gate.py:10 | high | No check runs from tests/run-tests.sh or ctest: the project has no enable_testing/add_test for the EOS targets, and gate.py (the P8 baseline gate) is only mentioned in the README, so a failing check never fails the repository's test run. | T11 |
| CNF-01 | decoded/eos/port/ports/Scene.hpp:72 | high | Scene commands are ShowScene/SetSlots/Select/MoveSelection/ClearSelection/Back/Refresh over a slot grid; none of the specified typed Clear/Rect/Text/Number/Shape/Tone/Tune/Screen draw commands exist (Tone/Tune live in Audio.hpp as SoundEvent). | T13 |
| CNF-02 | decoded/eos/port/ports/Scene.hpp:14 | high | Five overlapping screen enums exist (ports::Scene, ui::ScreenId, ui::StartupStage, ui::GameplayScreen, game::Phase) and A2Host maps between them with sceneFor, so there is no single screen identity. | T13 |
| CNF-03 | decoded/eos/port/game/Game.hpp:119 | high | Game has per-command methods (chooseTitle, chooseMission, chooseColor, configurePlayer, startNewGame, acceptAction, nextQuarter) and no execute(Command) or advance(ClockEvent); dispatch lives in Controller::process. | T10 |
| CNF-05 | decoded/eos/port/game/Controller.hpp:21 | high | Controller::process takes a settle bool and returns bool, and exposes game() mutable so callers can bypass it; Game is not the sole gate for mutable GameState and rejections carry no typed reason. | T10 |
| CNF-06 | decoded/eos/port/game/Game.hpp:119 | high | Game methods return bool; the spec asks for a typed result or rejection. | T10 |
| CNF-07 | decoded/eos/port/model/Random.hpp:8 | high | Random is a concrete class that wraps Rng::step, not an injected algorithm-facing interface; Rng is a static-function class that owns no state. | T9 |
| CNF-08 | decoded/eos/port/game/Turn.cpp:64 | high | The settlement/turn RNG (StateRng) hashes the 5 state bytes with FNV plus xorshift and never calls Rng::step, so the 6502-derived Rng algorithm is not what gameplay draws from; Setup.cpp seeds with a third xorshift. | T9 |
| CNF-11 | decoded/eos/port/model/Megacredits.hpp:25 | high | Megacredits::from_ticks_unchecked is public and unchecked, so any caller can build a value without validation. | T9 |
| CNF-22 | decoded/eos/port/a2/A2Host.cpp:26 | high | Sound parameters Tone{128,1,176} and Tune{73,76} are literals in the adapter, with no KB or generated source. | T13 |
| CNF-23 | decoded/eos/port/ui/Application.cpp:91 | high | Startup routes (route ids, labels, screens, mission counts) are hand-coded literals, not read from kb/ui-routes.tsv or a generated file. | T12 |
| CNF-26 | decoded/eos/port/a2/A2Host.cpp:115 | high | The shipped host (A2Host) drives ui::Application only; StartupPresenter and GamePresenter are linked solely into check executables, so in-game screens are not reachable in the product. | T12 |
| CNF-28 | decoded/eos/port/ui/ViewModel.hpp:42 | high | RejectedCommand has a reason enum and a route string only, and A2Host's handleApplication never displays it (no reference to RejectedCommand in a2/); the spec requires an enum and a message that is displayed. | T12 |
| CNF-31 | decoded/eos/port/checks/CMakeLists.txt:1 | high | app_flow_check, playable_rules_check, startup_scene_check and gameplay_scene_check sources exist but no target or test is registered for them; checks/run-checks.sh and checks/Require.hpp do not exist. | T11 |
| CNF-33 | decoded/eos/port/a2/A2HostSave.cpp:13 | high | Two save headers exist: the EOSS file wrapper (u32 version 1 + u32 length) and the EOSP blob (u16 major 1, u16 minor 1) with separate versions; the spec describes a single EOSP blob. | T11 |
| COV-01 | decoded/eos/port/ui/Application.hpp:1 | high | Shipped eos-modern runs only ui::Application (startup/menu); GamePresenter and StartupPresenter are compiled but never reached from the host, so no in-game screen, action, save or Next Quarter UI exists in the binary. | new |
| COV-02 | decoded/eos/port/a2/A2HostRenderer.cpp:74 | high | Renderer draws only the boot picture, the title picture, the display question and a centred title line; every other scene is a blank text page with one title. | new |
| COV-03 | decoded/eos/port/a2/A2Host.cpp:186 | high | Save Game is not reachable from the shipped UI: saveGame()/restartGame() are called only by eos_scene_check, so manual save and restart cannot be done in the game. | new |
| COV-04 | decoded/eos/port/ui/StartupPresenter.cpp:1 | high | The opening is a static hi-res picture held 16 s instead of the observed 228-step animation, so criterion (j) opening animation is not met. | new |
| COV-05 | decoded/eos/port/game/Turn.cpp:83 | high | Computer players are a coin flip between placing module 0 at column 0 and loading mission 0 module 0, using opponents/Opponents.hpp:47 choose_action(0,rng); this is not the original AI behaviour (kb manual-rules HT9: computer builds modules and spends cash). | new |
| COV-06 | decoded/eos/port/game/settlement/Settlement.hpp:131 | high | Most settlement steps are marker-only: stationBonuses, colonySupply, missionPoints, chargeRanking, usePercent, income, researchRolls, upkeep, priceRises do nothing, and technologies/technologyLevels/sponsors only burn RNG draws. | new |
| COV-07 | decoded/eos/port/game/Turn.cpp:51 | high | The game RNG is an FNV/xorshift hash (StateRng) over the state bytes, not EOS's RNG; model::Rng (EOS algorithm) exists but is not used by Game, so RNG restore and sequence parity with the original is not met. | new |
| COV-10 | decoded/eos/port/ui/GamePresenter.cpp:569 | high | routeCount() returns hard-coded {42 screens, 12 routes}; the playthrough check prints it but never compares with kb/ui-routes.tsv (274 records, 127 implemented), so criterion (m) is untested. | new |
| COV-11 | decoded/eos/port/ui/Application.cpp:453 | high | Old Game selection and mission 7 (route-5C-8-0, Make M-Disk) are rejected or blocked in the app; 147 ui-routes are blocked and placement outcome for all grid squares is unimplemented. | new |
| COV-14 | decoded/eos/port/checks/CMakeLists.txt:1 | high | No run-checks.sh, no idempotence check and no registration with tests/run-tests.sh or ctest: the focused EOS checks and gate.py run only by hand, so criteria (i) and (r) cannot be shown by the repository suite. | T6 |
| COV-15 | decoded/eos/kb/notes/playability.md:30 | high | P10 manual/GUI criteria (j), (q) are unmet: the only GUI attempt saw an OPENING frame then black, and no human GUI session or manual route was recorded. | new |
| GAM-01 | decoded/eos/port/game/Turn.cpp:64 | high | StateRng::next is an FNV-hash plus xorshift generator that rewrites all 5 RNG state bytes, not model::Rng::step, so the settlement and AI draws do not follow the original generator sequence. | T9 |
| GAM-02 | decoded/eos/port/game/Setup.cpp:22 | high | seedRandom overwrites the constant initial RNG state 19 82 37 64 19 with an xorshift of request.rng_seed, although the RNG is a pure function of call count and needs no reseed. | T9 |
| GAM-04 | decoded/eos/port/game/Turn.cpp:539 | high | nextQuarter derives score and winners from tech and mission points read at raw pad_1a offsets 8 and 10, and no settlement step ever changes those fields, so best is the initial record value and winners stay 0 unless the record already has points. | new |
| GAM-29 | decoded/eos/port/game/Turn.cpp:64 | high | RF-06 (RNG): confirmed, the game layer has two private generators (Turn.cpp:64 StateRng and Setup.cpp:22 seedRandom) and never calls model::Random::draw or Rng::step. | T9 |
| HST-01 | decoded/eos/port/a2/A2HostInput.cpp:10 | high | originalApple2Key maps j/k/i/m (either case) to arrow keys before the character case, so those letters can never reach name entry. | T9 |
| HST-02 | decoded/eos/port/ui/Application.cpp:344 | high | Name editing appends any character with no length limit, no backspace and no printable filter, so names that validSetup rejects can be built. | T9 |
| HST-03 | decoded/eos/port/ui/Application.cpp:469 | high | Application::acceptMenuItem leaves name editing and shows player setup without learning whether ConfigurePlayer was accepted; the host discards the controller result, so a rejected name stalls setup silently. | T9 |
| HST-07 | decoded/eos/port/a2/A2Host.cpp:70 | high | The host default clock is the wall-clock NormalClock, so boot and opening holds depend on real time and headless replays never leave the boot screen. | T10 |
| HST-21 | decoded/eos/port/a2/A2HostRenderer.cpp:38 | high | presentScene clears both text pages and sets TEXT mode on every scene command and draws only the one-line title, so menus, mission names and player names are never visible after the opening. | T10 |

## Rows with fix_task new

These need a task this plan lacks.

| id | file:line | severity | finding |
| --- | --- | --- | --- |
| COV-01 | decoded/eos/port/ui/Application.hpp:1 | high | Shipped eos-modern runs only ui::Application (startup/menu); GamePresenter and StartupPresenter are compiled but never reached from the host, so no in-game screen, action, save or Next Quarter UI exists in the binary. |
| COV-02 | decoded/eos/port/a2/A2HostRenderer.cpp:74 | high | Renderer draws only the boot picture, the title picture, the display question and a centred title line; every other scene is a blank text page with one title. |
| COV-03 | decoded/eos/port/a2/A2Host.cpp:186 | high | Save Game is not reachable from the shipped UI: saveGame()/restartGame() are called only by eos_scene_check, so manual save and restart cannot be done in the game. |
| COV-04 | decoded/eos/port/ui/StartupPresenter.cpp:1 | high | The opening is a static hi-res picture held 16 s instead of the observed 228-step animation, so criterion (j) opening animation is not met. |
| COV-05 | decoded/eos/port/game/Turn.cpp:83 | high | Computer players are a coin flip between placing module 0 at column 0 and loading mission 0 module 0, using opponents/Opponents.hpp:47 choose_action(0,rng); this is not the original AI behaviour (kb manual-rules HT9: computer builds modules and spends cash). |
| COV-06 | decoded/eos/port/game/settlement/Settlement.hpp:131 | high | Most settlement steps are marker-only: stationBonuses, colonySupply, missionPoints, chargeRanking, usePercent, income, researchRolls, upkeep, priceRises do nothing, and technologies/technologyLevels/sponsors only burn RNG draws. |
| COV-07 | decoded/eos/port/game/Turn.cpp:51 | high | The game RNG is an FNV/xorshift hash (StateRng) over the state bytes, not EOS's RNG; model::Rng (EOS algorithm) exists but is not used by Game, so RNG restore and sequence parity with the original is not met. |
| COV-10 | decoded/eos/port/ui/GamePresenter.cpp:569 | high | routeCount() returns hard-coded {42 screens, 12 routes}; the playthrough check prints it but never compares with kb/ui-routes.tsv (274 records, 127 implemented), so criterion (m) is untested. |
| COV-11 | decoded/eos/port/ui/Application.cpp:453 | high | Old Game selection and mission 7 (route-5C-8-0, Make M-Disk) are rejected or blocked in the app; 147 ui-routes are blocked and placement outcome for all grid squares is unimplemented. |
| COV-15 | decoded/eos/kb/notes/playability.md:30 | high | P10 manual/GUI criteria (j), (q) are unmet: the only GUI attempt saw an OPENING frame then black, and no human GUI session or manual route was recorded. |
| GAM-04 | decoded/eos/port/game/Turn.cpp:539 | high | nextQuarter derives score and winners from tech and mission points read at raw pad_1a offsets 8 and 10, and no settlement step ever changes those fields, so best is the initial record value and winners stay 0 unless the record already has points. |
| COV-08 | decoded/eos/port/ui/GamePresenter.hpp:78 | medium | Action operands (amount, row, column, rotation, target) have no input screen; setActionContext/setAmount/setOption are called only from tests. |
| COV-09 | decoded/eos/port/game/Game.hpp:58 | medium | ChooseColor is implemented in Game/Controller but no presenter ever issues it, so player colours are never offered; they stay default amber unless a check sets them. |
| COV-12 | decoded/eos/port/game/Turn.cpp:14 | medium | State is manipulated through byte offsets into opaque pad_1a/flags_opaque arrays (kSavings=0, kLoans=4, kReady=174...) with read16/read32 helpers, i.e. an offset API rather than domain fields, against criterion (e). |
| COV-13 | decoded/eos/port/checks/playthrough_check.cpp:1 | medium | The playthrough check drives StartupPresenter/GamePresenter with ImmediateClock, which the shipped eos-modern does not use; the real path (A2Host + Application) is covered only by eos_scene_check and has no gameplay coverage, so passing it does not show the binary plays. |
| COV-16 | decoded/eos/port/checks/vectors/core.tsv:1 | medium | Rule vectors are deterministic semantic replays (confidence inferred, scenes '-'); no operation-level original replay, so (d) is only partly shown; the 8 recordings and 12 routes are matched at scene-signature level by eos_scene_check. |
| GAM-03 | decoded/eos/port/game/Turn.cpp:519 | medium | The computer player always calls choose_action(0, rng) and then places or loads module 0 at row 0 column 0 or mission 0, with failure silently ignored, so the AI is a coin flip and mostly a no-op. |
| GAM-05 | decoded/eos/port/game/Turn.cpp:552 | medium | state_.score is set to best as int32 of the highest total, and winners is cleared when best is 0, so the best == 0 guard hides find_winner returning all four players when the goals are 0. |
| GAM-08 | decoded/eos/port/game/Turn.cpp:92 | medium | planFor hard-codes module-id ranges for roles, cargo kinds and class groups (ids 0, 1, 2-6, 38, 9-26, 29-32, groups 10-26) that are hard-coded again in stationToState, so the construction rules exist in two places in Turn.cpp. |
| GAM-10 | decoded/eos/port/game/Setup.cpp:143 | medium | Player type bytes 1 (human) and 3 (computer) are literals written at pad_1a[12] in Game::startNewGame and checked at Setup.cpp:195, while Turn.cpp:24 names the same offset kType and Settlement.hpp:99 uses literal 2, so the encoding is spread over three files. |
| GAM-14 | decoded/eos/port/game/Turn.cpp:513 | medium | Game::nextQuarter copies the whole Game (state_ holds a 16 KiB source_opaque array plus gaps and vectors, over 20 KiB) per command, and acceptAction copies state_ at line 504 and validates the full state per accepted action. |
| GAM-26 | decoded/eos/port/state/State.hpp:44 | medium | RF-03 (state ownership): confirmed, GameState carries source_gap_1e00 (1024), source_gap_2800 (2560), source_tail_3c00 (1024) and source_opaque (16384) bytes, and every blob writes and reads all four. |
| GAM-28 | decoded/eos/port/game/settlement/Settlement.hpp:68 | medium | RF-05 (settlement placeholders): confirmed with a count: settleQuarter has 14 steps (15 runMarker hits including its definition), 9 are empty, 4 only draw and discard RNG values, and only accounts changes state. |
| GAM-30 | decoded/eos/port/model/RecordTypes.hpp:141 | medium | RF-07 (semantic fields): confirmed, the game layer addresses Player data by raw offsets into pad_1a (8, 10, 12, 14, 174, 236, 0), keeps value_18 for last-quarter cash, reads Mission pad_3a as the goals, and Id<> wrappers carry no meaning beyond the index. |
| HST-18 | decoded/eos/port/ui/StartupPresenter.cpp:1 | medium | StartupPresenter and GamePresenter are linked into eos-modern but only checks use them; the shipped path is Application, which duplicates routes, menu logic and input handling. |
| COV-18 | decoded/eos/kb/notes/port-gaps.md:1 | low | port-gaps.md lists only two vector gaps; deferred P9/P10 items (animation, AI, settlement bodies, RNG, operand input, colours, Save route, route-count check) have no gap entry. |
| GAM-09 | decoded/eos/port/game/Setup.cpp:12 | low | Player name length 18 is a literal that duplicates NameRecord<18> and the PlayerRecord name size. |
| GAM-16 | decoded/eos/port/game/Game.cpp:3 | low | Game.cpp contains only Game::Game() = default, which the header could declare defaulted in place. |
| GAM-17 | decoded/eos/port/game/Controller.cpp:17 | low | Controller::process(NextQuarter{}, true) runs nextQuarter twice, and process returns false after a command already changed the game if the ConfigurePlayer checkpoint save fails. |
| GAM-19 | decoded/eos/port/game/events/Events.hpp:39 | low | EventService and NewsQueue::append are never called in the port, SettlementState::news is cleared but never written back to GameState::news, and services/Rules.hpp validate_rule_inputs and Rng::counter have no callers outside checks. |
| GAM-20 | decoded/eos/port/game/settlement/Settlement.hpp:110 | low | Nine of the fourteen settlement steps are empty marker stubs and four more only draw RNG values and discard them, so settleQuarter changes only interest, the type byte, quarter and RNG state. |
| GAM-21 | decoded/eos/port/model/Megacredits.hpp:155 | low | Megacredits::divide_rate has an empty if block (product % numerator != 0) whose only content is a comment. |
| GAM-22 | decoded/eos/port/game/Turn.cpp:476 | low | runSettlement decrements probe quarters_left but never removes or resolves a probe that reaches 0, and drops any vehicle with launch quarter below the new quarter without delivering its cargo. |
| GAM-24 | decoded/eos/port/game/Turn.cpp:21 | low | RF-01 (integer literals in game code, grep pattern of T7): game/**/*.cpp and *.hpp have 133 lines with a literal of 2+ digits or hex, 80 of them in Turn.cpp, including the raw pad_1a offsets 174, 236, 14, 12, 10, 8 and the bounds 40, 144, 0x140, 0x20, 0xb0. |
| GAM-25 | decoded/eos/port/data/generated/records.hpp:10 | low | RF-02 (readable strings): confirmed, names and text stay byte arrays in the generated records and in the model, with decode_name only wrapping the bytes. |
| GAM-27 | decoded/eos/port/game/Turn.cpp:142 | low | RF-04 (from_ticks_unchecked(0)): confirmed 26 uses in 7 files, 16 in game/ (Turn.cpp 2 at :142 and :150, Activities.hpp 1, Construction.hpp 4, Finance.cpp 1, Finance.hpp 7, Settlement.hpp 1) and 10 in model/RecordTypes.hpp. |
| GAM-31 | decoded/eos/port/game/settlement/Settlement.hpp:68 | low | RF-08 (function bodies over 3 lines in headers): 29 non-template bodies in game/, model/ and state/ headers, 9 in Megacredits.hpp, 8 each in Activities.hpp and Settlement.hpp, 2 in Scoring.hpp, 1 each in Events.hpp and Opponents.hpp. |
| HST-19 | decoded/eos/port/ui/StartupPresenter.cpp:135 | low | StartupPresenter::runOpening sleeps through Clock::pause and is unused in production. |

## RF areas

RF task mapping is from the coordinator's fix-task list (T9-T20). Open rows count `status` `open`, across all files.

| RF | open rows | fix task |
| --- | ---: | --- |
| RF-01 | 134 | T14 |
| RF-02 | 1 | T17 |
| RF-03 | 1 | T19 |
| RF-04 | 27 | T14 |
| RF-05 | 1 | T16 |
| RF-06 | 1 | T9 |
| RF-07 | 1 | T18 |
| RF-08 | 34 | T20 |

