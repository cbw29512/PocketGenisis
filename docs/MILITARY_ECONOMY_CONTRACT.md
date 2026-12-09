# Military economy and recruitment — proposed integration contract

Owner requirements, 2026-12-04. Design only; no combat, military recruitment, new technology unlock or firmware mechanic is enabled by this document.

## State and definition of done

- A military assignment refers to a living Pixel's stable ID, existing civilian career/skill history, community, duty status and actual available labor allocation. One person remains one person. Training, guard duty, deployment and recovery consume time from the same finite labor budget as civilian work. Demobilization restores availability, not a new worker or unearned skills.
- Equipment records represent actual manufactured items, ownership, material class, condition and maintenance. Knowledge alone produces neither weapons nor armor. Raw and finished goods remain distinct; transfers, wear, loss and salvage must reconcile with existing stock and action accounting.
- Rations are actual food and potable-water portions issued from local stocks, reserves or delivered supply. Reuse portable supplies, preservation and ordinary need relief; do not debit the same meal twice. Carrying limits, spoilage, shortages and delivery delays remain real. No free military food or artificial resource replenishment.
- Military membership and supply state must be explicitly persisted, bounded by the existing active-population and storage capacities, and reconciled on death, departure, reassignment and checkpoint restore. No second population owner.

## Early recruitment

Only living healthy adult mortals outside Eden may enter the primitive warrior candidate pool. Initial recruitment favors the strongest eligible Pixels with a genuinely combat-inclined personality. Use the existing effective strength (age and condition aware), personality/risk-tolerance inputs and learned skill framework. Risk tolerance alone is not aggression; the current six-trait personality layout has no explicit warlike trait. Before admission, define and validate a separate combat-inclination dimension or a justified mapping, with versioned inheritance/persistence if a new dimension is needed. Do not silently repurpose curiosity, risk tolerance or any other trait. Exact eligibility thresholds, strength ranking and acceptance odds remain calibration decisions, not invented requirements. Strong but peaceful candidates should not automatically become warriors. No children, Founders or Eden residents recruited. Later organized societies may diversify roles and recruitment criteria, but must retain fitness, actual training, labor and supply gates. No mandatory conscription policy is assumed.

## Economy and counterweights

Use existing career policy and labor demand as the starting interfaces. Military assignments remove actual civilian labor capacity from the relevant community, including farming, smithing, gathering, construction, caregiving and research. Do not leave an active soldier simultaneously counted as a full-time civilian worker. Training and part-time militia use mutually exclusive action allocations. Voluntary transfers obey existing shortage/availability guardrails; any future emergency mobilization must explicitly record civilian shortages and their real consequences, not bypass accounting. Do not silently add military jobs to the limited runtime Purpose enum before occupation persistence is qualified.

| Service | Benefit | Required counterweight |
|---|---|---|
| Weapons | Eligible abstract combat capability | Conserved material inputs, manufacturing labor, training, condition and replacement |
| Armor | Reduced injury exposure | Conserved material inputs, manufacturing labor, upkeep, weight/fatigue and potential thermal burden |
| Rations | Sustained duty away from home | Real edible food and potable water, carrying capacity, spoilage and delivery labor |
| Military assignment | Guard or defense capacity | Civilian labor removed, training and subsistence |
| Fortification | Local protection | Land, paid construction, maintenance and staffing |
| Conflict | Possible political or territorial change | Actual injuries, deaths, displacement, consumed stocks and disrupted work |

Recipes and equipment classes are abstract simulation transactions, not physical weapon fabrication specifications. Reuse material recovery, hide processing, cordage, sewing, metal production and existing tool condition mechanics when qualified. Neither historical era nor a discovery flag creates equipment automatically.

## Statistical and qualification gates

Use existing d100 individual outcome checks and d1000 world/research checks. Ordinary retained technology levels remain 1–5, +10 basis points relevant stochastic benefit and +5 basis points research complexity per level. Real physical effects and costs are conserved transactions, not invented dice rolls. No guaranteed victory, universal military bonus or forced historical war schedule. Diplomacy, trade, cooperation, defense and peaceful outcomes must remain possible. Record actual eligible exposure, baseline/effective probability, outcomes, labor removed by former occupation, materials consumed, rations issued/consumed/lost, equipment condition, injury/recovery and mortality. No combat death classification until the shared injury and archive codecs support it; never label combat deaths as disease.

