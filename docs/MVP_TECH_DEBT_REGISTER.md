# Active MVP technical-debt register

Baseline inspected: `bab0f99f68c46f949aaa8783d3f8536174effefa`, PR #179, 2026-12-08.
Unified syntax and golden-horizon jobs passed at that exact head. Seven other workflows had passed; host test, terrain and renderer jobs were still running, and consolidated qualification was queued. This is a source/CI audit, not runtime certification. The historical checklist remains evidence; this register is the current execution index. No new features or new coefficients are authorized by this register.

## Remaining work only

**Active wiring blockers: 10 (D01–D10). Release gate: 1 (D11).**
These counts describe top-level blockers, not a percentage or a count of source files. The list shrinks as blockers are removed; do not keep a completed row here with a checkmark. See [retired work and qualification ledger](MVP_TECH_DEBT_COMPLETED.md) for completed implementation slices, their evidence and final closure status.

## Status and closure rules

- OPEN: approved behavior has no actual owner or integration.
- PARTIAL: a functioning slice exists, but remaining listed obligations are not connected.
- WIRED: source, state, runtime, persistence and independent evidence are connected; exact-head CI and qualification are still necessary.
- CLOSED: all specified exit evidence exists and is tied to a verified revision. Never close on compile success alone.
- **Remove as completed:** when a concrete implementation obligation is wired, remove that obligation from the active row and append it to the retired-work ledger as IMPLEMENTED / QUALIFICATION PENDING. When all exit evidence for an entire blocker exists, remove the entire row and move it to the CLOSED section of that ledger. Update counts and dependent references in the same commit. Preserve IDs and evidence; never delete history or renumber remaining work.
- **Reopen:** a regression or failed qualification returns the affected obligation to the active register under its original ID. Link the failed evidence. A retired implementation is not permission to ignore a regression.
- The wiring phase ends when there are zero active wiring obligations; D11 then owns the remaining integrated qualification checks. Final release requires zero unresolved blockers and the D11 exit evidence. No unresolved or unapproved deferred item may be hidden by moving it to the ledger.
- One work item owns each blocker. Keep its ID stable, name a concrete owner, update the current state and evidence when fixing it. A new issue discovered during an item becomes a linked blocker, not a silent expansion of the MVP.
- Prefer completion of the dependency chain in order below. Separate statistical configuration changes from deterministic conservation and wiring. Do not manually launch simulations until owner authorization.

## Ordered critical path

