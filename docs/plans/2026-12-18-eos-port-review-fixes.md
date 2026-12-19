# EOS port: ongoing code-review fixes

Status (2026-12-18): open. This is a living planning document for cleanup
found during review of the generated EOS C++ port. Add new findings here with
an owner or next action instead of fixing them ad hoc.

This plan does not replace the P10 playability work. It makes the P9/P10 code
easier to understand, reduces duplicated or misleading state, and prevents
unfinished rule implementations from appearing complete.

## Principles

1. Preserve original EOS behavior and provenance. A cleanup must not silently
   discard bytes that are still needed to reproduce behavior or explain a
   decompilation result.
2. Put semantic game facts in named constants or generated data. Implementation
   facts such as loop counts, ABI field widths and container capacities should
   remain near the implementation that owns them.
3. Keep immutable data immutable and share it by reference. Mutable
   `GameState` should contain only data that can change during a game plus the
   identifiers needed to reconnect immutable definitions.
4. Do not use a plausible magic number, name, string conversion or placeholder
   implementation when the underlying rule is still unknown. Preserve an
   explicit blocked gap with evidence.
5. Generated headers are products of the generator, not one-off edit targets.
   Representation changes must be made in `embed_data.py` and covered by
   generation and model checks.
6. Simplify initialization without weakening type safety. In particular, a
   zero-valued strong type may use its default constructor, but integer-to-money
   construction must remain explicit for nonzero amounts.

## Work items

### RF-01: inventory and centralize semantic game constants

**Problem**

Game-rule values are currently scattered through implementation files. Known
examples include:

* `kMinimum` (500 ticks) in `Finance.cpp::loan_limit_for()`.
* `kLicence` (2500 ticks) in
  `Construction.cpp::select_station()`.
* probe, cargo, mission and grid capacities in `Activities.hpp` and
  `Construction.hpp`.
* numeric bounds passed to settlement RNG calls and local interest rates in
  `Settlement.hpp`.
* other finance, construction, activity and settlement literals that have not
  yet been classified.

The same facts should not be represented once as generated table data and again
as unexplained literals in rule code.

**Planned change**

* Add a discoverable `decoded/eos/port/game/GameConstants.hpp`, or a small set
  of domain constant headers if one file becomes too broad.
* Define stable, unit-bearing names. Money constants should be
  `Megacredits`, counts should carry their owning concept, and rates should
  describe numerator and denominator or use a named rate type.
* Move values already present in generated records to record/table access where
  practical instead of duplicating them.
* Keep format widths, protocol versions, test-only bounds and local indexing
  dimensions local unless they represent an EOS game rule.
* Audit every numeric literal in the `decoded/eos/port/game/` layer. Classify
  it as a game constant, generated-data value, implementation value, zero
  initialization, or a still-unexplained rule. Record unexplained values rather
  than naming them by guess.

**Acceptance checks**

* The known `loan_limit_for()` and station-license literals have one named
  definition and are used everywhere relevant.
* A review search of the game layer reports no unexplained semantic literals.
* The data origin is documented for each moved value, including generated-data
  provenance or the KB evidence for hand-coded rules.
* Finance, construction, activity and settlement checks still pass.

### RF-02: emit readable text from `generated/records.hpp`

**Problem**

`MissionRecord`, `PlanetRecord`, `ModuleRecord`, `TechnologyRecord`,
`ShuttleRecord` and `PlayerRecord` contain text as arrays of byte literals.
This obscures names and text and makes review or debugging substantially
harder.

The source is not uniform: some fields have a length prefix, some are padded,
and some arrays combine control characters, multiple strings and opaque data.
Blindly emitting every field as a C string would change data.

**Planned change**

* Update `data/embed_data.py` to classify each textual field before emission.
* Use C++ string literals for data proven to have string semantics and a safe,
  fixed maximum length. Prefer `std::string_view` for generated, immutable
  text. Use an owning `std::string` only when the lifetime or API requires it.
* For length-prefixed names, keep an explicit representation that preserves
  the declared length, or emit a decoded view plus the verified raw bytes where
  both are required.
