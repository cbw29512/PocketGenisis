# Civilization diversity and comparative worlds — owner-approved direction (2026-12-05)

Extends MVP PX-40/41, PX-43, PX-45 and PX-52. The objective is autonomous, individual-based civilization history that remains interesting across thousands of years, with thousands of independently seeded worlds running comparable laws. This contract is an implementation target, not a claim of completed catalog or runtime. Private incremental qualification remains allowed; official Genesis requires the existing release gates.

## Invariants

No forced era clock, population quota, guaranteed invention, artificial drama director, free stocks, hidden rescue or fabricated history. Retain the Genesis cohort contract: exactly two immortal Founders, first twenty adult mortals, and intervention only after complete mortal extinction. All individuals have stable identity, actual biographies and retained ancestry. Different seeds produce different histories; equal seeds, rule identities and initial state reproduce exact outcomes at equal ticks. Keep the existing d100 individual/d1000 annual-event conventions and versioned higher-precision exceptions. Ordinary tech levels 1–5, +10 bp relevant benefit and +5 bp complexity per retained level; extended AI progression remains subject to its separate rules. No fixed device limit in the domain model; explicit runtime capacity refusal is required until larger backends qualify.

## Content targets, not caps

| Catalog | Initial breadth target |
|---|---:|
| Technologies | 1500+ |
| Named annual d1000 faces | exactly 1000 |
| Resources/products | 750+ |
| Occupations/specializations | 500+ |
| Personal/societal event definitions | 500+ |
| Building/infrastructure types | 400+ |
| Plant/animal species | 300+ |
| Skills | 250+ |
| Fictional abstract health conditions | 150+ |
| Cultural/institutional options | 100+ |

No padding by synonyms or cosmetic unlocks. Use stable IDs, data-defined parameters, shared executable primitives and independent original content. Era names are observer summaries of actual capability, not prerequisites in place of knowledge, material and work. Earlier professions and technology paths remain available wherever useful. Independent branches, alternate prerequisites, knowledge loss and rediscovery are legitimate. Targets may be exceeded without changing the engine.

## Logical data schema before integration

- Catalog identity: namespace, stable ID, revision, display name, domain, prerequisites, implementation/evidence status, applicable shared mechanic IDs and validated parameter units. Existing technology catalog remains design-only until individual paths qualify.
- Occupation: role ID, skill/knowledge prerequisites, qualified/training admission, actual local vacancy, work/inputs/outputs, injury risks, training time, retirement/support and displacement policy. Persist Pixel occupation intervals, earned practice, rank and review stamp. Do not equate Purpose or initial aptitude with an actual job.
- Technology: prerequisites/alternatives, research site/knowledge/effort/materials, level, actual operating primitive, deployment costs, maintenance and failure. No global unlock or unearned goods.
- Physical stocks: resource ID, locality, units, available quantity, renewal or finite endowment, conversion recipe inputs/outputs/loss, work and transport; pollution sources, sinks, exposure and remediation must reconcile to actual activity.
- Event: stable catalog face or local event type, occurrence ID, tick, eligibility/footprint, severity, duration, actual participant IDs, causal transactions and outcome receipts. Selected, ineligible, neutral, reserved and executed are distinct states. Annual faces 1–10 catastrophic, 11–100 adverse, 101–900 neutral, 901–989 favorable, 990–1000 extraordinary. Favorable effects modify real opportunities only; no spontaneous people/resources. Preserve existing titles and face IDs.
- Individual: natal versus developed traits, actual personal experiences, education, skills, occupation, relationships, health, family, location, accomplishments and death provenance. Reuse shared health/personality paths; disease catalog is fictional abstract game state, not biological engineering.
- World experiment manifest: immutable world UUID, requested/accepted seed, engine/source revision, rule/schema/catalog identities, configuration, actual tick horizon, committed archive prefix, completion/collapse/capacity/failure status, throughput and resource metrics. Optional public comparison submits verified aggregates from the committed prefix, never private host paths or management credentials.

## Runtime logic

Use local eligibility, actual available opportunity and resource conservation first. Personality modifies choice weights, skills and tools affect execution, and uncertainty resolves on existing seeded dice domains. Publish actual consequences and evidence atomically with state. No full-catalog scan per Pixel per tick. The current career choice helper accepts at most 100 options because it allocates a d100; before admitting larger local choice sets, design and qualify bounded indexed/hierarchical selection that preserves positive probability for every eligible option, rather than silently truncating options or changing dice precision. Catalog breadth is not the same as local eligible breadth.

## Integration order and exit evidence

1. Preserve PR 137 qualification and frozen run. Run the three-seed 100-year benchmark only after its existing gate.
2. Complete shared hazard/health attribution and D1000 effects (currently 68 mapped candidate faces, 800 neutral, 132 reserved; experimental only). Enumerate all faces; prove real effects, exclusions, no duplicate execution, restart and correct history. Never count reserved as complete.
3. Wire occupation registry, actual paid work/training, review/retirement, career history and personality event sources into existing lifecycle. Test Genesis-created adults, ordinary births, transfers, displacement, support, local demand and replay.
4. Qualify fictional disease/exposure, resources, forestry, finite mining, production, agriculture, pollution, health and migration feedback. Reuse existing transactions, test conservation and natural failure.
5. Expand executable technology dependencies and occupations through medicine, industry, energy, communications, governance, culture, trade, computation, automation and space. Verify alternative paths, deadlock detection, knowledge loss, actual material/energy costs and operational effects.
6. Stream full individual/world history into the read-only observer. Compare worlds by compatible rule identity and simulated horizon; distinguish missing metrics, censored worlds and hardware failure. No fake rankings or fabricated biographies.
7. Stress at increasing population tiers and horizons (100, 1000, 10000 and longer years), including identical-seed replay and different-seed ensembles. Measure memory per living identity, tick throughput, save/reload, archive growth and spatial load. Partition active work and stream durable history; never erase individual identities or replace actual lives with invented aggregate outcomes. Billion-Pixel support is an architecture objective, not a performance claim.

