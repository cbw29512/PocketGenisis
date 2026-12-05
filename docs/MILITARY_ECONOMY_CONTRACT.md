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

One bounded service record per eligible Pixel ID, associated with one actual community/organization. Record enlistment date, rank, current appointment, superior ID (or explicit top-level authority), duty status, cumulative credited service and training, last promotion date, prior occupation and service history. Distinguish earned military grade, learned combat/leadership skills, actual command appointment, veteran status and civilian occupation. No additional population entity. Unit membership and superior references must be checked against living members of the same organization; prohibit self-command, cycles and duplicate assignments. Save and archive service records with the same stable Pixel identity. Retired or demobilized survivors retain historical rank, experience and distinctions, but no active command or duty capacity. Death ends service; preserve rank-at-death and actual service events in the archive. Re-enlistment does not reset earned history or confer an automatic command vacancy. No inherited rank, idle XP or automatic promotion solely for surviving a year.

### Proposed rank ladder (labels may evolve with institutions)

| Stable grade | Early society label | Later example label | Scope |
|---|---|---|---|
| 0 | Recruit | Recruit | Training and supervised service |
| 1 | Warrior | Private | Qualified individual duty |
| 2 | Veteran warrior | Corporal | Experienced individual or small-group appointment |
| 3 | Band leader | Sergeant | Authorized local supervisory appointment |
| 4 | War leader | Lieutenant | Authorized subordinate command |
| 5 | Company leader | Captain | Authorized organized-unit command |
| 6 | Senior commander | Colonel | Authorized larger formation command |
| 7 | Chief commander | General | Authorized high-level command |

The labels, number of grades and gates are design proposals, not calibrated history. Do not generate a general for a two-Pixel militia. Higher command requires an actual organized role, qualified leadership, a vacancy and a supported roster; an individual can remain an experienced soldier without promotion. Stable grades must not be interpreted as additional technology levels. Technology levels retain the existing five-level rule; individual skill levels and service rank remain separate. Chief commander is a military appointment, not automatic political sovereignty. A community may appoint a replacement only after the prior appointment is vacant or legitimately revoked.

### Promotion and consequences

Record merit from actual completed training and service, responsible performance, leadership and verified outcomes. Survival preserves prior experience and allows future review; it is not itself a combat bonus or guaranteed promotion. Review at bounded service milestones or vacancy events, not every tick. Use existing individual attributes, actual skill and service evidence; strength/combat inclination gates early recruitment, while later command should also require suitable leadership and judgment. Promotions require appropriate organization, appointment authority, training and finite staffing. If a stochastic review is introduced, use the existing d100 individual probability contract, log baseline/effective thresholds and actual outcomes; no arbitrary new bonus curve. Deterministic eligibility and appointment checks do not need a roll. Do not assume fixed promotion years or command sizes until tested. Rank carries responsibility, supervision time, training, actual supplies and later compensation only where an economic wage system exists. Any benefit must bind to a measurable existing mechanic with a documented operational cost. No blanket rank-based combat multiplier, kill-count XP, free recruits or free supplies. Reconcile rank loss, reassignment, retirement, death and succession without duplicating labor or equipment.

### Strategy-game design references

- KOEI TECMO, Nobunaga's Ambition: Awakening, [Game Outline](https://www.koeitecmoamerica.com/manual/nobunaga/awakening/en/3200.html) and [Honor Commendation](https://www.koeitecmoamerica.com/manual/nobunaga/awakening/en/8600.html): merit, officer status, appointment eligibility and organizational responsibilities. Adapt the distinction between personal achievement and assigned authority, not the specific Japanese titles or numbers.
- Creative Assembly, [Total War Academy — Armies](https://academy.totalwar.com/category/armies/) and [Rome II recruitment manual](https://r2enc.totalwar.com/en/manual/single-player/0017_enc_page_campaign_play_military_recruit/): experience, replacement, recruitment time, ongoing upkeep and distinct professional/levied/hired forces. Adapt persistent service, resource constraints and the value of experienced survivors, not unit spawning or currency coefficients.

### Qualification

Test entry rank for all regulated members, no rank for excluded independent roles or constructs, survival retaining experience, no promotion from elapsed time alone, no rank without actual service, no appointment without vacancy/authority/size qualification, no duplicate duty or civilian output, demobilization retaining history but releasing duty, death preserving rank and vacating appointment, valid succession, checkpoint round trip and rejection of forged grades or invalid command references. Keep implementation gated until the real occupation, skill, equipment, ration and injury/mortality systems are ready. No runtime or firmware change from this design update.
