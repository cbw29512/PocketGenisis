# Active MVP technical-debt register

Baseline inspected: `bab0f99f68c46f949aaa8783d3f8536174effefa`, PR #179, 2026-12-08.
Unified syntax and golden-horizon jobs passed at that exact head. Seven other workflows had passed; host test, terrain and renderer jobs were still running, and consolidated qualification was queued. This is a source/CI audit, not runtime certification. The historical checklist remains evidence; this register is the current execution index. No new features or new coefficients are authorized by this register.

## Remaining work only

**Active wiring blockers: 5 (D05, D06, D08–D10). Wired, qualification pending: D01–D04, D07 (bounded current MVP catalog). Release gate: 1 (D11).**
These counts describe top-level blockers, not a percentage or a count of source files. The list shrinks as blockers are removed; do not keep a completed row here with a checkmark. See [retired work and qualification ledger](MVP_TECH_DEBT_COMPLETED.md) for completed implementation slices, their evidence and final closure status.

## Status and closure rules

- OPEN: approved behavior has no actual owner or integration.
- PARTIAL: a functioning slice exists, but remaining listed obligations are not connected.
- WIRED: source, state, runtime, persistence and independent evidence are connected; exact-head CI and qualification are still necessary. Move a WIRED system out of the active coding queue into the pending qualification section of the ledger; do not mark it CLOSED. Owner direction 2026-12-08: complete wiring before initiating integrated year-scale runs. Reopen any discovered defect under its original ID.
- CLOSED: all specified exit evidence exists and is tied to a verified revision. Never close on compile success alone.
- **Remove as completed:** when a concrete implementation obligation is wired, remove that obligation from the active row and append it to the retired-work ledger as IMPLEMENTED / QUALIFICATION PENDING. When all exit evidence for an entire blocker exists, remove the entire row and move it to the CLOSED section of that ledger. Update counts and dependent references in the same commit. Preserve IDs and evidence; never delete history or renumber remaining work.
- **Reopen:** a regression or failed qualification returns the affected obligation to the active register under its original ID. Link the failed evidence. A retired implementation is not permission to ignore a regression.
- The wiring phase ends when there are zero active wiring obligations; D11 then owns the remaining integrated qualification checks. Final release requires zero unresolved blockers and the D11 exit evidence. No unresolved or unapproved deferred item may be hidden by moving it to the ledger.
- One work item owns each blocker. Keep its ID stable, name a concrete owner, update the current state and evidence when fixing it. A new issue discovered during an item becomes a linked blocker, not a silent expansion of the MVP.
- Prefer completion of the dependency chain in order below. Separate statistical configuration changes from deterministic conservation and wiring. Do not manually launch simulations until owner authorization.

## Ordered critical path