* Emit escaped characters and hex escapes only where necessary. Never rely on
  locale-dependent encodings or unescaped source control bytes.
* Keep mixed, padded, binary or still-opaque fields as byte arrays. A field must
  not become a string merely because some bytes happen to be printable.
* Add generator checks that regenerate `records.hpp` byte-for-byte from the
  same inputs and verify decoded string content against the preserved raw
  representation.

**Acceptance checks**

* A second `embed_data.py` run produces no diff.
* Generated names are readable in source while source-byte equality is still
  testable.
* No bytes are silently truncated at an embedded zero/control character.
* `eos-data-check` and model/state round-trip checks pass.

### RF-03: audit `GameState` ownership and large source blocks

**Problem**

`state::GameState` currently owns large arrays copied from generated records,
including source gaps, the tail region and a complete 16 KiB `source_bytes`
copy. It also includes immutable mission/module/technology/vehicle
definitions beside mutable gameplay collections. This increases checkpoint
size and blurs immutable data, mutable state and unresolved provenance.

**Planned change**

* Produce an ownership inventory for every `GameState` member:
  * mutable gameplay state that belongs in a checkpoint;
  * immutable generated definition reachable through an id or mission key;
  * debug/provenance data that should be stored separately;
  * obsolete data that can be removed after all readers are identified.
* Give each large generated byte region a stable declaration and origin
  comment, then refer to it from immutable generated data. Prefer a
  `std::array<std::uint8_t, N>` reference/view or a named record over unbounded
  raw pointers; use a raw pointer only at a required ABI boundary.
* Keep only semantic definitions needed by the current mission in state, or
  retain a mission/data identifier and resolve definitions from generated
  tables. Do not copy a 16 KiB source snapshot into every runtime state unless
  a demonstrated behavior requires it.
* Split save format compatibility from raw layout compatibility. A checkpoint
  should serialize required mutable values and schema/version data, not
  unexplained padding merely because it existed in the original image.
* For unresolved bytes that must be retained, use named opaque/provenance
  fields with evidence and a separate accessor. Do not let them masquerade as
  active game rules.
* Bump the save-format version if a persisted field is removed or its encoding
  changes, and keep an explicit compatibility decision in the plan.

**Acceptance checks**

* Every `GameState` member has one owner category from the inventory.
* Large source regions are stored once in generated data and are not copied per
  checkpoint.
* Save/load round trips only the state required for equivalent play.
* A representative checkpoint size is recorded before and after the change.
* State validation and all model/flow checks pass, including rejection of
  truncated or incompatible saves.

### RF-04: simplify zero and constant initialization

**Problem**

Several structs initialize zero money with:

```cpp
eos::model::Megacredits::from_ticks_unchecked(0)
```

`Megacredits` already has a constexpr default constructor whose underlying
ticks initialize to zero.

**Planned change**

* Replace zero-valued member/default/result initialization with `{}` or
  `Megacredits{}`.
* Replace zero returns and zero aggregate elements only where the meaning is
  unambiguously "zero money".
* Introduce named constants for meaningful nonzero amounts rather than keeping
  repeated `from_ticks_unchecked(...)` calls.
* Do not add an implicit integer constructor or general-purpose user-defined
  literal.

**Acceptance checks**

* No unnecessary `Megacredits::from_ticks_unchecked(0)` remains.
* A `static_assert` or model check verifies that default-constructed money is
  zero and constexpr-usable.
* Explicit construction remains required at decoded-data and nonzero boundaries.

### RF-05: identify and complete settlement placeholders

**Problem**

Many `SettlementService` methods currently call `runMarker()` and do not modify
gameplay state. Some methods consume random draws without applying their
results. This is useful for sequencing, but the service name and successful
return path can imply that settlement is implemented when it is not.

Known marker-only or effectively placeholder steps include:

* station bonuses;
* colony supply;
* mission points;
* charge ranking;
* use percent;
* income;
* research rolls;
* upkeep;
* price rises.

`technologies()`, `technologyLevels()`, `sponsors()` and deliveries also need
an audit because they currently consume RNG without a complete state
transformation.

