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