| ID | Depends on | State | Owner / remaining obligation | Exit evidence |
|---|---|---|---|---|
| D05 | D01,D02,D03,D04 | OPEN | Military: military_service, military_contest, portable supplies. Service admission intentionally rejects all nonempty records. Complete actual authorized adult enlistment, equipment, exclusive training/duty, rations, ten earned grades, demobilization, real war consequences. Equipment profiles now reference existing technology catalog capability IDs and transitive local production prerequisites, with separate verified delivered finished asset path and mandatory real input/labor/asset/operation gates. Design validation and historical calibration references added. Shared civilian project/paid-work admission excludes active service; the late service labor adapter consumes the existing exclusive project claim only after the actual duty callback succeeds. Combined lifetime civilian/military paid ticks are bounded by adult elapsed time, with same-tick refusal even on demobilization; controlled fixture added. Duty readiness now checks actual unexpired carried food and sourced water using the existing portable inventory; controlled fixture obtains both via physical stock debits and checks that duty never grants a second meal. Council transitions stage and validate individual and aggregate exclusive authority before mutation (invalid succession rollback regression fixture). Shared physical potable-source predicate now gates both direct drinking and carried collection; raw ocean/river stock cannot be issued as a military ration. Shared civilian qualification also rejects active service, including standing workplace eligibility, not only paid tasks. An explicit term-bound seeded military mandate transaction now records approval and refusal, with revocation and current-term identity validation; exact-head qualification pending. Automatic mandate scheduling, equipment production, field ration delivery and canonical service admission remain fail-closed. Actual equipment production is next: reuse existing paid material work, stock custody and local retained technology; the abstract military catalog is not an operational producer and must not grant assets. No unmeasured manufacturing coefficients are enabled. No calendar unlocks or weapon fabrication specifications. | Actual organization/equipment/ration/labor evidence, shared damage/death, command vacancies, no guaranteed victories. |
| D06 | D04,D05 | PARTIAL | Social conflict: local_conflict_runtime is narrow late water encounter. Unified late conflict now commits actual retreat and mutually negotiated yielding through existing land movement; the responder uses the existing personality choice stream, the lesser-need participant yields a real action, no artificial injury or late water consumption occurs. Peaceful move identity and destination are reserved and audited, and combined event namespace validation repaired. Exact-head qualification pending. Unified scheduled pair selection and projected observation now cover food and water with distinct physical resource keys, preserving disjoint individuals. Mutual food negotiation commits one actual meal through existing consumption/need relief after yielding, with exact debit and hunger evidence; late water remains unchanged to preserve D07 exposure chronology. The actual late encounter availability now checks nearby completed accessible food reserves and real unexpired batches before natural resource search; expired, unfinished and Eden stock cannot suppress a confrontation. Exact-head qualification pending. Negotiated potable handoff now transfers a real final portion into portable custody, with actual collection provenance and normal later drinking; pending qualification. Remaining: contextual double-D1000 gates, relationship consequences, general non-resource contacts, two-sided exchange, separate military/war authority. Exact-head qualification pending. | Actual consequences from qualified local exposure, rare contextual dice, replay and no duplicate mortality. |
| D08 | D04,D05,D07 | PARTIAL | World events: world_event_spectrum, world_event_spectrum_effects, exceptional_fall. Asteroid threat now invokes the existing local radius-two/half-stock impact transaction once at the deterministic annual proposal tick, excluding Eden, without meteoritic reward. Actual aggregate debits are recorded and cross-checked against seeded physical event identity. The bounded footprint now exports each actual before/after stock value, including unchanged Eden; offline replay checks clipped geometry, founder boundary, half-stock rounding, and aggregate totals. Required segment evidence and versioned impact policy updated; exact-head qualification pending. World-shattering asteroid now applies the owner-specified fictional 990/1000 eligible mortality gate once per living mortal at the evaluated annual tick, through shared late hazard/archive mortality; protected citizens receive no draw. Research holders reconcile and normal downstream founder recovery, housing, wound and workplace owners see actual deaths. Seeded per-Pixel outcome evidence reconciles exact disaster fatalities with archive; focused fixture added. Disaster mortality now runs between ordinary mortality and delivery, so no newborn or parenthood receipt is invalidated by the global event after delivery. Independent cohort replay checks every eligible and protected identity against actual lifecycle and starting sample rows, rejecting omitted survivors. Demographic audit recognizes active disaster mortality, reconciles it to seeded evidence and accepts the current conflict receipt version. Actual seeded full-cohort extinction and real Garden recovery boundary fixture added; expanded multi-tile sanctuary refusal before mutation added. Exact-head qualification pending. Direct unprotected world-shattering asteroid survivors now use the shared personality D100 development law, with a distinct source identity, severity derived from the existing 990-face exposure, pre-delivery ordering, shared receipts and independent replay. Exact-head qualification pending. Same-tick parenthood followed by actual late accident/conflict death now reconciles archived traits and ordered receipts instead of incorrectly excluding the deceased parent. Exact-head qualification pending. All asteroid severity tiers now invoke the shared physical food/wood stock debit at actual execution: threat keeps the original local diamond, severe uses the selected existing climate region, world-shattering covers the entire map except Eden. Reuse the existing 50% stock-loss rule as an explicitly provisional fictional mapping, not an empirical impact estimate. Actual full footprint and before/after receipts independently replay; exact-head qualification pending. The same actual footprint now damages completed shelter fabric through the conserved condition owner and removes rooted wildlife forage through the existing stock-clearing ledger, before normal housing and responsibility reconciliation. No direct animal casualties or automatic repair; future wildlife feeding and shelter service see actual damaged stocks. Version 6 exact footprint and building receipt audit added; qualification pending. Four previously reserved catastrophe families now route partial one-year adverse production/recruitment effects through the existing annual rate cache: supervolcano, climate, famine, ecology. Unified annual policy v4 replaces the legacy conditional D1000 with a D10 on every non-neutral face. Catastrophic faces 1–10 use that D10 as activation: 1–9 Chronicle-only (no physical modifier), 10 rolls one independent severity D10. All other non-neutral faces use the first D10 directly as magnitude. Neutral faces 101–900 remain unchanged. The 2,890 complete dice paths include 90 narrative-only catastrophe paths, 100 activated catastrophe paths, 1,900 other non-neutral face/magnitude paths, and 800 neutral faces. Existing physical asteroid effects scale from 5% to 50% stock/fabric loss, local 1–4, regional 5–9, global 10. The existing fictional 990/1000 exposed-mortal mortality target applies only to an activated asteroid at severity 10. Mapped non-neutral rate effects scale signed deviations from baseline by 1–10 percentage points (prior 5-point deviation is level 5). These are provisional game-balance mappings, not empirical data. Unimplemented catastrophe families remain explicitly reserved when activated; neither activation nor magnitude invents their effects. Both D10 draws and actual effect status are independently replayed; checkpoint and impact policy identities are versioned. Exact-head qualification pending. Remaining: other building types without condition owners, direct wildlife and temperature consequences, severe exposure/injury policy, full catastrophe severity calibration, complete disease cohort/outcome evidence, war activation, geological injury, and civilization governance beyond the currently wired local cooperative authority; exact-head qualification pending. No local stock loss is claimed as global disaster closure. Legacy face-1000 meteor remains disabled. Unified annual policy v5 preserves all owner-approved D1000/D10 activation and magnitude rules. Six dust-cloud faces now reuse the existing drought food/water renewal rate pair; Golden Harvest face 990 reuses natural-food renewal. Actual signed 1–10 point magnitudes reach the existing production owner. This is a partial natural-production effect, not a claim of direct field yield, atmospheric dust, or actual historical calibration. Chronicle and year-end summary now share the same proposal-status function: show-only events never report active production and world-shattering mortality takes precedence over stock-only status. Independent replay and observer distinguish v5 from v4, with actual owner fixtures and false-receipt rejection. Exact-head qualification pending. | Exactly one scheduled proposal evaluation, actual causal physical consequences, existing shared mortality, Eden exclusions, founder extinction recovery, immutable outcome evidence. Family-specific dependencies may be completed independently. |
| D09 | D02,D03,D07 | PARTIAL | Technology: discovery, technology_effects, technology_runtime_contract. Operational discovery graph is a subset of the design catalog. Complete agreed operational prerequisites, actual effects/costs and retirement/displacement; where a new technology actually eliminates an occupation, its authoritative producer must supply comparable local pre/post labor demand, fully deployed replacement capacity and confirmed permanent closure to D03's shared replacement guard, invoke the guard against the affected actual primary occupation, and independently reconcile the resulting displacement and paid re-entry receipts. This is the former D03 residual and remains mandatory here; no new technology is authorized simply to satisfy the gate. Stone tools already replace individual construction actions after actual material and crafting costs, not the builder profession. Unified food preservation now changes actual paid fresh-batch deadlines with the existing ordinary 10 bp/level rule, independently checks the recorded deadline, and preserves earlier expiry on knowledge loss. Second-store paid deposit and actual codec regression now exercise the same level-five deadline, and the isolated 100 bp storage profile cannot override unified research complexity. Exact-head qualification pending; not whole-occupation replacement. No calendar unlocks or invented blanket bonuses. | Each MVP technology has an actual owner, evidence for benefit/cost/loss, and explicit qualification state; planned non-MVP catalog entries deferred explicitly. |
| D10 | D01–D09 | PARTIAL | Persistence, auditing, observer: storage/lab_full_checkpoint, external archive, lab auditors. Verify worst-case bytes, exact identity, remaining receipt coverage, long-run archive recovery and live observer integration. Current hazard version admission is now shared by demographic and individual lifetime readers, and mandatory hazard tables can be queried with exact actor/other-party links; pending qualification. Food batch expiry now compacts the due prefix once; food stock validation refuses unsigned-overflow forgeries; new deadline policy is profile-bound. Exact-head qualification pending. Disaster archive/cohort audit now shares one population-history scan and refuses duplicate same-category lifecycle identities; exact-head qualification pending. | Corruption/refusal/restart evidence, no lifetime history retained in simulation RAM, bounded streaming readers, source-derived statistics. |
| D11 | D01–D10 | OPEN | Integrated release qualification. Freeze clean merged unified profile, choose explicit conflict parameters, three fresh matched 100-year seeds, then statistical calibration, 1,000/10,000-year runs, performance and device gate. | Exact merged revision, independent evidence and restart identity, owner-approved parameters, measured target capacity and firmware qualification. |

D01–D04 and D07 are WIRED for the existing bounded MVP catalog (two existing fictional strains, actual pollution and paid prevention, inherited resistance, illness, immunity and mortality episode replay); integrated qualification is tracked in the ledger and D11. D05 is the first active coding blocker. D04 supplies stable local organization identities, actual member/authority lookup, succession, conserved bilateral trade and term-bound reciprocal compacts. Military alliances, combat authority and war declarations remain active D05/D06 obligations; no invented alliance or war is inferred from trade. Actual whole-occupation technology supersession remains an active D09 producer/consumer integration obligation, not a deferred feature or a second D03 count. Reopen D03 if the career boundary fails qualification or cannot consume the actual D09 producer.

## Next action