**Planned change**

* Build a step-by-step matrix with: step name, original evidence, inputs,
  mutations, RNG draws, output events, implementation status and tests.
* Mark unimplemented steps explicitly in code and flow results. Do not report a
  playable or complete settlement solely because all markers ran.
* Connect settlement state to canonical `GameState` rather than maintaining a
  transient partial copy that drops results.
* Implement one rule group at a time against the KB notes and oracle vectors.
  Preserve draw order and draw labels because RNG state is externally visible.
* Replace marker-only methods with real logic or retain a named
  not-implemented/blocked result that callers must handle.
* Add observer assertions only as sequencing tests; they are not substitutes
  for state and output tests.

**Acceptance checks**

* No settlement step is both marker-only and reported as complete.
* Every implemented step has at least one state-change or boundary-vector test.
* Settlement consumes and persists canonical EOS RNG state in the original
  order.
* The flow check distinguishes `implemented`, `blocked` and `placeholder`.
* P10 cannot claim a playable quarter until every required settlement result is
  implemented or explicitly scoped out.

### RF-06: unify RNG ownership and remove the parallel deterministic RNG

**Problem**

The port currently has:

* `model::Rng`, the EOS algorithm operating on a five-byte `RngState`;
* `model::Random`, a holder around that algorithm;
* `settlement::RuleRng`, a rule-facing virtual interface;
* `Turn.cpp::DeterministicRng`, a separate xorshift implementation seeded from a
  game seed and quarter.

The xorshift RNG is not the EOS five-byte RNG, while `GameState` already
persists a `model::Random`. `Turn.cpp` therefore advances randomness that is
neither the observed algorithm nor the canonical state saved by the game.

**Planned change**

* Keep one production EOS RNG algorithm and one canonical RNG state in
  `GameState`.
* Expose a rule-facing interface from the model or a neutral shared layer, not
  from `Settlement.hpp`; the interface should be consumed by construction,
  opponents, settlement, events and other rules as needed.
* Adapt `GameState::random` to that interface, or make the state-owning
  concrete RNG itself satisfy it.
* Remove `Turn.cpp::DeterministicRng` from production. Keep deterministic test
  doubles only in tests, with recorded expected draws.
* Preserve the original five-byte state across save/load, restarts and command
  boundaries. Remove quarter-derived reseeding unless evidence proves it is
  part of the original behavior.
* Renaming (`RngState`, `Rng`, `Random`) is part of this item; choose names
  that clearly separate state, algorithm and injected dependency.

**Acceptance checks**

* Production code has only one RNG algorithm for EOS rules.
* Settlement, AI and other consumers operate on the RNG state owned by
  `GameState`.
* Save/load preserves the exact five-byte state.
* Oracle RNG vectors and settlement draw-order tests pass.
* No production `DeterministicRng` remains.

### RF-07: replace opaque game-record fields and bare identifiers with semantics

**Problem**

Several game records still expose raw integer identifiers, padding, or
`opaque` fields even where setup and runtime code already use particular bytes
for specific purposes. This makes the model harder to understand and allows
callers to rely on undocumented offsets. Examples include the `Id<>` wrapper
types and their tag declarations, planet and mission identifiers represented
as bare values, `Station::metadata`, `VehicleState::opaque`, and
`Player::pad_1a`.

**Planned change**

* Review `RecordTypes.hpp` and related setup, turn, serialization, and generated
  data code. Remove the templated `Id<>` wrapper where it only adds indirection
  around integer values; preserve type safety with named enum types for known
  domains such as planets and missions, and other identifier domains where the
  source data supports a closed set of values.
* Verify enum values and their mapping to original/generated data. Do not
  assume identifiers are contiguous or infer a domain from current call sites.
* Use `initializeStations()` and every reader/writer of station metadata to
  establish named fields for the player number at offset `0x0d`, the byte at
  `0x0f`, and the `0x20`-to-`0xb0` region. Investigate whether the player
  number is derivable from station ID before removing duplicated state; keep
  unknown semantics explicitly opaque until supported by evidence.
