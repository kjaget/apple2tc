# P9 port vector gaps

| route | routine | confidence | evidence | gap |
| --- | --- | --- | --- | --- |
| semantic scene capture | `-` | hypothesis | `scenes.tsv` has no probe route for the semantic branches in `core.tsv` | No stable scene signature is attached yet; vector `scenes` is `-` rather than an inferred signature. |
| original operation replay | all `core.tsv` routes | hypothesis | `recordings.tsv` names replay recordings, but none is an operation-level checkpoint input/output route for these branches | The supplied vectors are deterministic semantic replays of the evidence-backed rules. A direct `$A2` operation probe remains required before promotion from `inferred` to `observed`. |
| port seed = number of idle key polls before New Game | `-` | inferred | `rng.md` sections 2 and 4: the state is never reseeded, so the only variety is how many key-poll draws (ceiling 16) happen first | `seedRandom` draws `seed % 65536` times from the initial state; the real poll count of a session is not recorded, so a port seed stands for it. |
| host sound parameters | `Tone{128, 1, 176}` (opening), `Tune{73, 76}` (selection), `app/Session.cpp` | hypothesis | `presentation.md` section 4 gives the op 06 form `count d1 d2` and the `$46FE` tune but no value for either cue | The values and the screens that play them come from the first host implementation, not from a recording; `ports::Tone`/`Tune` delays are loop counts, not 6502 cycles (review HST-09). |