D05/D06: use the existing actual local authority, exclusive citizen affiliation and paid-work/resource owners to admit real service, equipment, rations and training, then connect the same military authority to shared conflict and mortality. Military alliances and war declarations remain in these active linked obligations. D09 owns the actual superseding-technology producer and its invocation of D03's replacement guard; no duplicate blocker. D11 owns statistical calibration and integrated qualification. Reopen an original ID on actual defects. Do not manually start year-scale simulations while wiring remains incomplete.

D01 exit: the existing housing and field expansion admission now measures marginal reachable resident coverage, including funded sites; one resident contributes at most one place per facility family. The existing per-field planning capacity and eight-tile locality are retained. The bounded catalog, paid construction, individual work and per-site evidence paths are connected. Integrated qualification (including exact-head defects, capacity measurements and simultaneous work evidence) remains D11-owned, and a discovered defect reopens D01.
 
### Prior D01 implementation record

D01 shared labor and scheduling: complete physical workplace capacity and audit remaining evidence consumers. Uncapped local food demand is now distinct from the capped refill target; reserve deposits, assisted meals, portable-food decisions and drying admission share physical land/Eden endpoint checks. The live reserve transaction path now delegates to explicit site-local demand, access, deposit, withdrawal and portable-food functions, with existing singleton adapters and a two-ledger isolation fixture. Versioned food work receipts now distinguish actual receiving reserve identity from the paid workplace (including campfire drying), and the independent economic auditor checks completed building identity and physical locality. D01.r reopened for the signed/unsigned test comparison reported by Host core run 48119443912 and Farm career binding run 48119443940 at 1d32e3d; comparison repaired without relaxing compiler flags, exact-head requalification pending. The first extra physical store slot is now enabled in the unified profile, with independent paid construction, demand, stock, expiry, work claims, managers, checkpoint fields and aggregate observer accounting. The existing food council now identifies its actual chair-owned reserve across stores; reciprocal barter uses the real selected destination and its manager. Existing single institutional service-per-tick limits remain. Storage admission and refill now share bounded maximum-flow coverage allocation across four independently owned store slots (reusing the existing field expansion catalog size); funded projects count for planning only, not usable stock. Owner accepted existing capacity as sufficient for MVP (2026-12-08); four physical stores remain the explicit bounded catalog. All eleven workflows passed at 2ae2cb5, including the unified physical expansion fixture. Per-store boundary evidence now checks each physical identity, conserved local stock, paid deposits and drying fuel, segment continuity and aggregate service totals. Exact-head qualification remains pending for this evidence change; no claim of unbounded capacity. The controlled fixture compile failure at f8be5e4 (sparse research const read) is repaired via the existing reserve_annual owner; requalification pending. All eleven workflows passed at 11df84c before this expansion; unified syntax and golden horizon passed at ccccf91. The unified CI job now executes a controlled paid construction/deposit/codec fixture rather than relying on a legacy-only fixture or a statistical simulation. Physical reserve and lot capacity remain authoritative; the single active construction project veto is removed. Concurrent tool receipts now reconcile independently to lifecycle events and physical per-site tool/work snapshots, with required files, versioned evidence and replay across committed segments; exact-head qualification pending. Qualify multiple active sites. Previous legacy compile regression repaired and unified syntax/golden horizon passed at cc8192d. Independent material site reservations and batched receipts replace global category slots. Prepared hide and cordage now support one location per physical tile; raw lots and material work scratch use the active mortal capacity instead of 64. Existing local debit and per-tile exclusive admission are unchanged. The ecology codec version, profile metadata and independent capacity checks are updated; 65-location controlled fixture wired into unified CI. Exact-head qualification pending; adjacent prepared-material handoffs now use actual paid workers, complementary local stocks, real clothing demand, physical accessibility and independent location replay; wider route/cargo transport and repair remain outstanding. No new recipes or coefficients. Livestock work now admits separate source tiles within the existing enclosure footprint; actual stock and herd caps remain. All eleven automatic workflows passed at e32bae3. Enclosure operating benefits/costs follow the common building contract (owner direction 2026-12-08): completed accessible site, actual herd/stock/work, food and water debit, habitat displacement, manure and shortage mortality; no new probability modifiers. Shared readiness now gates feeding/work/fertilizer collection, including river/Eden rejection. Independent paid enclosure slots now reuse the field catalog count and existing eight-tile workplace locality; each has its own herd, fodder, manager, manure stock and independent feed remainder. Local collection and aggregate observers/checkpoints are wired, with per-site receipt/stock reconciliation. Exact-head qualification pending; no claim of unlimited catalog capacity. Fertilizer cargo now admits one load per active mortal rather than 64 globally; existing four-unit individual carry limit, stock debits and death-local conservation remain. Death reconciliation aggregates same-tile loss and compacts sorted owners once. Capacity is bound to the active population profile in checkpoint and independent auditor metadata; exact-head qualification pending. Individual fertilizer cargo now replaces the global lease; all eleven automatic workflows passed at 33648d8. Independent lifetime cargo replay checks each owner across segment boundaries; death-drop receipts now reconcile actual archive coordinates, local burden increments, lifetime loss and cargo snapshots. Death-drop batches now preflight every archive location, aggregate local burden and lifetime loss before mutating any cargo or emitting receipts; the component fixture covers failed batch rollback and same-tile drops. Exact-head qualification remains pending. Existing per-actor paid-time admission remains authoritative. The queue above contains remaining obligations only; retired slices and their outstanding qualification checks are recorded separately.

## Freeze conditions

No new balance tuning, new feature scope, or deployment until D01–D10 are reconciled to explicit evidence. A failed automated check is the next immediate blocker. A genuine unresolved design decision must be recorded with the affected contract, not replaced with an invented coefficient. D11 starts only after wiring/audit completion and owner authorization.

### Exact-head CI coverage

MVP register and completed-ledger changes trigger every path-filtered workflow in the eleven-workflow integration gate. This repairs missing exact-head checks on narrow debt-repair PRs; tests, required conclusions and non-MVP path filters are unchanged. A new head is needed once for this coverage repair. No workflow is counted as passed merely because its path filter omitted it.

### Unified qualification correction

The existing A–L matched-seed workflow does not run the unified MVP flag. Preserve its legacy comparisons; use the separate opt-in `lab/run_unified_qualification.sh` for the actual unified profile after wiring is complete. It refuses missing conflict coefficients and existing output, records exact source/flags, resumes and reopens a fresh run, then invokes independent audits. It is not itself a readiness certificate. D08/D10: the pre-delivery disaster phase can kill a worker before occupational assessment; the shared accident runtime, writer and independent auditor now admit only the verified earlier archive cause 11 in this versioned profile, retaining the actual completed task. D09: actual construction tool transactions are separately reported as observed coverage, not a qualified technology. The other runtime technology entries and matched loss/recovery evidence remain open.


### Cross-system D10 magnitude contract

