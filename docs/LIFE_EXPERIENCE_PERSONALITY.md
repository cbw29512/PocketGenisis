# Lifelong personality development

Owner direction 2026-12-05: careers, mastery, environment, personal events and civilization-shattering events can change a Pixel over time. Uncertain outcomes are percentage-based dice, not scripted transformations.

## State

The existing Citizen personality array is serialized and also used for parental inheritance. Preserve immutable birth predispositions separately from developed behavioral traits before enabling mutation, so acquired experiences are not accidentally inherited as biology. Temporary emotional state and needs remain distinct from persistent traits; actual practice owns skill mastery. The standalone candidate binds both arrays to a mortal identity and stores the latest admitted experience sequence and tick. It adds no fields to the current Citizen or checkpoint.

## Statistical change

One supplied d100 per verified significant experience. The three provisional impact tiers use these one-based face counts:

| Personal exposure | Unchanged | First trait down | First trait up | Second trait up | Second trait down | Max points |
|---|---:|---:|---:|---:|---:|---:|
| Personal | 70 | 10 | 10 | 5 | 5 | 3 |
| Severe | 50 | 17 | 17 | 8 | 8 | 5 |
| Civilization-shattering | 20 | 27 | 27 | 13 | 13 | 10 |

Event categories identify two relevant traits, never the direction of change. The same face determines magnitude within the selected bucket; verified individual significance (1–100) limits the magnitude. Clamp traits to 0–100; record both requested and applied changes. At an existing trait boundary an attempted shift may cause no actual change. These are fictional calibration parameters, not clinical or demographic estimates. Subsequent experiences may reverse previous changes. The candidate has no automatic permanent drift or uniform psychological response.

The impact tier and significance must reflect actual individual exposure, not the annual event title, global event band or coincidence of survival. A world-destroying flood, war or apocalypse may cause greater changes in directly affected survivors, while protected or geographically unaffected individuals receive no fabricated participation. Indirect effects such as bereavement, famine, displacement and loss of livelihood require independent verified causal evidence; overlapping impacts from one source must not generate repeated rolls for the same exposure. War, wildlife survival and disaster survival may influence risk tolerance/diligence; other categories cover famine, bereavement, earned career milestone, sustained work, parenthood, migration and recovery. Exact real-world exposure classification is an outstanding integration gate, not supplied by this pure resolver.

## History and runtime integration

Record actual event ID, Pixel ID, tick, sequence, event category, impact tier, significance, rule identity, die, trait arrays before/after, chosen trait and requested/applied delta. No-change results are also evidence. Validate living mortal admission and unique source participation at the authoritative caller; consecutive sequence checking alone cannot prevent a repeated event from being submitted under a new sequence. Commit state, evidence, source deduplication and checkpoint watermark together. Use actual event/identity-domain RNG, no observer-generated or repeated draws. Long events use qualified exposure windows, not every tick. Never grant skills, resources, knowledge, health or success from personality change.

Before activation: versioned inheritance and active/archive codecs, actual participant and severity admission, deterministic replay, persistent histories, bounded memory/evidence, measured hardware cost and matched-seed calibration. Unit tests enumerate all d100 faces for each event category and tier, bound magnitudes, verify opposite trajectories, reject invalid input and preserve birth traits. Tests written; CI pending. Default runtime and frozen benchmark unchanged.