* Trace every `VehicleState::opaque` byte through initialization, turn logic,
  serialization and generated/source data. Replace byte offsets and copies
  with named fields or grouped semantic structures only when their meaning is
  verified; retain unexplained bytes as explicitly opaque data.
* Investigate `Player::pad_1a[12]`, currently assigned human/computer values,
  and give it a semantic field and appropriate type if the evidence confirms
  that role.
* Audit game records and generated data more broadly for bytes previously
  treated as padding or opaque that now have a supported semantic meaning.
  Preserve unresolved bytes and their provenance rather than guessing.
* Update generator inputs/code and generated outputs together where record
  definitions are generated. Keep serialization and layout compatibility
  decisions explicit for any changed representation.

**Acceptance checks**

* Known planet, mission and other closed-domain identifiers use named enum
  types with verified mappings; no enum changes the underlying data values.
* Station metadata, vehicle bytes and the player-kind byte use semantic fields
  where evidence supports them, and all their readers and writers use those
  fields rather than duplicated numeric offsets.
* A documented audit distinguishes meaningful fields from bytes that remain
  opaque, with source evidence for each semantic interpretation.
* Generation, serialization round-trip, model and game-flow checks pass, and
  any compatibility impact is documented and tested.

### RF-08: keep non-template implementations in `.cpp` files

**Problem**

Function definitions are split inconsistently between `.hpp` and `.cpp`
files. Non-template implementation code in headers increases coupling and
compilation work and makes the project harder to navigate.

**Planned change**

* Audit function definitions in the EOS port headers and move non-template
  implementation bodies into the corresponding `.cpp` files.
* Keep template definitions in headers, along with short, straightforward
  inline accessors or setters where that is clearer and consistent with
  existing conventions.
* Preserve public declarations, behavior, and header dependencies; do not
  move code across module boundaries merely to satisfy file placement.

**Acceptance checks**

* Non-template implementation bodies are in `.cpp` files except for concise
  inline accessors/setters with a clear reason to remain in headers.
* Template definitions remain available at instantiation sites.
* The EOS port builds and its focused tests pass without behavior changes.

## Discovery log

Append one row for each new review finding:

| ID | Date | Finding | Scope | Evidence/current file | Next action |
| --- | --- | --- | --- | --- | --- |
| RF-07 | 2026-12-19 | Replace opaque record fields and bare identifiers with verified semantic types and fields | EOS model and game data | `model/RecordTypes.hpp`, `game/Setup.cpp::initializeStations()`, `game/Turn.cpp` | Audit identifier mappings and byte readers/writers; implement semantic fields only with evidence |
| RF-08 | 2026-12-19 | Move non-template implementation bodies out of headers, retaining templates and concise accessors | EOS port headers and implementations | `.hpp`/`.cpp` definition placement | Audit header definitions and move implementation bodies while preserving behavior |
| | | | | | |

## Suggested execution order

1. RF-06 RNG ownership, because rule implementation and save behavior depend
   on one canonical random state.
2. RF-01 constant inventory, because later rule work should not add new
   unclassified literals.
3. RF-05 settlement state and placeholder matrix, then implement rule groups.
4. RF-03 `GameState` ownership audit, coordinated with settlement connections
   and save-format work.
5. RF-02 generated string representation, independently once the record schema
   is stable enough to avoid churn.
6. RF-04 zero initialization cleanup at the end of each touched file, with a
   final repository-wide sweep.
7. RF-07 semantic record and identifier audit, coordinated with generated
   schema and serialization changes.
8. RF-08 header/implementation placement audit, preferably alongside work that
   already touches the affected files.

These items may be split, but dependent generator/schema changes should not be
performed in parallel without an explicit merge owner.

## Definition of done for this document

This planning document remains open until:

* every discovery row is resolved or linked to a documented blocked gap;
* all eight work items have acceptance checks recorded;
* no marker-only production path is presented as complete gameplay;
* generated data, state size, constants and RNG ownership have focused tests;
* P10's playability claims are updated to match the implemented settlement
  and state behavior.