Universal conditional magnitude contract (owner approved): when a qualifying D1000/D100 event occurrence is established, draw a D10 only where intensity is meaningful; a blocked or failed occurrence consumes no magnitude dice. Existing annual event selection reuses this shared helper without changing its rolls. Unified occupational accident v4 preserves the original D1000 occurrence threshold and conditional damage distribution by rolling D10 severity and D100 within-tier detail, composing the original 0–999 damage coordinate. Existing injury, recovery, archive, paid work and fatality owners remain authoritative. Explicit severity/detail receipt fields, independent seeded replay, cancellation guards and versioned checkpoint identity added; exact-head qualification pending. Other sources retain their existing qualified dice until each owner is reconciled; no invented injuries or probability changes.


### Conditional wildlife attack magnitude

Unified predator policy v2 uses the same D10/D100 magnitude helper as work accidents, only after an actual landed attack. Existing wilderness encounter, attack, escape, damage ranges, wound and mortality owners retained; escaped/avoided attacks consume no damage dice. Existing isolated comparison remains v1. Explicit dice and independent replay, qualified version identity and real seeded fixtures added. Exact-head qualification pending.


### Conditional personal conflict magnitude

Unified local conflict v4 reuses the conditional D10/D100 injury magnitude only after mutual confrontation and a successful existing D1000 escalation gate. Retreat, negotiation, failed disputes and failed escalation consume no injury dice; physical damage ranges, wound recovery, shared archive and food/retreat ownership are unchanged. Explicit dice fields and independent seeded replay, versioned runtime identity and all-ten-level fixture added. Wildlife fixture now samples small and large groups so avoidance is actually reachable under existing probabilities. No new combat rates or damage ranges. Exact-head qualification pending.


### Conditional disease episode magnitude

Unified fictional disease episode v2 draws a stable D10 on successful infection identity (seed, Pixel, strain, onset), in a separate deterministic domain. Existing duration and countdown recover the same episode after restart without a new Citizen field; existing infection and immunity rolls are unchanged. Provisional pulse-damage curve spans 10–190% of the existing base, rounded to HP, preserving mean base damage across ten faces for both current strains. Existing nutrition stress, mortality and immunity owners remain authoritative. Actual infection and every illness damage pulse carry independent replay evidence; missing or tampered severity/damage is refused. Checkpoint identity and required evidence updated. The owner explicitly accepts fictional disease names and mechanics, including Black Death and Great Influenza; no historical model is required. Actual annual outbreak activation and population severity mappings remain to be wired. IMPLEMENTED / QUALIFICATION PENDING.


### D08 annual disease activation

Unified annual policy v6 connects activated fictional Black Death (face 4, existing strain 0) and Great Influenza (face 5, existing strain 1) to the authoritative disease owner at the first 60-tick pulse on or after the annual date. Activation 1–9 never admits exposure. At severity 1, select at most one susceptible candidate by isolated seeded rank; at 2–10, assess each eligible susceptible mortal once with the existing single-source disease probability scaled by 10–100% according to event severity. Exclude existing illness, immunity, protected founders/children and Eden. Real successful exposures create ordinary infection episodes with independent individual D10 severity; no invented mass deaths, forced infection or immunity. Chronicle status mapped_disease means an admitted opportunity, not confirmed cases. Audit ties every exposure to the seeded event date, family, magnitude, resistance and actual infection receipts; it does not yet independently prove complete eligible cohort coverage or confirm population mortality targets. Existing ordinary transmission can still spread a severity-one event. Provisional balance; exact-head qualification pending. D08 remains open for severity calibration and remaining catastrophe owners.


### D08 geological physical consequence integration

Unified annual policy v7 / impact v8 routes activated Geological Catastrophe (face 8) through the existing deterministic physical stock/fabric owner. All ten severities use the already approved provisional 5–50% loss curve and local (1–4), regional (5–9), global (10) footprints. Food, wood, rooted forage and completed hut condition are actual conserved debits; Eden remains excluded; subsequent resource competition and housing see real changes. Show-only activation never admits damage. Geological events never inherit the asteroid-specific mortality gate, and no legacy meteoritic reward is granted. The annual face remains the canonical event identity. Independent exact-footprint replay and observer distinguish v7/v8 from earlier laws; real seeded transaction fixtures cover both families at all ten levels, environmental damage, single execution and protected tiles. Direct geological injuries and other building-condition owners remain open. IMPLEMENTED / QUALIFICATION PENDING.


### D08 civilization collapse — actual institutional authority

Unified annual policy v8 admits activated Civilization Collapse (face 10) to the existing food-council jurisdiction, coordinated-work, local authority and trade-admission owners. Show-only events cannot suppress authority. At D10 levels 1–9 a seeded Manhattan footprint grows by the existing radius-two unit per level; level 10 covers the map. The provisional one-year interval uses the existing annual event calendar and derived cache, including across year/checkpoint boundaries. Affected local council offices become vacant through the existing atomic transition; affected authority cannot authorize work or trade even before final reconciliation. Physical stores, jobs, people, earned skills, stock, polity identity and historical trade receipts are not erased. Eligible staffed councils can reform normally when the window expires; the same chair terms may again satisfy existing compact admission. No unsupported national sovereignty, military defeat, migration or deaths are invented. Chronicle distinguishes mapped_collapse from rate and show-only entries. Independent seeded audit checks actual completed store locations and all council frames, including activation and expiry even when transitions are omitted. Controlled real-council fixture exercises closure, restart-derived rollover, refusal of stale authority, reformation and preserved history. This is partial institutional collapse, not full civilization-level governance. IMPLEMENTED / QUALIFICATION PENDING.


### D08 — authority expiry, event catalog and forest renewal

Unified annual policy v9 fixes expired bilateral compacts: even when the same people return to office, a historic exchange cannot authorize a new term. Existing trade receipts and resource accounting remain intact. Actual coordinated-work and bilateral barter receipts now undergo an independent seeded collapse-window check, including activation tick and either affected store, not merely end-of-tick council snapshots. Six adverse forest-fire faces reuse the actual wood-renewal owner with the existing D10 signed 1–10 percentage-point reduction; this is a provisional regrowth effect, not a direct fire-destruction simulation. The annual catalog now correctly marks the already connected asteroid, geological and disease families as mapped candidates rather than reserved; no continuous rate, forced outcome or false casualty is assigned to them. Exact-head qualification pending. Great Conqueror remains fail-closed pending D05 authorized service/equipment/ration owners.


### D08 — complete annual disease exposure cohort evidence

D08 annual disease episode evidence v3 now emits the complete actual mortal roster at the post-ordinary disease, pre-annual-exposure phase, including ineligible/dead slots, with existing strain state, resistance, health and position. No disease probabilities changed. Independent replay derives the scheduled pulse even with no emitted events, reconciles all candidate IDs against prior lifecycle state, checks illness/immunity/resistance, Eden and founder-child protection, independently ranks severity-one eligible actors and matches the exact selected exposure draw set. Omitted cohorts, omitted/protected/wrong-rank exposures and forged candidate state are refused; prior v1/v2 readers retained. Candidate locations and non-disease health at this phase are actual producer receipts rather than independently reconstructed movement/health. Existing fixed per-pulse evidence capacity expanded for worst-case cohort and onset receipts; versioned episode identity rejects old resumes. Controlled seeded replay fixture added, exact-head qualification pending. Population mortality calibration remains open; D05 still owns real Great Conqueror execution.


