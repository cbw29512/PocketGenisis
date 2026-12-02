# Historical tracking audit

Status: host observatory audit for the approved MVP history scope. This document does not change simulation mechanics, device firmware, or any live world. Elecrow remains the authoritative simulation. NucBox may archive telemetry that the engine actually emitted. The website is read-only.

Schema: `observatory/schema/history_v1.schema.json` (`pocketgenesis.history.v1`).

## What already exists

| Record | Where | What it actually preserves |
|---|---|---|
| Stable citizen ID | `core/world.hpp` `next_citizen_id` | Monotonic uint64. Founders are 1 and 2. IDs are not reused. |
| Living citizen | `World::descendants` | Parents, birth tick, personality, purpose, health, needs, position. Removed from this array on death. |
| Death record | `World::archive` plus `storage/history_segment.hpp` | Citizen snapshot, `death_tick`, `DeathCause`. External PGHS batches can retire a resident tail. |
| Genealogy checks | `core/population.hpp`, `core/genealogy.hpp` | Parent references and death provenance for the resident view. |
| Discovery event | `discovery::Event` on `integrated::Observation` | One transient event per tick: `started`, `failed`, `discovered`, `learned`, `taught`, `abandoned`. Actor id and technology index only. |
| First discovery | `discovery::State::first` | Tick and actor for the first success. Disposable research state, not the canonical checkpoint. |
| Construction event | `construction::Event` | `started`, `completed`, `abandoned`, `resumed`, kind, tile, builder. Transient. |
| Exceptional fall | `exceptional::Event` behind `PG_EXCEPTIONAL_FALL_PROBE` | `fragment` or `damaging_fall`, tile, meteoritic iron, food lost, wood lost. No casualties. |
| Disease notice | `DiseaseEvent` behind `PG_LAB_DISEASE_EVIDENCE` | Lab sink only. Not a field of `integrated::Observation`. |
| Lab CSV | `tools/lab_evidence.hpp` | Birth, death, periodic samples, discovery lines, construction lines, hall snapshot. Present only while a lab recorder runs. |
| Hall snapshot | `tools/lab_hall.hpp` | View of first discoveries, oldest living mortal, longest completed lifespan. Not an event ledger. |
| Public JSON | `lab/observatory_snapshot.py` | Completed experimental lab run. No event timeline. |
| Names | `tools/lab_pixel_identity.hpp` | Deterministic name v1 from complete genealogy. Not stored on the citizen. |

Death and archive are logically atomic in the engine. There is no `next_event_id` on `World`. `lost_gestations` is a counter, not a journal. Guardian changes, personality changes, and purpose changes overwrite current fields.

## Missing permanent Pixel records

These are absent as durable, attributable events. This increment does not invent them.

- Personality changes. Six current traits are stored. Earlier values are overwritten.
- Career history. `Purpose` is a current enum. No appointment or change event exists.
- Skills and mortal attribute scores. They exist only on compile-time probes and are not canonical citizen fields.
- Accomplishments other than emitted discovery and construction events. No teacher, builder, or child-count achievement is emitted.
- Guardian transitions. `guardian_id` stores the latest carer. Prior carers are not journaled.
- Pregnancy losses. `lost_gestations` does not identify a parent pair, tick, or outcome event.
- Knowledge loss and rediscovery. No event fires when the last living holder dies or when knowledge returns.
- Disease chronology on the integrated observation. The lab sink is not part of the default telemetry path.
- Life events between observations. A relay that attaches late, or that skips ticks, cannot reconstruct actions it did not see.
- Retired external deaths. PGHS can hold them, but this observatory does not import those segments. Copying only the resident tail would pretend the tail is a lifetime.
- World UUID. The running `World` has a seed, not a UUID. The archive requires the caller to supply one and will not mint one.
- Official-world attestation. This archive accepts experimental bindings only.

