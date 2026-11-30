# Cause-specific mortality v2 — design and qualification contract

## Definition of done
Every deceased mortal has exactly one immutable underlying cause, a time and location, and recorded mechanism evidence; contributing conditions are separate. New worlds can die from any implemented exposure or disease, not just resource depletion or aging. No population target, scripted death count, or forced extinction. Preserve all original death records and their rule revision; never relabel a past death as a specific disease without evidence. Founders remain immortal per existing contract. Only qualified, versioned mechanics enter a physical-device build.

## Data schema and state — simplified public categories

Owner direction: simple but all-encompassing. Use the smallest useful set of mutually exclusive public causes; detailed disease diagnoses and injury subtypes are not required.

| Public cause | Coverage |
|---|---|
| Old age | Reference adult lifespan threshold and increasing age-related risk |
| Disease | Infectious, noninfectious and congenital illness, without individual medical diagnoses |
| Starvation | Fatal food shortage or malnutrition |
| Dehydration | Fatal water shortage |
| Accident | Background accidental injury and unintended activity-related injury |
| Violence | Fatal interpersonal attack or conflict |
| Animal attack | Fatal wildlife encounter, bite or venom |
| Environmental hazard | Extreme temperatures, smoke, toxins and natural disasters |
| Reproductive complications | Pregnancy, childbirth and neonatal complications |
| Undetermined | Genuine missing or insufficient cause evidence; not a random death mechanism |

Preserve legacy cause IDs 1–6 and existing labels in historical records. Both legacy childbirth causes roll up into reproductive complications for aggregate presentation. Extend the versioned registry without reinterpreting existing IDs. Store one underlying cause, death tick, age, location and mechanism evidence; use existing event references and rule provenance where available. Optional detail can describe an observed event (e.g. flood or fall), but do not add a separate death category for every event. Attribute a death to the mechanism that actually caused it, without double counting. Do not invent specific events for background accidents. Pregnancy loss and fatal delivery without confirmed live birth remain distinct reproductive outcomes in denominators. Unknown causes must be visible rather than silently recategorized. Founders remain exempt from mortal death risk.

## Age rule — owner revision, 2026-11-30

Keep Old age (legacy ID 3) as an intentionally broad simulation cause. Specific chronic internal diseases (heart attacks, stroke, cancers, organ failure) are out of scope for this phase. Replace the earlier proposed fixed age-80 reporting threshold. Use a configurable reference adult lifespan, initially proposed at 70 years for calibration, rather than life expectancy at birth or a rolling mean of recorded deaths. Infant mortality and incomplete/censored lifetimes must not lower the aging threshold. Gurven & Kaplan (2007) report a characteristic adult lifespan range of 68–78 years, not an empirical hard age threshold: https://doi.org/10.1111/j.1728-4457.2007.00171.x.