### D06 — physical negotiated potable handoff

Unified local conflict v5 connects the remaining late potable handoff to actual existing portable-water custody. Mutual negotiated yield spends the existing withdrawal movement; the recipient collects exactly the final local potable portion, records its original tile/burden through the existing pollution collection owner, and uses a real gather action. The late phase does not grant hydration or record a drink after disease processing. The ordinary next survival phase consumes the carried portion and records its actual exposure, preserving conservation and the existing pending-water schema. New receipt fields and independent streaming join require the exact final-unit collection; missing, duplicate or misattributed custody is refused. Existing conflict frequency, personality and injury laws unchanged. Controlled actual transaction and reader corruption fixtures added; exact-head qualification pending. General social encounters, relationship history, contextual gate inputs and two-sided physical exchange remain open.


### Batched integration reconciliation — D09 / D10

Batched D09/D10 integration: reconcile the useful second-store codec coverage from independent PR #186 with the already implemented unified 10 bp benefit / 5 bp penalty rule (do not enable the isolated 100 bp storage experiment). A real paid level-five deposit must retain its 241-tick expiry through the actual infrastructure codec; old batches are unaffected. Reconcile the shared hazard version registry approach from independent PR #188 with the newer current predator v2, accident v4, conflict v5 and impact v8; physical-only impact v1/v2 cannot claim a disaster fatality. Shared readers reject unsupported policy versions and inactive death owners; lifetime pages expose actual wildlife, work accident, conflict and disaster records, requiring a declared header in every applicable segment. Both conflict participant IDs are actual attribution links. No new game rules. Exact-head qualification pending. Do not count a top-level blocker as cleared based on these changes. D05 still has no actual military equipment producer or explicit service mandate; enlistment remains fail-closed.


### Batch reconciliation — D05 / D06 / D10

Batch reconciliation after PRs #187 and #189 merged into lab/full-engine: carry their exact qualified workplace and individual evidence changes into PR #185 with both parents preserved. Mandatory active hazard tables use the same manifest-owner required-header checks as food, retirement and pollution, not duplicate reader policy. D05 duty credit stages and validates the prospective service/civilian adult-time ledger before invoking any physical duty callback, refusing invalid occupation, future service origin, or corrupted/overflowing action histories without spending resources. The existing physical source predicate is now shared by search, gathering and drinking; controlled D06 fixtures establish actual land instead of depending on arbitrary founding terrain. No military authorization or equipment is fabricated. Canonical service remains closed until those owners are implemented. Exact-head qualification pending.


### D05 — actual recruitment candidate preflight

D05 recruitment preflight now derives actual local resident membership and revalidates current staffed council authority, explicit health/strength/inclination thresholds, adulthood, Eden exclusion, service/career ledger validity, and unspent labor. Existing occupied civilian positions are conservatively excluded until a real replacement policy is implemented. Strength uses the existing age/condition capability; inclination stays separate. A bounded actual census supports strongest-first selection with inclination and stable-ID ties. Ration readiness is reported from the existing portable ledger, not granted. This read-only assessment is not consent, enlistment, military authority, equipment manufacture, or an operating military scheduler. Thresholds in the controlled fixture are not production coefficients. The current runtime admission stays closed. Exact-head qualification pending.

D05 recruitment qualification correction: first controlled fixture failed because its hut had an ancient completion date and the actual condition owner aged it to ruin. Use a recently completed physical hut, assert its usable condition before real housing admission, and retain the production housing rules unchanged. Add rejection of missing threshold and unrelated council. New exact-head qualification pending; do not mark D05 closed.


### D05 — actual council military authorization transaction

D05 military authority transaction: one explicit, seeded D1000 decision per actual staffed council term. A configured threshold is required and certainty is rejected. Both outcomes persist; an approved mandate is revoked on jurisdiction or leadership change and cannot reactivate merely because the chair returns. The existing council record owns the last decision, with exact seeded replay and versioned economy serialization. No runtime automatic vote, soldier creation, consent by individual recruits, equipment, or military engagement is enabled. One-decision-per-term is a provisional governance constraint; no production probability was chosen. Controlled fixtures exercise actual local office, duplicate denial, revocation and field serialization. Full historical vote evidence and actual scheduling/enlistment remain open.

### D05 — bounded finished equipment custody

A single unified economy finished-stock owner and versioned field codec
now carry unique primitive/protective asset identity, production
provenance, location and condition. Controlled completion/refusal and
corruption fixtures added. Nonempty canonical admission intentionally
remains closed: actual qualified production and material/labor
conservation, asset assignment, retirement and maintenance still require
integration. No completed blocker or real equipment production claimed.

D05 custody correction: equipment completion no longer trusts a callback
to account for labor. Reuse the actual paid material-processor role and
exclusive project claim, with preflight of the combined adult-time
ledger and occupational exposure. Controlled rejection and same-tick
reuse fixtures added; canonical admission remains closed pending real
inputs, authority and capability owners. Exact-head qualification pending.

D05 Batch A: controlled protective inventory assembly now connects real local
prepared stock, existing tool wear, retained prerequisite knowledge, live
government authorization, exclusive paid labor and finished custody.
Civilian and protective material consumption are separately conserved and
serialized; no default cost or condition was selected. The actual protective
discovery capability, canonical production admission, independent material
evidence and runtime scheduling remain open. Exact-head qualification pending.

D05 Batch A statistical extension: controlled protective assembly uses the
existing signed D1000 exposure calculation and a deterministic actor/tick/
organization manufacturing stream. Failed paid attempts wear the shared
implement and do not produce assets; the controlled failure retains materials
pending an explicit scrap policy. Successful and failed attempts are separately
counted, the last decision is serialized and replayable, and same-tick
rerolls are refused by the shared labor owner. No production baseline,
modifier coefficients, scrap rate or runtime activation was selected.
Actual discovery admission, scheduler and independent longitudinal evidence
remain open. Exact-head qualification pending.

D05 Batch A: cumulative manufacturing probability exposure now uses the
same integer PPM representation as annual research, recording paid attempts,
successes and summed effective probability separately. The integrated
boundary reconciles material consumption counts against paid production
outcomes and finished custody; codec and controlled corruption fixtures
updated. No calibration coefficient selected, no canonical production
activation. Exact-head qualification pending. Failed-attempt material
scrap policy and the existing research-difficulty proposal selection
remain explicit unresolved policy decisions, not invented measurements.

D05 Batch A: owner-approved secondary D10 manufacturing failure law wired
to the controlled transaction. Failed work consumes paid time and implement
condition, then an independently seeded D10 selects an explicitly supplied
nondecreasing discard fraction (zero through total loss). Recovered input
stays in its actual local lot; discarded prepared and binding stock is
recorded separately from successful assembly. All ten faces have controlled
physical conservation fixtures, replay checks, histogram and checkpoint
fields. No default loss table, manufacturing baseline, material recipe or
canonical activation was selected. Exact-head qualification pending.

