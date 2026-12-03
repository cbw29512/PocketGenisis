# Engine gap checklist

This is the milestone 6 integration list for the historical observatory. The identifiers are the `engine_gaps` array in `observatory/history.hpp`. They are also the blockers in `docs/HISTORICAL_EVENT_CONTRACT.md`.

ChatGPT owns the simulation and the authoritative events. This table does not invent those events. A row stays `unavailable` until an engine build emits the named fact and an additive observatory contract records it. Milestone 6 reconciles the rows and runs end-to-end checks. It should not need a new archive design.

## Status values

These four words are the only statuses. A draft contract, a host prototype, and a lab probe do not move a row.

| Status | Meaning |
|---|---|
| `unavailable` | The authoritative source does not emit this fact, and the observatory does not record it. |
| `implemented` | One side has the fact in a versioned form: the engine emits it, or the observatory stores that exact emission. The other side has not adopted the same contract. |
| `integrated` | The engine emission and the observatory recorder follow one accepted contract. Older sealed segments stay readable. Integration is not a test result. |
| `verified` | An end-to-end check named in the row has passed against that integrated contract. Verified is not production certification. |

## How a row advances

1. The engine emits the fact on an existing event, or on a new event with a stable name and ordinal.
2. Add a versioned observatory contract entry. `pocketgenesis.history.v1` and sealed `pocketgenesis.history.segment.v1` files stay readable. New fields belong in a later schema version. Do not rewrite a sealed segment to fill them in.
3. Move the row one status at a time, and name the schema version that stores the fact. `implemented` requires the emission or the recorder, not both. `integrated` requires both on the accepted contract. `verified` requires a named check that passed.
4. Keep the identifier in `engine_gaps` until that version is accepted. Removing an identifier is a contract change and needs the same review as adding one.
5. Worlds observed before the emission keep the gap. The observatory does not backfill a value the engine did not emit.

## Status

| Identifier | Status | What the observatory does now | Leaves unavailable when |
|---|---|---|---|
| `personality_change_events` | unavailable | Personality bytes are an observation at capture, not a change log | The engine emits a personality-change event |
| `career_history` | unavailable | No career field is stored | The engine emits career events |
| `skill_history` | unavailable | No skill field is stored | The engine emits skill events |
| `mortal_attribute_scores` | unavailable | No attribute score is stored | The engine emits mortal attribute scores on an event |
| `technology_level_on_emitted_event` | unavailable | `discovery::Event` is stored without a level | The emitted discovery event carries a level |
| `technology_costs_on_emitted_event` | unavailable | Costs are not copied from catalog state | The emitted discovery event carries costs |
| `technology_effects_on_emitted_event` | unavailable | Effects are not copied from catalog state | The emitted discovery event carries effects |
| `technology_contributor_lists` | unavailable | The actor id on the event is the only participant stored | The emitted discovery event carries a contributor list |
| `knowledge_loss_events` | unavailable | No loss row is written | The engine emits a knowledge-loss event |
| `knowledge_rediscovery_events` | unavailable | A second discovery of the same technology is a conflict, not a rediscovery | The engine emits a rediscovery event |
| `apocalypse_or_collapse_events` | unavailable | Apocalypse status is `not_emitted_by_engine` and has no count | The engine emits an apocalypse or collapse event |
| `catastrophe_casualties` | unavailable | The field is unavailable, not zero | The emitted fall event carries casualties |
| `catastrophe_duration` | unavailable | The field is unavailable, not zero | The emitted fall event carries a duration |
| `catastrophe_survivors` | unavailable | The field is unavailable, not zero | The emitted fall event carries survivors |
| `catastrophe_knowledge_loss` | unavailable | The field is unavailable, not zero | The emitted fall event carries knowledge loss |
| `catastrophe_recovery` | unavailable | The field is unavailable, not zero | The emitted fall event carries recovery |
| `guardian_transition_events` | unavailable | No guardian transition is stored | The engine emits a guardian-transition event |
| `pregnancy_loss_events` | unavailable | No pregnancy-loss row is stored | The engine emits a pregnancy-loss event |
| `disease_events_on_integrated_observation` | unavailable | The lab disease sink is not an integrated observation | Disease is present on the integrated observation |
| `durable_discovery_records_in_canonical_checkpoint` | unavailable | Discovery rows live in the observatory journal, not the canonical checkpoint | The canonical checkpoint retains discovery records |
| `world_uuid_in_authoritative_state` | unavailable | `world_id` is caller-supplied. The archive does not mint one | `World` carries a stable UUID |
| `pixel_of_year_ranking_rule` | unavailable | The category is listed and is not scored | An owner-approved ranking rule exists |
| `disk_backed_all_time_aggregation` | unavailable | A host segment log can resume one experimental binding. `all_time` stays false | An accepted contract certifies aggregation across device retirement |
| `external_retired_death_import` | unavailable | PGHS segments are not imported | An accepted contract defines a PGHS import that preserves ordinals and refuses conflicts |

## Needs ChatGPT sign-off

The host observatory log (`pocketgenesis.history.segment.v1`) is not a substitute for any of these rows. In particular it does not close `disk_backed_all_time_aggregation` or `external_retired_death_import`, and it does not change PGHS, PGCP, or the canonical checkpoint. Adopting the observatory directory as NucBox's authoritative store would be a separate versioned contract.

Two proposals are waiting on that review and are not implementation: `docs/PROPOSED_ALL_TIME_AGGREGATION.md` and `docs/PROPOSED_RETIRED_DEATH_IMPORT.md`. The PGHS layout they cite is audited in `docs/PGHS_DEATH_ARCHIVE_AUDIT.md`. Both proposals say what ChatGPT still has to add, including a world UUID in authoritative state. They do not mint one.