Before the reference lifespan, age-only mortality probability is zero in this simplified model; all other implemented causes remain eligible. At the threshold a nonzero annual aging hazard starts and grows exponentially with elapsed years beyond the threshold, inspired by Gompertz mortality (https://pmc.ncbi.nlm.nih.gov/articles/PMC3390018/). For elapsed age d >= 0, annual probability p=1-exp(-h0*2^(d/D)), with base hazard h0 and doubling interval D both calibration parameters. Do not treat hazard as probability or let probability exceed one. Proposed sensitivity-test anchors: reference ages 65/70/75; base hazard 0.03/0.05/0.08; doubling interval 5/8/10 years; no adopted defaults yet. Use integer fixed-point lookup tables for portable replay and bounded embedded execution. Preserve existing birthday check and domain-separated person/age RNG unless changing timing is separately qualified. Founders remain immortal. The current engine's annual senescence curve does not read technology state; the legacy lifespan field is not used by that path.

Technology can move the threshold later through explicitly configured, actually accessible survival/health improvements; a discovery alone does not confer benefits to every Pixel. Better food, clean water, shelter and medicine primarily reduce their relevant non-aging hazards; any direct longevity bonus must have a separately calibrated effect and bounded reference age. No arbitrary bonus per invention, no double counting, no guaranteed lifespan, and no change to prior death records. Track actual adult survival, all-cause life expectancy and reference aging threshold separately; compare distributions with baseline and held-out seeds. A cutoff is an acknowledged simplifying assumption, not a medical claim that aging cannot cause death earlier in real humans.

## Annual accident chance
Owner requests an age-independent flat annual accident chance. Proposed initial experimental grid: 0.0005, 0.001, 0.002 probability of fatal accident per eligible mortal-year (0.5/1/2 per 1000 exposed person-years at low rates); control 0. These are sensitivity-test assumptions, NOT empirical estimates, not adopted defaults. For 43200 ticks/year, conditional per-tick probability is 1-(1-p)^(1/43200); avoid floating-point or new RNG coupling in target. Prefer deterministic domain-separated annual schedule with an event tick uniformly distributed within each life-year conditional on occurrence, not deaths clustered on birthdays; account for partial-year risk. An optional flat background channel represents unspecified accidental injury only. Add specific hazards only for actual location/activity/environment; do not label an accident as drowning unless water exposure is established. Avoid counting overlapping hazards twice. Calibration must compare background-only and combined risk against evidence and measure mortality displacement.

## Mechanism sequence
1. Reconcile current baseline evidence and cause enum consumers (world, mortality, lifecycle, disease, archive validation, checkpoint codecs, lab reporters, telemetry, website). Add versioned schema before new enum values. Test old save and legacy CSV compatibility.
2. Implement isolated deterministic background accident policy and event evidence; default disabled for baseline. Apply only to living mortals, reuse archive/death removal path. No health-zero disease misclassification. Test replay, partial-year exposure, independence, one death per person, founder immunity, zero probability parity and forced test probability.
3. Integrate disease policy PR27; calibrate introduction separately from transmission and case fatality, age vulnerability and local sanitation, infection mechanisms including water/food. Keep pathogen identities distinct from generic disease label.
4. Add local accidents, predator attacks, environmental temperature and hazards, reproductive/perinatal risks. Defer specific chronic age-related diagnoses. Violence only after actual conflict mechanics; no random murder label. Separate disease onset, recovery, damage and fatal outcome. Avoid global hazard quotas.
5. Qualify the configurable adult-lifespan threshold, exponential aging hazard and technology-access effects with competing non-aging causes. Do not add chronic-disease diagnosis mechanics in this phase.
6. Firmware, telemetry, persistence, and site release only after host replay and target physical verification.

## Statistics and validation
For each world and seed: cause-specific counts and shares, age-specific deaths, mortality per 1000 person-years, age-specific exposure, observed age-at-death (not life expectancy), survival curves with right-censoring, live-birth cohort infant and under-five mortality, reproductive outcomes, maternal deaths per live births only when attribution/denominator valid, cause-specific competing risks, accidents per exposed person-year, incidence and case fatality by pathogen. Publish source/rule revision and exact as-of tick. Report uncertain data explicitly. Preserve 100-year baseline, existing millennium run and old histories. Use paired seeds for calibration, at least 32 held-out seeds for qualification, uncertainty intervals, independent validation and sensitivity analyses. Never require every cause to appear in every run. Founders excluded from mortality denominators.

Research references: Gurven & Kaplan (2007), https://doi.org/10.1111/j.1728-4457.2007.00171.x reports modal adult death around seven decades (68–78 range across populations), not a specific old-age death curve. WHO underlying cause definition https://www.who.int/standards/classifications/classification-of-diseases/cause-of-death ; WHO Global Health Estimates https://www.who.int/data/global-health-estimates for modern age/cause patterns, not direct prehistoric rates. Exact empirical accident, infection and chronic disease rates require separate evidence review by setting and age; provisional grid is not validated. No active simulation changes authorized by this document.