D05 Batch B: controlled equipment custody connects the existing live service
book, authorized local institution and finished asset ledger. Exclusive
per-kind issue requires physical colocation and current mandate; custody
follows the living holder and validates stable identity, affiliation and
service dates using bounded transient live slots. Demobilization stages
the actual service transition and returns the same asset at the holder's
actual location without refunding work or supplies. Economy serialization
and cross-owner validation updated. Death salvage, statistical enlistment,
primitive production qualification, wear and scheduling remain open.
No nonempty canonical service/stock is enabled. Exact-head qualification
pending.

D05 Batch B/C: controlled statistical enlistment now uses the existing
resident assessment, government mandate, real local finished primitive
asset and actual unexpired ration holdings. Consent/refusal is a seeded
D1000 decision stored in the Pixel service book; successful admission
atomically assigns the existing asset and excludes civilian labor. The
shared duty action now consumes real assigned equipment condition and
retires exhausted assets while preserving ordinary ration custody.
Biological and economy codecs versioned; controlled admission/refusal,
same-term retry, duty and exhausted-equipment fixtures added.
No default odds or wear rates; primitive manufacturing, independent
longitudinal consent evidence, death salvage and canonical scheduling
remain open. Exact-head qualification pending.

D05 Batch C: actual completed training now supports individual D100 merit
reviews with explicit minimum training/duty and review interval, current
authority, supplies and assigned equipment. Failed reviews are persisted
and same-tick retries refused. Command grades remain blocked pending
actual appointment/vacancy owners. Shared finalization now reconciles
equipment after mortality: only a current-tick real archived service
death can release missing custody; accessible equipment remains at its
actual location and inaccessible stock retires. Controlled death and
review fixtures and versioned biology fields added. No baseline odds
or review cadence selected; canonical military activation remains closed.
Exact-head qualification pending.

D05 lifecycle batch: a bounded, explicitly configured D100 individual
departure review records both remaining and desertion. It works without
a supply or mandate prerequisite (shortage or authority loss may influence
the configured chance); it uses the shared action claim, preserves service
history and releases actual equipment at the departure location under a
controlled abandonment policy. No guaranteed or automatic desertion.
Current mandate revocation continues to stop duty and new issue through
their existing authority gates. Biology codec and fixtures updated;
corrected the death-fixture archive namespace reported by CI.
Automatic departure cadence, equipment salvage policy and real command
appointment/war scheduling remain open. Exact-head qualification pending.

D05 command batch: a derived census of actual trained, supplied, equipped
service members supports explicitly configured command-grade D100 reviews.
Current appointment is stored separately from earned grade, tied to live
mandate term/serial/chair and a real subordinate minimum; one vacancy per
grade per polity is provisional. Finalization revokes an appointment on
authority or readiness loss, while death/demobilization/desertion clear
current appointment and preserve earned grade. Controlled roster and
authority-loss fixtures and versioned citizen fields added. No command
size, review coefficients or tactical strengths chosen. Canonical
activation and actual war scheduling remain closed. Exact-head qualification pending.

D05 strategic proposal batch: actual trained, equipped and supplied roster
snapshots count unique individuals and their current condition/protection
and ration holdings. Distinct real governments, current initiating
mandate, no active reciprocal compact, and explicit noncertain D1000
decision are required. Directional pair state records both decisions,
refuses same-term retries and persists through the economy codec.
The count-only contest preview is controlled, not calibrated strength or
applied war; escalation evidence, actual strength policy, casualties,
economic effects and append-only historical participation remain open.
Canonical strategic admission stays closed. Exact-head qualification pending.

D05 strategic evidence repair: CI correctly refused the controlled war
proposal while a real reciprocal compact was active. The fixture now
asserts that refusal, then uses a real target council vacancy and new
term before proposing. Strategic decisions persist in an append-only
bounded history with validated sequential IDs, pair and term replay,
and a reconstructed latest-decision cache. Allocation/capacity failure
refuses the transaction rather than dropping evidence. The economy codec
round-trips history and rejects missing or conflicting entries. This is
proposal history, not applied war or casualty history; long-run archive
rotation and consequence integration remain open. Exact-head qualification pending.

D05 paid strategic deployment: fresh same-tick approval and actual current
governments/mandate gate an atomic committed roster. Shared military
labor preflight excludes unavailable or already reserved actors;
both sides pay real duty time and condition using the existing equipment
debit owner. Explicit bounded strength coefficients consume actual
headcount and condition; the existing D1000 contest is reused. Each
deployment persists actual participant IDs, rank, asset, condition debit,
ration holdings, strength inputs and replayable result. No repeat
deployment for the same proposal. Controlled regression and checkpoint
fields added. This records paid deployment and contest only, not applied
war casualties, maiming, political changes or additional ration relief.
Coefficients, additional capability inputs, archival rotation and actual
war consequences remain open; canonical activation is closed.
Exact-head qualification pending.

D05 consequence batch: controlled paid deployments now admit actual
participant effects with explicit noncertain side policies and existing
D1000/D10 recovery severity convention. Shared injury, archive,
demobilization/desertion and equipment owners apply effects to the same
Pixel IDs. Staged event-local copies avoid mutating live state on
preflight failure; existing injury evidence is buffered and a failed
publication faults the runtime. Outcome rows persist and replay; duplicate
application is refused. No historical loss or damage calibration selected.
Automatic scheduling, permanent impairment semantics, economic/political
effects and long-run archive rotation remain open. Canonical admission
remains closed. Exact-head qualification pending.

D05 lasting impairment: a shared physical-function record belongs to
the actual Citizen, not military rank or natal potential. An explicitly
configured severity row may admit lasting loss only on a surviving
attributed injury; the same wound owner controls temporary health
and recovery. Physical strength/endurance consumers use the shared
effective-score modifier while intelligence, original potential and
service history remain intact. Stable event identity, observed-tick
validation, Citizen codec and consequence replay added. Loss rows
and additive capped percentage law are provisional, not historical
calibration. Canonical admission remains closed until history provenance
and scheduling are completed. Exact-head qualification pending.

D05 economic reconciliation: paid deployment receipts now bind actual
before/after service duty counters; per-side reporting derives exclusive
paid actions, physical condition debits, exhausted assets, mutually
exclusive outcomes, and carried portions made inaccessible by actual
death. Carried supplies are not falsely counted as consumed, nor are
unobserved civilian yields inferred. Current-tick receipts reconcile
against the real living/archived Citizen, service and portable ledger.
The economy codec and controlled fixtures cover this provenance.
Fixed the missing Citizen codec include reported by impairment CI.
Longitudinal archive-aware validation, measured logistics, production
activation and scheduling remain open. Exact-head qualification pending.

