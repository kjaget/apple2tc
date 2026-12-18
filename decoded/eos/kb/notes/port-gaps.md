# P9 port vector gaps

| route | routine | confidence | evidence | gap |
| --- | --- | --- | --- | --- |
| semantic scene capture | `-` | hypothesis | `scenes.tsv` has no probe route for the semantic branches in `core.tsv` | No stable scene signature is attached yet; vector `scenes` is `-` rather than an inferred signature. |
| original operation replay | all `core.tsv` routes | hypothesis | `recordings.tsv` names replay recordings, but none is an operation-level checkpoint input/output route for these branches | The supplied vectors are deterministic semantic replays of the evidence-backed rules. A direct `$A2` operation probe remains required before promotion from `inferred` to `observed`. |
