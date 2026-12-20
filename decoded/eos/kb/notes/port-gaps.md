# P9 port vector gaps

| route | routine | confidence | evidence | gap |
| --- | --- | --- | --- | --- |
| semantic scene capture | `-` | hypothesis | `scenes.tsv` has no probe route for the semantic branches in `core.tsv` | No stable scene signature is attached yet; vector `scenes` is `-` rather than an inferred signature. |
| original operation replay | all `core.tsv` routes | hypothesis | `recordings.tsv` names replay recordings, but none is an operation-level checkpoint input/output route for these branches | The supplied vectors are deterministic semantic replays of the evidence-backed rules. A direct `$A2` operation probe remains required before promotion from `inferred` to `observed`. |
| port seed = number of idle key polls before New Game | `-` | inferred | `rng.md` sections 2 and 4: the state is never reseeded, so the only variety is how many key-poll draws (ceiling 16) happen first | `seedRandom` draws `seed % 65536` times from the initial state; the real poll count of a session is not recorded, so a port seed stands for it. |