D05 disease connection: shared military labor eligibility now refuses
actual illness or invalid disease state; command and deployment retain
the same gate. Deployment receipts persist actual food expiry, source
tile and burden of the carried water portion, physical location, and
existing immunity/resistance. Economic reconciliation verifies those
fields against living or archived participants at the event boundary,
and counts burdened holdings separately from consumption. A controlled
service fixture drinks a real collected portion through ordinary care
and the existing environmental disease pulse, with no new infection
roll or military-only disease. No artificial contact or exposure from
an abstract strategic contest. Actual geographic deployment, field
supply delivery, and automatic scheduling remain open. Exact-head
qualification pending.

D05 political settlement: actual current chairs may independently consent
to a post-consequence bilateral D1000 ceasefire; one review per applied
deployment, seeded decisions and refusals retained. The physical polity
pair is bound for the explicitly supplied duration (including succession,
provisional policy); both proposal and paid deployment refuse while the
agreement is active. No automatic conquest, trade, allegiance or resource
transfer. Codec and cross-owner checks require actual applied conflict
history. Acceptance odds and duration remain uncalibrated. Exact-head
qualification pending. Manufacturing still needs D09 qualified local
capabilities; no equipment is unlocked by political decisions.

D05 manufacturing provenance: each controlled protective attempt now
retains its actual worker, retained community, local input and tool
debits, paid work counter, D1000 outcome and D10 failure table, plus
finished asset identity on success. The append-only receipt ledger
reconstructs statistical totals, material consumption/scrap and live
or retired protective inventory. All recorded draws replay rather
than just the most recent attempt. Capacity/allocation refusal occurs
before paid work. No new capability or manufacturing coefficients
selected; D09 local qualification, shared streaming evidence and
canonical scheduler remain required. Exact-head qualification pending.

D05 shared material observer: controlled protective attempts publish their
complete receipt through the same ordered observer as civilian garment
assembly, craft and repair. Each paid attempt contributes one real tool
debit and a separate protective-work receipt, including failures; no
fictitious garment is emitted. Independent tool replay requires matching
actor/tile/community and exact before/after condition and checks abstract
input debits against the recorded D10 loss table. Existing no-production
segments remain unchanged. Broader material/cordage/location audit and
manifest admission still gate canonical manufacturing; no scheduler
activation or new probability selected. Exact-head qualification pending.

D05 material evidence closure: the unified profile declares protective_work_version=1,
requires a header-bearing protective-work segment (including zero attempts),
and verifies the selected file manifest. Prepared material and cordage
boundary audits independently reconcile actual successful use and failure
scrap; paid protective attempts count as material-processor actions, not
garments. Local replay uses the shared tool stream's assembly order and
requires each protective input snapshot to match its actual tile stock.
Legacy audit schemas remain supported. The existing material phase order
must be retained when scheduling is admitted. Added mixed-work and missing
receipt regression. Canonical production and D09 admission remain closed;
exact-head CI pending.

D05 local logistics: controlled same-tile supply donation uses the shared
portable stock owner and exclusive action claims for both participants.
Actual civilian affiliation, valid military service, current authorization,
health, land access and donor survival needs gate the transfer. Food
preserves earliest expiry, water retains its original source/burden;
neither gathering nor consumption is fabricated. Existing spatial
pollution evidence records custody handoffs and replay moves the actual
portion between holders. No automatic logistics scheduling or geographic
campaign movement; food donation history and complete long-run audit
remain pending. Exact-head qualification pending.

D05 scheduler connection: the integrated engine now supplies its actual
equipment owner to the existing late economic phase. A bounded local
resupply scheduler visits issued service assets, derives donor candidates
from the real sorted polity census, and spends the same existing
reservation scope before late hazards. Empty stock is an O(1) no-op.
Standing appointments and current chairs are excluded from automatic
donation. Existing care remains responsible for drinking/eating, spoilage
and disease; actual handoff preserves custody. Ordinary death reconciliation
now fast-paths the shared valid custody check. No new balance coefficients,
no production activation and no standalone simulation loop. Canonical
admission still refuses nonempty military service/stock until D09 and
remaining provenance gates are closed. Food transfer history and remote
travel remain outstanding. Prior exact-head unified compile and golden
horizon passed; checkpoint and Elecrow qualification are draft-gated.
Latest exact-head qualification pending.

D05 service dispatcher: existing late economic phase accepts an explicit
qualification policy for service review intervals, voluntary recruitment,
training/duty cadence, wear, and merit reviews. Actual active members
may review departure even without equipment; paid duty reuses the
service owner and handles physical retirement without skipping the
next asset. Offers require actual spare local inventory and current
residence, consent and shared claims. No default probabilities or
cadence selected. Ordinary survival needs now explicitly gate duty.
Canonical integrated step does not supply an admitted policy yet;
nonempty service/stock remains gated. Policy persistence, D09 producer
qualification and historical receipts still required. Exact-head CI pending.

D05 local geographic supply: automatic resupply can use ordinary
bounded land movement before the co-location handoff. Shared admission
requires actual carried portions, valid living participants, current
polity authorization, available labor and donor survival; the existing
awareness radius and sanctuary path rules are reused. A movement step
spends only the donor's ordinary action; it neither consumes nor transfers
supplies, and the next tick revalidates the opportunity. Local transfers
are preferred; standing appointments remain excluded from travel.
No persistent route, new movement probabilities or combat movement
rules introduced. Empty stock remains a no-op. Canonical military
activation still gated; food handoff history and D09 dependency remain.
Prior exact-head unified compile and golden horizon passed. Latest
exact-head CI pending.

D05 controlled strategic phase: explicit policy and cadence, actual nearby
reserve imbalance, existing trade/ceasefire/mandate gates, at most one
recorded proposal per due tick. Capture available stable service IDs
before late hazards, close the old slot claim scope, then revalidate
survivors and actual government before paid deployment. Resolve actual
consequences after the new claims expire, reconcile shared mortality,
knowledge and government, then offer bilateral settlement if authorities
remain. No default coefficients or historical claims selected; pressure
predicate is provisional and its independent historical evidence is
still required. Integrated step supplies no campaign policy yet; canonical
activation and D09 remain gated. Exact-head CI pending.

D05 cross-owner audit (7a05af5): unified compile failed on signed/unsigned
pressure distance; golden horizon passed. Corrected distance type.
Routine service previously preceded strategic capture, so synchronized
cadences could exhaust every available participant; now reserve real
eligible stable IDs on due ticks with actual physical shortage/surplus
opportunities before routine service. Other actors retain ordinary
actions. Higher command now requires a strictly increasing structural
minimum roster (entry grade 3 requires 2, grade 9 requires at least 8;
not calibrated organization sizes). Fixed unsigned subordinate underflow.
Recruitment scheduler now selects strongest eligible supplied local
candidate using existing preference rather than lowest stable ID alone.
Audit still OPEN: canonical service/stock/war admission intentionally
rejects nonempty state, no scheduler policy supplied by integrated step,
no qualified primitive production owner, protective receipt reconciliation
currently excludes primitive output, no automatic mandate/command
review, no geographic campaign assembly, protection not yet applied to
injury and strength, bounded history rotation and policy calibration
still pending. Do not mark D05 complete based on controlled fixtures or
golden horizon. Latest exact-head qualification pending.