Acceptance tests: reject minors, Founders, Eden occupants and ineligible primitive recruits; distinguish strength and willingness; reject missing equipment/materials or unavailable supplies; prevent duplicated labor/actions, food relief or items; reconcile demobilization, loss and death; verify resource and labor conservation, stable ordering, deterministic replay, checkpoint corruption rejection, and matched-seed civilian production and population impacts. Existing firmware stays unchanged. The initial work is design and schema review, then real occupation/production integration before combat admission.

## Regulated militia and military rank — owner direction 2026-12-04

Every member of a formally organized militia or standing military has an individual service rank, beginning at entry rank. Rank is not a generic combat skill or a profession label. Independent mercenaries, assassins and constructed entities do not receive military rank or promotion through this system merely because they can fight. Any future separate formal enlistment of an eligible mortal requires an actual admission transaction. A militia is regulated even when its members retain civilian careers between call-ups.

### Proposed service state

One bounded service record per eligible Pixel ID, associated with one actual community/organization. Record enlistment date, rank, duty status, cumulative credited service and training, last promotion date, prior occupation and service history. Current appointment may be represented by a compact optional role; detailed superior trees are deferred. Distinguish earned military grade, learned combat/leadership skills, actual command appointment, veteran status and civilian occupation. No additional population entity. Membership and any command appointment must reference a real organization; prohibit duplicate assignments. Detailed command graphs are not required for the first implementation. Save and archive service records with the same stable Pixel identity. Retired or demobilized survivors retain historical rank, experience and distinctions, but no active command or duty capacity. Death ends service; preserve rank-at-death and actual service events in the archive. Re-enlistment does not reset earned history or confer an automatic command vacancy. No inherited rank, idle XP or automatic promotion solely for surviving a year.

### Ten-grade rank ladder (owner standardization; labels may evolve with institutions)

| Stable grade | Early society label | Later example label | Scope |
|---|---|---|---|
| 0 | Recruit | Recruit | Training and supervised service |
| 1 | Warrior | Private | Qualified individual duty |
| 2 | Veteran warrior | Corporal | Experienced individual or small-group appointment |
| 3 | Band leader | Sergeant | Authorized local supervisory appointment |
| 4 | War leader | Lieutenant | Authorized subordinate command |
| 5 | Company leader | Captain | Authorized organized-unit command |
| 6 | Field commander | Major | Authorized intermediate formation command |
| 7 | Senior commander | Colonel | Authorized larger formation command |
| 8 | High commander | Brigadier general | Authorized senior formation command |
| 9 | Chief commander | General | Authorized highest-level command |

The owner requires exactly ten grades, with stable IDs 0–9 (D10 catalog faces 1–10 map to IDs 0–9). The labels and promotion gates are design proposals, not calibrated history. D10 catalog compatibility does not permit random enlistment grade or random promotion; actual service, qualified review, and command vacancies remain mandatory. The D100 individual and D1000 strategic decision contracts remain unchanged. Do not generate a general for a two-Pixel militia. Higher command requires an actual organized role, qualified leadership, a vacancy and a supported roster; an individual can remain an experienced soldier without promotion. Stable grades must not be interpreted as additional technology levels. Technology levels retain the existing five-level rule; individual skill levels and service rank remain separate. Chief commander is a military appointment, not automatic political sovereignty. A community may appoint a replacement only after the prior appointment is vacant or legitimately revoked.

### Promotion and consequences

Record merit from actual completed training and service, responsible performance, leadership and verified outcomes. Survival preserves prior experience and allows future review; it is not itself a combat bonus or guaranteed promotion. Review at bounded service milestones or vacancy events, not every tick. Use existing individual attributes, actual skill and service evidence; strength/combat inclination gates early recruitment, while later command should also require suitable leadership and judgment. Promotions require appropriate organization, appointment authority, training and finite staffing. If a stochastic review is introduced, use the existing d100 individual probability contract, log baseline/effective thresholds and actual outcomes; no arbitrary new bonus curve. Deterministic eligibility and appointment checks do not need a roll. Do not assume fixed promotion years or command sizes until tested. Rank carries responsibility, supervision time, training, actual supplies and later compensation only where an economic wage system exists. Any benefit must bind to a measurable existing mechanic with a documented operational cost. No blanket rank-based combat multiplier, kill-count XP, free recruits or free supplies. Reconcile rank loss, reassignment, retirement, death and succession without duplicating labor or equipment.