A Pixel who dies remains in the resident death archive until retirement. The new host journal keeps a dossier after the living array drops that citizen, including fatal births, but only for identities it actually observed or found in the resident tail at attachment. Attachment after founding is labeled incomplete. Names are withheld unless genealogy from founding is complete, matching the existing name contract.

## Technology history

`discovery::Event` is the only technology event the integrated world emits. It carries kind, technology index, and one actor id. It does not carry level, historical maximum, contributor lists, costs, realized effects, loss, or rediscovery.

`annual_research::AnnualState` can track level and counters when `PG_D1000_RESEARCH_PROBE` is compiled, and `discovery::advance` updates that state inside the engine. The emitted `Event` still has the same three fields. Reading those extra fields out of engine state and publishing them as the event payload would add claims the event does not make. This observatory records the emitted event and names the technology from the static catalog. Level, cost, effect, contributors, loss, and rediscovery stay unavailable.

`discovery::State::first` is authoritative inside a running process and is not in the canonical save. A restart can lose it. The journal keeps a discovery only when it saw the emitted event.

## Catastrophe and apocalypse history

The only natural-hazard event in the engine is `exceptional::Event`: a local fragment or damaging fall. Damage is standing food and wood. The header states there is no casualty, crater, climate, wildlife, or building effect. The integrated observation includes the event only when `PG_EXCEPTIONAL_FALL_PROBE` is compiled.

There is no apocalypse, collapse, extinction-of-civilization, or recovery event. A world can reach zero living mortals through ordinary death records. That headcount is a census. It has no cause, location, duration, survivor roll, resource-loss total, knowledge-loss list, or recovery event unless some future engine event carries those fields. This archive will not synthesize one.

Crop loss, disease, and senescence remain their own mechanics. They are not relabeled as catastrophes.

## Hall of Fame

Approved ranking already exists in `docs/PIXEL_IDENTITY_HALL_OF_FAME.md` and `tools/lab_hall.hpp`:

- First discoverer of each technology that was actually discovered. Age blank.
- Oldest living mortal. Founders excluded. Age is observation tick minus birth tick. Equal age selects the lower citizen ID.
- Longest completed mortal lifespan. Founders excluded. Age is death tick minus birth tick. The same tie rule.

Absent categories stay absent. A hall row is a view, not a new achievement event.

Pixel of the Year is named in the MVP and has no ranking rule. It stays unavailable. Teacher and builder counts are not emitted, so they are not ranked.

Hall rows in this observatory cite a journal ordinal or the living citizen record used for the age. They are not an all-time claim. Disk-backed aggregation across archive retirement does not exist yet, which the existing hall contract already forbids claiming.

## Normative gap identifiers

The archive and the website use these identifiers for fields the engine does not emit. Each one stays unavailable until an authoritative event or versioned field exists:

`personality_change_events` `career_history` `skill_history` `mortal_attribute_scores` `technology_level_on_emitted_event` `technology_costs_on_emitted_event` `technology_effects_on_emitted_event` `technology_contributor_lists` `knowledge_loss_events` `knowledge_rediscovery_events` `apocalypse_or_collapse_events` `catastrophe_casualties` `catastrophe_duration` `catastrophe_survivors` `catastrophe_knowledge_loss` `catastrophe_recovery` `guardian_transition_events` `pregnancy_loss_events` `disease_events_on_integrated_observation` `durable_discovery_records_in_canonical_checkpoint` `world_uuid_in_authoritative_state` `pixel_of_year_ranking_rule` `disk_backed_all_time_aggregation` `external_retired_death_import`

## Boundaries kept

- No edits to discovery, mortality, construction, falls, Garden lifecycle, or personality mechanics.
- No device connection, no live-world reset, no official binding.
- Empty telemetry is unavailable, not zero. A continuous attachment may report how many events are in the archive. That is an archive count, not a world total, and it is labeled as such.
- Same-tick order in the journal is stable. It is not a causal story.