D05 government/service dispatch: the existing late economic phase now
accepts an explicit bounded mandate cadence and D1000 faces; actual
current councils may make one recorded decision per term without a
preexisting equipment stock (removes circular authorization dependency).
Service dispatcher accepts optional increasing per-grade command policies,
uses actual supported roster and existing command review, and interleaves
ordinary duty with additional training for later reviews rather than
permanently stopping training at the initial target. Zero command policy
means not admitted, not guaranteed promotion. Corrected missing service
namespace in prior audit regression. No new historical probabilities or
canonical policy supplied. Mandate history beyond the latest term, actual
qualified production and canonical admission remain open. Exact-head CI
pending.

D05 abstract equipment/capability effects: strategic receipts now retain
actual effective strength/endurance (including lasting impairment), paid
training, and any actually issued protective stock with before/after
condition. Explicit physical and capped training weights contribute to
the existing contest; protection reduces uncertain harm through the
shared bounded probability law and spends real condition. No protection
without a paid asset, no automatic immunity or free repair. Consequence
admission verifies current participant capability and protective custody;
economic reports include protective wear and retirement separately.
Updated codecs, replay and controlled regression. Corrected the nested
campaign test's outer claim scope assumption. Coefficients are optional
explicit abstract game settings, not selected production values. D09,
production admission and long-term evidence still gate activation.
Exact-head qualification pending.

D05 controlled manufacturing dispatch: protective receipt reconciliation
can now independently verify its subset of a mixed equipment inventory
without claiming primitive provenance. Full admission still rejects
any primitive output pending its actual qualified producer. Explicit
controlled lab policy dispatches paid protective attempts only for
actual issued service inventory with missing protection, subtracting
unassigned stock and preserving existing civilian material reservations.
Local issuance to an eligible real holder spends the existing action
claim; no implied transport. No default production costs or rates.
D09 catalog/actual runtime audit confirms hafting, military_equipment
and protective_armor remain unimplemented/unqualified with null
research baselines. Canonical policy and primitive producer remain
blocked; controlled lab dispatch is not activation. Prior unified
qualification passed, latest exact-head qualification pending.

D05 equipment lifecycle closure: after actual condition retirement an active
member can obtain a different existing local unassigned item before new
recruitment. Both protective and replacement issuance reuse one exclusive
custody action; no free service credit, new term, or stock creation.
Logistics now includes actual active members who lack equipment, including
when all produced stock has retired. Ordinary no-production worlds remain
a no-op. Controlled regression checks reissue after retirement and shared
labor exclusivity. D09's separate PR #186 currently handles retained Food
Storage; missing military discovery rules and production qualification
remain outstanding. No changes to that branch or invented coefficients.
Prior unified compile and golden horizon passed; latest CI pending.

D05 archival connection: existing manifest-bound segment writer exports
append-only deltas for seven military record series, using shared exact
checkpoint byte visitors (not independent reconstructed data). Start/end
cursor counts and length-framed rolling hashes preserve ordered prefixes;
changed/truncated resident history fails export. Required segment file and
run-policy marker enforced. This is the export prerequisite for safe
retirement, NOT retirement itself: resident limits remain, and actual
prefix verification against checkpoint, compact cache reconstruction,
mandate/individual service history and canonical admission are pending.
Prior replacement batch unified compile/golden horizon passed. Latest
exact-head CI pending.

D05 military archive resume integration: the host reads the ordered
committed receipt segments with bounded field parsing and length-framed
prefix hashes, requires all seven boundary pairs and resolved transaction
counts, then compares the final prefix with the actual restored checkpoint
ledgers before orphaning unpublished attempts or modifying a checkpoint.
New segments are replayed against their starting and ending resident
prefixes before publication. No deletion or retirement admitted yet:
the prefix hash is a deterministic integrity check, not cryptographic
authentication. Safe compaction must preserve live asset provenance,
latest authority decisions and still-active agreements; it cannot discard
those owners' dependencies. Previous archive export unified compile and
golden horizon passed. Latest exact-head CI pending.

D05 controlled manufacturing retirement: exact checkpoint-backed archived
production prefix now retains lifetime trial/exposure/material/scrap
summary, last completed tick/asset and digest. Only full earlier tick
groups with no remaining live finished assets are eligible; newest group
retained, no same-tick duplicate protection lost. Archive export starts
from the compacted prefix and preserves absolute receipt indices. Resume
independently decodes the retired production bytes and reconstructs the
summary against checkpoint before accepting it. Controlled compaction
helper not yet invoked by the canonical host; durable commit/install
and strategic/individual history compaction remain pending. No ordinary
activation or statistical changes. Prior unified compilation and golden
horizon passed; latest exact-head CI pending.

D05 automatic manufacturing retirement host connection: the unified runner
now passes the verified military evidence cursor through the durable segment
publication boundary and stages eligible production compaction before the
first checkpoint save at the new tick. The existing strict same-tick death
retirement protocol is unchanged. The staged simulation is restored and its
history digest checked before save/install; no eligible prefix uses the
ordinary checkpoint path. Exact-head qualification and nonempty host
retirement/restart evidence are pending. Strategic and individual compaction,
technology-qualified production and ordinary activation remain open.

D05 closed proposal compaction: absolute decision IDs now resolve through
resident-prefix offsets, while latest office-pair decisions survive in the
existing cache. Closed undeployed tick groups retire at the durable host
boundary; paid deployments and peace references pin the prefix until their
coordinated retirement exists. Resume independently replays proposal bytes
and compares the archived cursor and complete latest cache. Controlled codec
and archive regressions added. Exact-head qualification pending; completed
paid event/member/effect compaction, individual mandate/service receipts,
qualified production, and canonical activation remain open.

D05 coordinated completed strategic event retirement: the host now retires
whole closed tick groups across proposals, expired peace, paid deployments,
participant receipts, resolved effects and outcomes. Active agreements and
unresolved transactions pin the prefix. Deployment offsets remain absolute;
resident consumers translate them against the archived member count. Existing
roll and consent validators replay retired transactions one segment at a time;
checkpoint cursors and retired outcome totals are independently reconciled.
Same-tick war death evidence remains resident until the current transaction
no longer needs it. Controlled nonempty archive and codec regressions added.
Exact-head qualification pending. Individual mandate/service history,
technology-qualified production and canonical policy/activation remain open.

D05 individual military tick-boundary history: shared checkpoint byte visitors
now export changed actual service books, final service death records and
changed mandate books into the existing durable segment transaction. The
observer retains only current service/office state. Segment and restart
verification reconstruct live books, replays recorded dice, checks ordered
updates and reconciles final death records/count against the canonical archive.
Controlled nonempty service replay and altered-boundary regressions added.
This is tick-boundary state history, not a separate receipt for every
intermediate same-tick mutation; exact owner-level transitions still require
qualification before canonical admission. No new production rates or policies.