### Strategy-game design references

- KOEI TECMO, Nobunaga's Ambition: Awakening, [Game Outline](https://www.koeitecmoamerica.com/manual/nobunaga/awakening/en/3200.html) and [Honor Commendation](https://www.koeitecmoamerica.com/manual/nobunaga/awakening/en/8600.html): merit, officer status, appointment eligibility and organizational responsibilities. Adapt the distinction between personal achievement and assigned authority, not the specific Japanese titles or numbers.
- Creative Assembly, [Total War Academy — Armies](https://academy.totalwar.com/category/armies/) and [Rome II recruitment manual](https://r2enc.totalwar.com/en/manual/single-player/0017_enc_page_campaign_play_military_recruit/): experience, replacement, recruitment time, ongoing upkeep and distinct professional/levied/hired forces. Adapt persistent service, resource constraints and the value of experienced survivors, not unit spawning or currency coefficients.

### Qualification

Test entry rank for all regulated members, no rank for excluded independent roles or constructs, survival retaining experience, no promotion from elapsed time alone, no rank without actual service, no appointment without vacancy/authority/size qualification, no duplicate duty or civilian output, demobilization retaining history but releasing duty, death preserving rank and vacating appointment, valid succession, checkpoint round trip and rejection of forged grades or invalid command references. Keep implementation gated until the real occupation, skill, equipment, ration and injury/mortality systems are ready. No runtime or firmware change from this design update.


## Simplified regional conflict — controlling owner direction 2026-12-04

This section supersedes any earlier implication that tactical formations, individual combat turns, detailed command trees or battlefield AI are required. PocketGenesis is a civilization simulation. Use a bounded strategic contest, not a second combat engine. Keep regulated service ranks, actual supplies, equipment and civilian opportunity costs.

### Regional encounters

When actual Pixels meet, consider peaceful contact, real reciprocal trade, neutral contact, hostility or an individual fight. Cross-community encounters may affect relations and create grounds for a later authorized war. Existing social traits, combat inclination, relationships, scarcity, trade demand and prior interactions influence the encounter. A region is geography, not automatically a political faction: resolve the actual community affiliations first; distinct regions alone are not enemies. No personal fight, including across regions, constitutes war. Only conflict authorized by a real governing body acting for a settlement or polity can invoke the strategic war contest. No compulsory historical wars. Reuse existing individual d100 and aggregate d1000 probability conventions. Bound encounter sampling and pair state; avoid scanning every Pixel pair every tick. The cadence, relationship representation and escalation thresholds remain to be calibrated.

### One contested d1000 resolution

For each admitted conflict, take an immutable snapshot of both sides' actually available military capacity. Use actual committed, living soldiers, usable armor, weapons, vehicles, retained relevant technology, experience, readiness, morale and available food/water; count an individual or asset once. Civilian population is not automatically military strength. No manufactured equipment appears from a discovery flag. Equipment condition and shortages reduce effective availability. Numbers and operational equipment/technology must make a substantial difference; use a monotonic, bounded aggregate strength metric. No per-soldier combat loop. Rank and experience are compact inputs, not independent combat engines or extra troops.

Proposed contest primitive: each eligible side independently rolls 1–1000 and multiplies the roll by its positive aggregate strength. The higher product wins. Use wide checked integer arithmetic, stable side ordering and seeded deterministic draws. Resolve an exact tie by a fair bounded tie-break roll; no unbounded rerolls. If only one side has any eligible strength, handle as an uncontested outcome, not a fabricated opposing army; if neither does, no contest. Equal strengths have equal odds, and increasing either side's strength cannot reduce its chance. Illustrative ratios, not historical estimates: equal 50/50; 2:1 approximately 75/25; 4:1 approximately 87.5/12.5; 10:1 approximately 95/5. The strength aggregation and casualty coefficients are deliberately uncalibrated; the ordinary technology-level modifiers remain +10 bp benefit and +5 bp research complexity per level, separate from substantial physical capability differences. Do not double-count equipment and knowledge. The contest is an abstract fictional simulation, not a real battlefield forecast.

### Consequences on both sides

Use contest outcome and bounded aggregate loss policies to determine counts of dead, maimed/seriously injured, other wounded, deserted and remaining fit personnel. Winners also suffer losses. Allocate mutually exclusive primary outcomes to actual participant IDs using deterministic bounded sampling; no individual can die and desert in the same resolution. If injuries and desertion may overlap in later history, maintain explicit status transitions, not double-counted primary outcomes. A deserter remains a living Pixel unless a separate death actually occurs; remove their military assignment, reconcile inventory and civilian availability under ordinary rules. Maiming means a persistent simulated capability impairment; do not silently heal it, invent new bodies or add a combat death to the disease ledger. Surviving personnel retain service experience and rank; promotion remains gated by qualified service and real organizational need.

War increases disease exposure where real crowding, sanitation, injuries, displacement or supply failure justify it. Use existing disease, nutrition, dehydration and recovery mechanics; do not directly fabricate a case or death to satisfy an event target. Apply actual food and potable water consumption, equipment loss/wear, displaced labor and supported local damage, and reconcile inventory and population. Losing does not automatically annihilate a society; any ownership change, peace agreement or continued hostility must be an explicit world-state consequence. No guaranteed winner survival or guaranteed territorial transfer.

### State, evidence and acceptance

Minimal persistent records: participating community IDs, conflict ID/tick, before-state strength components, two rolls and tie-break if needed, result, actual participant outcome counts, paid resource effects and relationship/ownership transition. Retain compact per-Pixel military service and injury records only as needed. Archive events with existing history and website evidence, not a second world simulation. No new map-wide traversal each tick, all-pairs polling, dedicated army pathfinding or per-frame combat simulation. Run resolution only on admitted conflict events. Ensure no duplicate resolution after restart.

Validate equal-strength symmetry, monotonic numbers/equipment advantage, rare underdog wins, zero-capacity cases, invalid and overflow inputs, no phantom equipment or labor, deterministic replay, casualty/desertion conservation and disease integration. Verify peaceful encounters and actual trade remain possible. Test both winners and losers experience costs, survivors retain earned rank, and deaths or impairments affect civilian output. Coefficients require matched-seed calibration before enabling on the device. This document specifies a design, not an operational war implementation.


## Authority and scale — owner clarification 2026-12-04

An individual fight is an individual event using the existing d100 convention, actual participant IDs, personal attributes, usable equipment, health and injury accounting. It is possible within or between settlements and does not require a government, formal rank or army. The event may affect relations but never automatically mobilizes a settlement. Record fights separately from wars. A true war requires an actual governing body with authority over the participating settlement or polity (for example a tribal chief, council or later government); no government is automatically inferred from a research community, geographic region, population threshold or building label. The initiator must have valid authorization and an actual mobilization decision; the other society may defend without being required to consent to the war. No phantom military strength. A settlement-level war affects the whole community through its actual soldiers, workforce, resources, health, demographic changes and economic disruption, not by converting every civilian into a fighter. War may be between villages, towns, cities or larger polities; the name does not confer authority. Preserve peace, trade, neutrality and independent fights even before formal governance emerges. Use compact governing identity, jurisdiction, authorization and conflict records; no elaborate political simulator required for this gate. Existing settlement home-anchor state and research communities do not yet implement this authority. Governance and jurisdiction are outstanding prerequisites. See MVP and observatory requirements below; all planned statistics must derive from real events and transactions.


## Rare wars, durable aftermath and survivor timelines

Owner direction 2026-12-04. A war requires the previously defined governing-body authorization and eligible conflict, and must be rare relative to ordinary peaceful, neutral and trading encounters. Use a low, provisional conditional hazard only at bounded eligible political decision opportunities; no daily all-pairs roll, forced periodic wars, pity timer, or world-wide constant chance independent of the number of eligible societies. Warlike individuals alone cannot declare war. Relations, pressure and actual governing decisions may alter conditional risk, but no automatic escalation or guaranteed war. Exact rates, review cadence and bounds remain uncalibrated; zero-war worlds and long peaceful intervals are legitimate outcomes. Distinguish world events from polity decisions and use the existing d1000 convention for aggregate war resolution.

A completed war leaves actual state changes, not just a temporary event flag. Preserve deaths, durable impairments, depleted supplies, equipment damage, destroyed infrastructure, changed relations, displaced people, lost production and earned service experience as applicable. Recovery follows ordinary repairs, care, resource replenishment, training and political decisions; do not restore stocks or erase injuries automatically at a calendar boundary. Temporary effects expire under their explicit rules; permanent losses and impairments remain unless a separately qualified mechanic changes them. Track recovery through measured state and flows, not a universal post-war penalty.

Use one canonical war record (stable world/conflict ID, name, tick or start/end ticks if modeled, actual sides, authorization, strengths, rolls, outcome and consequences). Store compact participation links keyed by stable Pixel ID and conflict ID with role, side, actual participation/exposure, outcome and rank at service where applicable. The observer derives age from birth tick, not duplicate age state. Every direct surviving participant receives a persistent timeline entry, including wounded, maimed, deserted or otherwise surviving individuals, not only winners. An affected civilian receives the appropriate civilian event only when actual exposure or displacement is recorded; a resident of a participating society is not automatically a veteran. Archive deaths with the true cause and participation history. Preserve historical rank, earned experience and injuries after demobilization, migration, retirement and death. No invented medals or promotions; distinctions require actual earned events. Shared war details are referenced, not copied into every Pixel. Use existing bounded event/history storage, append-only archival and explicit capacity checks; never silently discard required history. No per-tick population-wide timeline updates. Idempotent event identity prevents duplicate entries after checkpoint/replay.

Acceptance: compare conditional declaration frequency across eligible polity opportunities and total wars per world/century, including zero-war seeds, intervals and consecutive conflicts; assess both rarity and lasting economic/demographic consequences without forced outcomes. Confirm every actual participant has exactly one participation record per resolved war, correct status and distinct civilian attribution; nonparticipants do not receive fabricated service; survivors retain entries after relocation, retirement and restart; deceased records remain queryable; no duplicate replay, lost history or invalid references. Measure recovery duration, persistent impairment, resource and labor loss, disease effects and relationship/territory transitions with explicit denominators and censoring. Version checkpoint/event schemas and qualify bounded memory and long-horizon evidence before enabling warfare. Design only.


## Military occupations and technology prerequisites (owner direction, 2026-12-04)

The planned [military role registry](../lab/military_role_contract.json) includes warriors/militia, infantry, armored infantry, cavalry, armored knights, industrial infantry, machine gunners, vehicle crews, logistics and military medics. All regulated personnel carry their existing individual service rank independently of occupation. A knight is a mounted/armored role, not automatically an officer. No unearned rank or unit spawning from discovered technology. Every role references a catalog capability and its benefit/counterweight contract. Actual military work displaces real civilian output, including training, smithing support, care and logistics; no parallel full-time career. Each person, usable asset and supply allocation counted at most once. A crew is not an extra Pixel. Support workers contribute only through actual supplied readiness or care, not fictitious additional soldiers. Mounts must be real suitable trained animals with maintained feed/water; existing cattle and chickens are not automatically cavalry mounts. Vehicles must be real maintained assets with available qualified crews and energy. Specialist equipment is an abstract capability with actual supply and condition, not a tactical subsystem. Missing or worn equipment blocks or reduces only the associated capability. Existing ordinary technology level and research counterweight rules apply; physical costs remain actual conserved transactions. Aggregate roles feed the same single contested d1000 war resolution; no tactical per-role combat engine. Record role, rank, actual equipment/condition, costs, duties and historical participation. All new nodes and roles are planned and unqualified; runtime prerequisites include actual governance, occupation scheduling, material production, equipment/animal/vehicle ownership, injury accounting and persistence. Test missing capabilities, duplicate asset assignment, service and civilian work exclusivity, resource depletion, recovery and deterministic replay before activation.

## Historical calibration and equipment production — owner direction 2026-12-08

Equipment availability follows local retained and qualified production capabilities or verified delivered finished assets, not a calendar unlock. Abstract equipment profiles in `lab/military_role_contract.json` reference the existing technology graph rather than create a parallel technology tree. Raw materials, paid labor, facilities, qualified operators, unique finished inventory, condition, supply and upkeep remain mandatory runtime owners. Knowledge alone, an earlier age label or a rank cannot substitute for any physical admission. No physical fabrication specifications are part of this contract.

Use historical measurements as provisional calibration inputs, preserving source, date range, population denominator, units, uncertainty, and applicability. Validate aggregate economic burden, not weapon construction parameters. Initial references:

- [Correlates of War National Material Capabilities v7.0](https://correlatesofwar.org/data-sets/national-material-capabilities/): annual military personnel, military expenditure, population, urban population, energy and industrial production for state members, 1816–2022. Compare service participation and resource burden across matched regions and periods, not a universal recruitment target.
- [Maddison Project Database 2023](https://research.rug.nl/en/datasets/maddison-project-database-2023/): historical population and economic output estimates, 1–2022 CE. Use for broad economic plausibility, not precise ancient military production estimates.

Earlier prehistoric/ancient observations require separate archaeological evidence and explicit uncertainty. Do not project modern industrial statistics backward. The reference list is not an imported dataset or a calibrated coefficient table. D11 owns matched-seed calibration; D05/D09 still own actual asset production and admission wiring. No runtime policy is enabled by this change.

### Shared duty supply and authority connection

The bounded away-from-supply duty adapter checks one existing edible, unexpired carried food portion and one actual sourced carried water portion before admitting a paid duty action. These are readiness holdings, not a new ration inventory or extra need relief. Ordinary survival/care remains the sole consumption owner. The current adapter applies this conservative bound to all duty until a physical local supply and delivery path is qualified; no additional capacity or depletion coefficient is assumed. Existing council succession is atomic and validates the complete exclusive set before publication, but cooperative office alone still does not grant military mandate. Canonical service admission remains fail-closed until actual mandate and operational equipment are wired.

## Recruitment assessment integration

D05 recruitment preflight now derives actual local resident membership and revalidates current staffed council authority, explicit health/strength/inclination thresholds, adulthood, Eden exclusion, service/career ledger validity, and unspent labor. Existing occupied civilian positions are conservatively excluded until a real replacement policy is implemented. Strength uses the existing age/condition capability; inclination stays separate. A bounded actual census supports strongest-first selection with inclination and stable-ID ties. Ration readiness is reported from the existing portable ledger, not granted. This read-only assessment is not consent, enlistment, military authority, equipment manufacture, or an operating military scheduler. Thresholds in the controlled fixture are not production coefficients. The current runtime admission stays closed. Exact-head qualification pending.

## Military authorization owner

D05 military authority transaction: one explicit, seeded D1000 decision per actual staffed council term. A configured threshold is required and certainty is rejected. Both outcomes persist; an approved mandate is revoked on jurisdiction or leadership change and cannot reactivate merely because the chair returns. The existing council record owns the last decision, with exact seeded replay and versioned economy serialization. No runtime automatic vote, soldier creation, consent by individual recruits, equipment, or military engagement is enabled. One-decision-per-term is a provisional governance constraint; no production probability was chosen. Controlled fixtures exercise actual local office, duplicate denial, revocation and field serialization. Full historical vote evidence and actual scheduling/enlistment remain open.


### Source-reconciled production prerequisite audit

The existing technology qualification report now includes deterministic
military production gaps derived from the actual discovery rule mapping
and each equipment profile's transitive design prerequisites. Primitive
equipment lacks runtime hafting and military equipment rules; protective
equipment lacks a protective armor rule. The mapped material-processing
rules remain unqualified and are not finished inventory. These are
implementation priorities, not new manufacturing recipes or authorization
to admit assets. All equipment remains fail-closed until the local
production, actual material custody, paid labor, unique asset and
maintenance owners are integrated. Exact-head qualification pending.

### Finished stock custody boundary

The unified economy now owns a bounded finished-equipment stock with stable
serial IDs, production organization/actor/tick, location, class and finite
condition, separate from raw/prepared materials and garments. The storage
component serializes the actual occupied prefix and validates conservation
and record bounds. A controlled completion callback exercises the custody
boundary; it is not a real producer. Canonical nonempty admission remains
closed until the actual qualified local paid material producer is wired.
No recipes, production probabilities, combat effects or condition values
are selected by this change. Exact-head qualification pending.

The custody boundary now consumes the existing material-processor paid
action, project claim and occupational exposure, stages adult-time
validation before the input callback, and rejects same-tick reuse,
retired or unavailable workers and Eden. The input callback is still a
controlled fixture, not a qualified material producer; no canonical
activation. Exact-head qualification pending.
