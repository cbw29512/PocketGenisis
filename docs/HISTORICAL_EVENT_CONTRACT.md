# Historical event contract v1

Identity: `pocketgenesis.history.v1`. Machine schema: `observatory/schema/history_v1.schema.json`. Code constants live in `observatory/history.hpp`. This contract is the NucBox archive and website projection of Elecrow telemetry. It is not a second simulation and it does not feed knowledge back to citizens.

## Authority

- The simulation is the only writer of world state. The archive accepts `const` observations.
- A binding is experimental. `world_id` is a caller-supplied canonical lowercase UUID. The archive does not mint one, because `World` has no UUID. `seed` must equal `World::seed`. `rules_label` is an opaque caller label, not a verified firmware revision.
- Official publication is rejected in this version.
- Recordable categories are only `founder_identity`, `pixel_birth`, `pixel_death`, `technology`, `construction`, and `catastrophe`. `apocalypse`, stories, and scores are not categories.

## Identifiers and time

- Event ordinals start at 1, increase by 1, and are never reused or renumbered.
- Re-delivering the same attested event is idempotent and keeps the original ordinal.
- A second death for one Pixel, a second birth for one Pixel, or a conflicting discovery of the same technology is rejected and leaves the journal unchanged.
- A tick older than the cursor is a rollback. It is rejected and not applied.
- All uint64 values are decimal strings in JSON. Personality bytes are integers 0–100 because they are not 64-bit identities.
- `ticks_per_year` is the engine constant 43200. The website displays that field. It does not substitute a calendar.

## Coverage

`continuous_from_founding` is true only when the archive attaches to a valid world at tick 0 with no issued mortal IDs, no death records, and no living descendants, and then observes later state forward.

Any other attachment is `resident_and_observed`. Resident death records already in the tail are copied and marked `attachment_resident_tail`. Living mortals already present are dossiers, not birth events. A gap `attached_after_founding` is recorded. Names stay `unavailable` unless coverage is continuous and every ID from 1 through `next_citizen_id - 1` is present. An incomplete genealogy is not named.

Skipped ticks do not invent the actions that happened inside them. Identities and death records still present in authoritative state may be archived. A living mortal whose `birth_tick` is earlier than the observation tick does not receive a `pixel_birth` event. The dossier may still show `citizen.birth_tick` as state, with `birth_event` null and `history_incomplete` true.

`all_time` is false. This journal is not certified across device retirement.

## Pixel records

| Category | Attestation | Notes |
|---|---|---|
| `founder_identity` | `World::founders` at attachment | Not a birth. Founders have no death record. |
| `pixel_birth` | New living citizen whose `birth_tick` equals the observation tick | One event. Parents and birth tick come from that citizen. |
| `pixel_death` | A new `DeathRecord`, or a resident death copied at attachment | Cause and `death_tick` come from the record. Fatal childbirth is a death, not also a birth, matching the lab evidence recorder. |

The living array may drop a citizen after death. The dossier remains. Survival is `alive_at_last_observation`, `deceased`, or, if the archive has not seen the citizen, the citizen is absent. Absence is not a fabricated biography.

Personality and purpose stored here are observations at capture. They are not a change log. The engine gaps `personality_change_events`, `career_history`, `skill_history`, and `mortal_attribute_scores` stay unsupported.

## Technology

Source: `discovery::Event` with a kind other than `none`, observed on the world tick that emitted it. The catalog name is `discovery::rules[index].name`. The actor is the event's actor id.

Recorded kinds: `started`, `failed`, `discovered`, `learned`, `taught`, `abandoned`.

Unsupported on every technology event, because the emitted event does not carry them: `technology_level_on_emitted_event`, `technology_costs_on_emitted_event`, `technology_effects_on_emitted_event`, `technology_contributor_lists`, `knowledge_loss_events`, `knowledge_rediscovery_events`.

`none` adds no row. A second `discovered` row for the same technology with a different tick or actor is a conflict.

## Construction

Source: `construction::Event` other than `none`. Kind, blueprint name, tile, and builder id are copied. `none` adds no row.

## Catastrophe

Source: `exceptional::Event` other than `none`, and only when that event's tick equals the observation tick. Copied fields are kind (`fragment` or `damaging_fall`), tile, coordinates, meteoritic iron delivered, food lost, and wood lost.

Unsupported, because the engine event does not carry them: `catastrophe_casualties`, `catastrophe_duration`, `catastrophe_survivors`, `catastrophe_knowledge_loss`, `catastrophe_recovery`. Those JSON fields are null. They are not zero.

## Apocalypse

Status is `not_emitted_by_engine`. There is no event count. A census may set `zero_living_mortals` from `descendant_count` of citizens with health, and that object is `classification: census`. It does not append a catastrophe or an apocalypse.

## Census

A census is a projection of one observation: living mortals, resident death-record count, founders with non-zero health, and whether living mortals are zero. It is not an event. If the archive has not observed a population, `census.available` is false and the counts are omitted.

## Hall of Fame

Calculated, never appended as events. Rules are the approved v1 rules:

- `first_discovery`: one row per journal `discovered` event. Age is null. Optional `discovery::State::first` must match the event tick and actor or the calculation fails closed and returns no rows.
- `oldest_living_mortal`: living mortals in the supplied world, founders excluded, maximum of observation tick minus birth tick, lower ID on a tie. Omitted when nobody qualifies.
- `longest_completed_lifespan`: journal death events, founders excluded, maximum of death tick minus birth tick, lower ID on a tie. Omitted when nobody qualifies.

`pixel_of_year` is always unavailable with the contract blocker. No score is computed.

## Same-tick order

Within one observation the journal appends new live births in ID order, then new death records in archive order. That order is stable for replay of the archive. It is not a claim about which cause produced which outcome.

## Read-only presentation

The website renders the versioned JSON document and nothing else. It has no form, command, or write path. Missing fields stay labeled unavailable. Experimental bindings stay labeled experimental. Archive event counts are labeled as archive counts.

## Engine-owner blockers

The gap list in `observatory/history.hpp` is normative. Closing a gap requires an engine event or authoritative field with a versioned schema. The archive will not infer it. Status for each identifier is tracked in `docs/ENGINE_GAP_CHECKLIST.md`: a row flips from unavailable to recorded only when an additive contract stores an authoritative event, and sealed v1 documents stay readable. The identifiers are:

`personality_change_events` `career_history` `skill_history` `mortal_attribute_scores` `technology_level_on_emitted_event` `technology_costs_on_emitted_event` `technology_effects_on_emitted_event` `technology_contributor_lists` `knowledge_loss_events` `knowledge_rediscovery_events` `apocalypse_or_collapse_events` `catastrophe_casualties` `catastrophe_duration` `catastrophe_survivors` `catastrophe_knowledge_loss` `catastrophe_recovery` `guardian_transition_events` `pregnancy_loss_events` `disease_events_on_integrated_observation` `durable_discovery_records_in_canonical_checkpoint` `world_uuid_in_authoritative_state` `pixel_of_year_ranking_rule` `disk_backed_all_time_aggregation` `external_retired_death_import`

In particular the engine owner would need to emit, without this archive inventing the payload:

- an apocalypse or collapse event if one is desired, with cause, location, duration, population impact, survivors, losses, and recovery only when the simulation actually has those results
- technology level, costs, effects, contributors, loss, and rediscovery on the emitted research event
- personality, career, skill, guardian, and pregnancy-loss events
- disease events on the integrated observation
- a world UUID and durable discovery records in the canonical checkpoint
- a Pixel of the Year ranking rule
