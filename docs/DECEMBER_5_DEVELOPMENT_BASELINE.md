# December 5 development baseline and integration roadmap

## Frozen baseline

Owner stopped the NucBox 10,000-year benchmark after observing enough of the older model. Last supplied progress, 2026-12-05 04:05:10 Eastern, is a start-of-year status sample, not confirmation of exact committed checkpoint boundaries. Do not label the run complete.

| Seed | Reported year | Living incl. founders | Recorded births | Deaths | Distinct discoveries | Research attempts | Successes |
|---|---:|---:|---:|---:|---:|---:|---:|
| 1 | 3425 | 24 | 1529 | 1507 | 10 | 9930 | 5374 |
| 2 | 4778 | 21 | 2138 | 2119 | 10 | 13083 | 7202 |
| 3 | 4050 | 21 | 1790 | 1771 | 10 | 11687 | 6671 |

Combined reported progress 12,253/30,000 world-years (40.84%); elapsed 1:33:54; three reported RSS values 19,360/22,536/19,684 KiB; directory 12G, available disk 3.0T. Source checkout previously reported as 21676bfc676060cbae6e4d232604ae679ea0cf79; binary provenance and final checkpoint boundaries have not been independently verified. User reported stopping the run; this change does not access or modify that host. Preserve files and exact profile identity for matched comparisons. Earlier audit indicated strong founder dependence and old-age-heavy mortality; these are calibration concerns, not justification to force population, death or technology quotas.

## Current stack

| PR | Scope | Qualification at audit |
|---|---|---|
| 120 | Fertility experiment | Host core, hydration, terrain, simulation lab passed; checkpoint/device outstanding |
| 125 | Annual event chronology | Host core and simulation lab passed; other gates outstanding |
| 126 | Hazard fatality evidence | Host core, terrain, simulation lab passed; other gates outstanding |
| 127 | Contextual reproductive drive | Host core, hydration, simulation lab passed; other gates outstanding |
| 128 | Shared personality decision probabilities | Host core and hydration passed; other gates outstanding |
| 129 | Wildlife response | Host core passed; other gates outstanding |
| 130 | Lifecycle personality | Host core running |
| 131 | Career selection | Host core queued |
| 132 | Experience personality | Host core queued |
| 133 | Personality persistence | Host core queued |

These are observed CI states at the audit, not a live dashboard or release approval. PRs remain open; many additions are isolated candidates. Review earlier dependencies #99–119 as well before merging. Do not imply that an isolated resolver or codec is a completed world mechanic.

## Owner-approved model

Interacting needs, innate and developed traits, actual capabilities and earned mastery, environment, social conditions and history shape individual action preferences. Personal choices use d100 and world/research events d1000 for new qualified rules, with explicit legacy precision exceptions. Traits modify probability; never guarantee success or confer eligibility. Personal/severe/civilization-shattering exposure has provisional 30/50/80 percent change opportunities and maximum 3/5/10-point trait shifts. Distinguish personal exposure from global event title. Recovery can reverse changes, or never occur. Founders are protected observers/fallback; no forced recovery, resets or synthetic history.

## Next integration gates

1. Finish qualification of the stacked candidates; repair failing exact-head tests and avoid deploying unqualified code.
2. Bind the actual event source registry to personality receipts, starting with one already executed lifecycle event. Verify actor, real exposure, unique source, timing, capacity, event-derived d100 and checkpoint-aligned durable publication. Use natal/developed state and the replay codec, not observer inference.
3. Expand authoritative mortality cause codecs and casualty participation before lethal new wildlife/war/disaster activation; reconcile all archive and reporting consumers.
4. Integrate contextual reproduction from actual accessible food/freshwater, safety and care data, and actual career/training availability with existing transaction owners. No duplicate weighting.
5. Run short isolated, matched-seed tests with real evidence; compare population, births, deaths, technology, skills, stocks and trait distributions with the frozen baseline. Include both growth and failure. Then longer replay and device budget checks before official firmware.
6. Publish lifetime histories and named-event consequences only from validated committed evidence. Unknown and unrecorded are distinct from zero.

See [personality evidence](PERSONALITY_EVIDENCE_REPLAY.md), [personality persistence](PERSONALITY_PERSISTENCE_EXPERIMENT.md), [lifelong personality](LIFE_EXPERIENCE_PERSONALITY.md), and [world event history](WORLD_EVENT_HISTORY_CONTRACT.md). All new numerical choices are provisional until calibration; the stopped baseline remains untouched.