| ID | Depends on | State | Owner / remaining obligation | Exit evidence |
|---|---|---|---|---|
| D01 | — | PARTIAL | Shared work: career_role_registry, work_accident_exposure, livestock_integration. Remaining single-store physical capacity/site expansion, single-enclosure physical expansion, fertilizer carrier, material local-site staffing/stock limits and physical construction catalog expansion need reconciliation with real capacity and demand; preserve one new site admission per tick for stable building identities; migrate remaining evidence consumers and qualify multiple exclusive workers without duplicate individual labor. | Per-actor receipt/exposure identity, actual concurrent local work, no double credit, deterministic ordering and bounded scratch. |
| D02 | D01 | PARTIAL | Materials: raw_hide_store, cordage_store, clothing_runtime. Local 64-location caps, no movement of prepared materials, no market inventory, repair or durable reusable tools. Complete conserved manufacture, transfer, ownership, wear/replacement and real demand. | Real stock debits, unique ownership, no teleport, loss/death accounting, independent replay. |
| D03 | D01,D02 | PARTIAL | Careers: career_employment, workplace_review, labor_demand. General vacancy transfer, retirement support, technology displacement and new-job admission beyond the existing role and workplace owners are not connected. | One persistent occupation, real vacancies and staffing, review/transfer/retirement receipts, no age-only XP. |
| D04 | D01,D03 | PARTIAL | Institutions and trade: food_council, food_barter, settlement. No stable independent polity, jurisdiction, authority or negotiated trade/diplomacy beyond existing food logistics. | Real members/settlements, bounded authority, succession, conserved exchange, persisted history; no inferred sovereignty. |
| D05 | D01,D02,D03,D04 | OPEN | Military: military_service, military_contest, portable supplies. Service admission intentionally rejects all nonempty records. Complete actual authorized adult enlistment, equipment, exclusive training/duty, rations, ten earned grades, demobilization, real war consequences. | Actual organization/equipment/ration/labor evidence, shared damage/death, command vacancies, no guaranteed victories. |
| D06 | D04,D05 | PARTIAL | Social conflict: local_conflict_runtime is narrow late water encounter. General disputes, actual peaceful choices, resource handoff, retreat, relationship consequences and separate war authority incomplete. | Actual consequences from qualified local exposure, rare contextual dice, replay and no duplicate mortality. |
| D07 | D01,D03 | PARTIAL | Health/environment: disease, organic_pollution, manure_work, water_treatment, injury_runtime. Missing qualified burden-to-exposure link, broader fictional strain registry/continuity and remaining prevention pathways. | Local actual exposure and paid interventions, bounded fictional strain state, independent health and death reconciliation. |
| D08 | D04,D05,D07 | PARTIAL | World events: world_event_spectrum, world_event_spectrum_effects, exceptional_fall. Catastrophic families remain reserved, legacy meteor disabled. | Exactly one scheduled proposal evaluation, actual causal physical consequences, existing shared mortality, Eden exclusions, founder extinction recovery, immutable outcome evidence. Family-specific dependencies may be completed independently. |
| D09 | D02,D03,D07 | PARTIAL | Technology: discovery, technology_effects, technology_runtime_contract. Operational discovery graph is a subset of the design catalog. Complete agreed operational prerequisites, actual effects/costs and retirement/displacement; no calendar unlocks or invented blanket bonuses. | Each MVP technology has an actual owner, evidence for benefit/cost/loss, and explicit qualification state; planned non-MVP catalog entries deferred explicitly. |
| D10 | D01–D09 | PARTIAL | Persistence, auditing, observer: storage/lab_full_checkpoint, external archive, lab auditors. Verify worst-case bytes, exact identity, remaining receipt coverage, long-run archive recovery and live observer integration. | Corruption/refusal/restart evidence, no lifetime history retained in simulation RAM, bounded streaming readers, source-derived statistics. |
| D11 | D01–D10 | OPEN | Integrated release qualification. Freeze clean merged unified profile, choose explicit conflict parameters, three fresh matched 100-year seeds, then statistical calibration, 1,000/10,000-year runs, performance and device gate. | Exact merged revision, independent evidence and restart identity, owner-approved parameters, measured target capacity and firmware qualification. |

D01 is the first systemic engine priority; D02 production/ownership can be advanced in parallel where it does not require multiple concurrent workers. D07 health and D08 non-war catastrophe owners can likewise progress when their specific prerequisites are met. Do not wait for the entire military system to implement an independent environmental owner. Dependencies denote closure dependencies, not permission to stall independent work.

## Next action

D01 shared labor and scheduling: complete remaining fertilizer cargo ownership and physical workplace capacity; audit remaining evidence consumers. Physical reserve and lot capacity remain authoritative; the single active construction project veto is removed. Complete tool receipt consumer migration and qualify multiple active sites. Previous legacy compile regression repaired and unified syntax/golden horizon passed at cc8192d. Independent material site reservations and batched receipts replace global category slots. Livestock work now admits separate source tiles within the existing enclosure footprint; actual stock and herd caps remain, and integrated qualification is pending. Existing per-actor paid-time admission remains authoritative. The queue above contains remaining obligations only; retired slices and their outstanding qualification checks are recorded separately.

## Freeze conditions

No new balance tuning, new feature scope, or deployment until D01–D10 are reconciled to explicit evidence. A failed automated check is the next immediate blocker. A genuine unresolved design decision must be recorded with the affected contract, not replaced with an invented coefficient. D11 starts only after wiring/audit completion and owner authorization.