Every catalog entry needs meaningful, distinct behavior or an explicit neutral/status semantics; every admitted mechanic needs a real producer, unit and integrated tests, conservation, locality, durable evidence, deterministic restart and measured cost. Catalog counts are separate from runtime-qualified counts. Keep a versioned compatibility identity and require an explicit official-world release review. No changes to official clock, firmware, or existing saves in this increment.

## Design references (conceptual, independently implemented)

Dwarf Fortress: persistent individual and civilization histories; WorldBox: autonomous kingdoms and procedural worlds; Songs of Syx: specialization and scalable cities; Victoria 3: linked production and demand; RimWorld: individual relationships and cultural diversity (not outcome manipulation); Eco: environmental feedback; Workers & Resources: physical logistics; Crusader Kings III: dynasties and succession; Stellaris: branching future progression. These are design analogies, not dependency licenses or source-code imports.

## First implementation increment

The existing career annual-review candidate now accepts authoritative arrival tick plus initial biological age, preserving the ordinary-birth interface and random domains. Genesis adults can enter at creation and review at their real birthdays. This is a candidate-level correction, not occupation activation. Regression fixtures include tick-zero creation, later recovery, repeat review, same biological age replay and arithmetic overflow. Integrated career registry, persisted review stamp, full candidate tests and actual employment remain outstanding.

## Owner requirement: complete measurable-statistic and lifetime audit

Every newly introduced or changed simulation statistic must have a documented unit, scope (world, region, workplace, individual), producer, cadence, rule identity, and evidence/semantic validation path before runtime promotion. Preserve actual annual values, counters and event receipts; never replace missing measurements with zero. A statistic not exported is an outstanding audit debt, not a successful check. World chronology and individual life history are distinct views of the same authoritative run: follow stable Pixel IDs from creation or birth through death, with actual traits, needs, capabilities, health, family, work/training, research, migration, relationships, events and outcomes wherever measured. Preserve individual provenance and explicit gaps; periodic samples do not imply knowledge of intervening actions. Use event receipts for discrete changes and bounded periodic samples for continuous quantities, not every tick for every identity. Separate raw field coverage from semantic reconciliation and calibration. The normal qualification summary now emits statistic-coverage.json over every CSV in its runner-verified committed prefix, inventories all fields, observed/blank values, numeric observation ranges and segment presence, and rejects malformed rows and schema drift. This is not yet complete model-to-export traceability; unexported Citizen state, career records, causal outcomes and full observer timeline integration must still be added. No gameplay, RNG or saved-state changes.

## Segmented individual history query

Use `python3 lab/observatory_pixel_query.py ROOT PIXEL_ID --through-tick VERIFIED_TICK --table pixels` after the runner has verified the checkpoint and committed manifest prefix. The query follows one stable identity across segments, rejects missing origins, changed identity, records after death and missing final living observations, and returns all recorded fields (including future columns) in bounded pages. Explicit actor links permit research, disease, family, construction, conception, personality and other recorded histories without claiming causal responsibility. Missing tables remain unavailable; boundary samples can repeat. The reader validates prefix metadata and continuity, not checkpoint authenticity, and scans the supplied prefix per request; a persistent searchable lifetime index and full website integration remain outstanding. This is a read-only interface, not a simulation-state mutation.


### Existing Pixel state export expansion

The lab Pixel evidence writer now appends guardian-since tick (absolute simulation ticks), birth outcome (existing enum), rest intent (existing raw code), remembered food/water locations (tile index plus one, zero unknown), maintenance lesson flag, last conception tick when the window profile is active, gathering yield remainder (existing fractional accumulator), and each disease strain's remaining illness and immunity (60-tick pulses) and resistance (0–100). These are raw observations, including existing default fields for Founders; they do not imply a mortal biological history for a Founder, actual employment or a newly experienced event. The shared header/value writer has a host regression for exact field alignment and values. Existing readers use named fields; new qualification runs capture these columns automatically. No checkpoint layout, state, RNG or gameplay changes. Old evidence remains unchanged, and source revision distinguishes schemas. Further unexported fields and semantic audits remain debt.

## Owner direction: civilization feedback loop through advanced resource scarcity
Every new technology belongs to the same causal model: retained knowledge -> deployment -> real operation -> benefits and costs -> changed resource/environment/labor state -> changed Pixel choices and research priorities. Include AI's potentially very high living-standard gains alongside operating resource and pollution pressures; rising scarcity can favor conservation, recycling, mitigation, alternative production and eventual off-planet resource acquisition. Off-world activity uses finite conserved resource inventories, prerequisite technology, actual jobs or automation, logistics and energy; it cannot create an automatic terrestrial resource refill. A near-utopian outcome is possible but not guaranteed. All actual discoveries, displacement, production, environmental damage, remediation, extraction and deliveries must have linked world and individual history where actors are known. Preserve existing owner-approved technology scope and staged qualification; no additional launch feature, new dice convention, fixed era timeline or implementation claim. See the technology, career and natural-resource contracts for the corresponding state and ownership requirements.
