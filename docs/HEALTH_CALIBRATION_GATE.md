# Health, mortality and hazard calibration — MVP gate
Extends existing requirements without adding a parallel mortality engine. See [shared injury](SHARED_INJURY_CONTRACT.md), [disease evolution](DISEASE_EVOLUTION_CONTRACT.md) and [primitive mortality](../lab/PRIMITIVE_MORTALITY_RECONCILIATION.md).

## Measured baseline (owner supplied, preliminary)
Arm E, seed 1, revision 19f5536deae9662471b471ced7cedb8ad3e5c3e6, year 60: 1126 living, 107 deaths: 96 old age, 5 starvation, 3 dehydration, 2 fatal deliveries, 0 disease, 1 parental childbirth. Live-born eligible cohorts: 0/1151 deaths before age 1; 1/668 before age 15. Different age denominators are different cohorts. Reproduce from a verified checkpoint before using as qualification evidence. No comparison between different source revisions as a causal treatment.

## Reference evidence (not quotas)
- Gurven & Kaplan (2007), Longevity Among Hunter-Gatherers, doi:10.1111/j.1728-4457.2007.00171.x: modern subsistence-population comparisons, not direct prehistoric measurements; illness, trauma, and age-specific survival matter. Adult modal age at death differs from life expectancy at birth; do not shorten the age curve to emulate infant deaths.
- HRAF cross-cultural evidence: https://hraf.yale.edu/ehc/hypotheses/3232 — reported mean infant mortality 26.8%, childhood mortality 48.8%; study population definitions and uncertainty matter.
- WHO diarrhoeal disease (2024): https://www.who.int/news-room/fact-sheets/detail/diarrhoeal-disease — unsafe water/food, hygiene, malnutrition and dehydration are relevant causal pathways.
Initial exploratory reference bands (not universal constants or acceptance quotas): infant mortality 20–30%, mortality before five 30–40%, before fifteen 40–55%. Test matched seeds and exposure-specific outcomes; a healthy or devastated outlier is valid. No fixed percentage of children to kill and no extra all-cause death roll on top of specific causes.

### Historical reference measurements and denominator contract (owner direction 2026-12-07)

Use empirical reference populations to constrain candidate probabilities; never use a target death count to adjust or select outcomes in a running world. Distinguish observations, provisional game coefficients, measured simulation outcomes and unmeasured pathways.

| Reference population and source | Measurement | Value | Denominator / interpretation |
| --- | --- | --- | --- |
| Traditional hunter-gatherer groups, Gurven & Kaplan (2007), pp. 324–325, 348–349 | Life expectancy at birth | 21–37 years across groups | Life-table expected years at birth, all causes |
| Same | Survival to 45 | 26–43% | Original birth cohort |
| Same | Remaining life expectancy at 45 | 14–24 years | Conditional on surviving to 45 |
| Same, pp. 348–349 | Adult mortality from maturity to roughly 40 | About 1% annually | All-cause annual mortality, not a per-tick roll |
| Same, p. 349 | Modal adult death age | Average 72; range 68–78 years | Adult death distribution; not mean life expectancy or old-age-only median |
| Same, p. 349 | Illness / accident and violence / degenerative disease | 70% / 20% / 9% | Shares of observed deaths, rounded; not individual annual probabilities |
| Sweden 1750–1780, historical child mortality compilation | Death before age 15 | 40% | Children born, cumulative all-cause mortality |
| Sweden 1750–1980, Högberg & Wall (1986) | Maternal mortality ratio | 900 to 6 per 100,000 live births | Maternal deaths per live births, not per pregnancy or per tick |
| Human Mortality Database, Sweden series begins 1751 | Age-specific deaths, exposures, mortality and life tables | Use age/year-specific tables | Distinguish central death rates from life-table probabilities; no single global ancient rate |

Source links:
- Gurven & Kaplan: https://doi.org/10.1111/j.1728-4457.2007.00171.x
- Historical childhood mortality: https://ourworldindata.org/child-mortality-in-the-past
- Maternal mortality series: https://pubmed.ncbi.nlm.nih.gov/3524885/
- HMD denominator and data definitions: https://mortality.org/Data/ExplanatoryNotes

These are cross-population reference measurements, not a reconstructed universal prehistoric population. The ethnographic groups differ in exposure, environment, contact with outsiders and sample size. The Swedish maternal denominator is not automatically equivalent to a genderless Pixel delivery. Record both actual deliveries and parental deaths; do not equate the historical degenerative disease category with the engine's old-age cause.

### Required calibration comparison

| Outcome | Existing owner or evidence path | Calibration requirement |
| --- | --- | --- |
| Infant and child survival | Biological birth/death history and cohort statistics | Eligible live-born denominators at ages 1, 5, 15; keep fatal deliveries and created adults separate |
| Illness and infection | Existing disease owner and injury/deprivation consequences | Introductions, transmissions, cases, recoveries, exposure person-time, actual fatal attribution; no synthetic independent illness death roll |
| Food and water deprivation | Existing consumption, deprivation and mortality owners | Actual deficit duration, age vulnerability, recovery, attributed deaths |
| Violence and accidents | Existing shared hazard and injury owners | Actual eligible encounters/work, injury, fatalities and treatment; distinguish wildlife, work, interpersonal and societal conflict where supported |
| Maternal/parental delivery risks | Existing pregnancy and delivery owners | Pregnancy outcomes and actual parental death; explicit denominator mismatch against historical ratios |
| Aging | Existing annual birthday mortality owner; proposed threshold law under separate qualification | Actual age-eligible birthday risk; no old-age death below the selected threshold; compare combined adult survival separately |
| Environmental and technological feedback | Actual local resource, health, work and technology owners | Measure exposure and access before changing weights; record unsupported pathways as unimplemented or unavailable |

Before calibrating weights, finish integrating the approved mortality pathways. Report cause shares alongside age-specific mortality and cumulative survival. The preliminary Arm E run above recorded 96 of 107 deaths as old age and no disease deaths; this is a diagnostic priority, not proof of a calibrated failure across all seeds. Compare fresh matched runs under the same rule identity, with explicit exposure denominators and holdout seeds. Never impose the reference shares as quotas, add an all-cause death lottery, or increase old-age mortality to compensate for missing illness. The initial 45-year old-age onset and candidate curve are separately governed by the annual senescence contract; do not reintroduce the historical 45-year median as its replacement. No numeric runtime coefficient or firmware behavior changes in this documentation increment.

## Cause coverage and age exposure
The existing demographic prefix audit now reports actual postnatal death shares and biological-age person-time from its reconciled lifetime ledger. Created adults enter exposure at age 18, with no imaginary childhood person-time; fatal deliveries are separate. Supported causes with no observed deaths may report zero, inactive causes are omitted from shares, and zero total deaths yields null shares. Rates per thousand Pixel-years are central exposure rates, not annual dice probabilities. Reconcile exact exposure ticks and postnatal deaths against the existing archive before comparing historical data.
Coverage must include animal attacks and other wildlife injuries; work, travel and ordinary accidents; unsafe food/water and fictional poisoning; interpersonal violence and organized war; fictional communicable disease including viral-like and bacterial-like illness; deprivation, birth complications, thermal exposure, natural disasters, chronic disease and pollution, plus old age. These are coverage families, not a claim of separate qualified runtime owners. Reuse shared injury, disease, resource and mortality transactions. Only add a new cause code when existing attribution cannot express the mechanism. No universal all-cause extra death roll. Track unimplemented routes explicitly; avoid arbitrary weights or multiplying historical death shares into individual risk.

## Schema and integration order
1. Measure actual opportunities, draws, cases, fatal outcomes and age cohorts. Reuse committed-prefix evidence, six existing death cause codes and the existing cohort survival helper; report unsupported causes as unavailable, not zero. Distinguish a fatal delivery from live-born infant mortality, and adult creation from birth. A successful introduction gate is not an infection. No raw dice faces can be recovered from the legacy disease evidence.
2. Explicit fatal attribution: preserve Citizen.health, shared injury receipt, pregnancy and caregiver consequences, one archive entry per mortal. Extend cause IDs only after all validators, checkpoint codecs, archives, aggregate readers and observer mappings support them. Current mortality assumes zero health at entry means disease, so new lethal sources must NOT feed that path unlabelled.
3. Use the existing fictional disease engine for calibrated abstract respiratory/contact and enteric illness (including dysentery-like symptoms). Exposure must come from actual conditions, e.g. consumed contaminated freshwater or food, contacts, livestock and wound context. Distinguish potable water from water availability. Disease effects may cause actual fluid deficit and health injury; avoid double counting a single effect. No real pathogen engineering. Plague-like events use existing D1000 event admission and the same disease pathway; never independently impose a death toll.
4. Integrate wildlife encounter, accident, environmental and individual violence fatalities through the same injury/attribution path; require actual encounter or work exposure. War remains separately governance-gated. Technology reduces risk through actual clean water, sanitation, shelter, care and protective equipment; new activities may introduce risks. No calendar-era multiplier.
5. Candidate-only coefficients: keep Arm E frozen. Compare fresh same-revision control, mortality-only and combined treatment, same geography/cadence, multiple seeds including holdouts. Record age-specific cohort survival, person-time, fatal deliveries, cause-specific death rates, disease opportunities/cases/recovery, exposure eligibility, resources, labor loss and founder interventions. Qualify deterministic replay, storage interruption, bounded cost, and all existing regression gates before promoting. Do not add full-world hazards until attribution is qualified.

## Owner clarification: mortality is universal (2026-12-06)
All ordinary living organisms are mortal; the two Founders are the sole immortal Pixel exception. Interpret eventual death as survival tending to zero under a sustained positive age hazard, retaining the previously approved rare longevity tail rather than inventing an arbitrary mandatory birthday. Aggregate wildlife/plant turnover is not proof of tracked individual lifespans; audit age/cohort and replacement paths. Technology can shift cause-specific risks, not confer immortality. Any future explicit terminal-age rule needs a versioned owner-approved numeric policy and matched controls. The shared tick now requires a transient actual disease-fatality receipt before classifying zero health as disease; an unowned fatal transition rejects the tick instead of silently mislabeling it. This does not yet add new lethal cause codes or change probability coefficients.

Current blocker: age-specific cohort and disease denominator evidence must be measured on the actual run; injury attribution and water-quality/other exposure bindings are not yet qualified. No runtime coefficient changes in this audit PR.

## Reachability correction before calibration
The full-engine host profile now uses the shared directed sanctuary movement edge in physical resource BFS. An outside Pixel must not count the Eden tile or any route through it as reachable food, water, work or family access. A resident can still leave, and legal detours retain actual walking distance and row-major ties. The correction uses a new biological rules/profile identity and run metadata so earlier saved worlds cannot silently resume under a changed law. The device and legacy profiles are not activated by this host-only qualification. No fertility, deprivation or mortality coefficient was changed. The regression tests an isolated corridor, alternative stock, blocked crossing, legal detour, exit and scratch cleanup.

## Wildlife fatality admission — host schema pilot
The shared mortality owner can accept a real wildlife injury receipt in the isolated PG_LAB_WILDLIFE_FATALITY_EXPERIMENT profile. The transient ledger binds lethal damage to the actual stable Pixel slot, identity, tick and location before compaction; rejects Eden/protected targets, stale evidence and overlapping disease ownership; and routes the death through the existing archive. Host biological rules and external archive header are versioned, with a seventh death-cause count and explicit C++ statistical field. The regression invokes actual injury and mortality transactions and roundtrips an archive segment. This is not a scheduled encounter or measured exposure rate. Normal full-engine calibration runs and firmware do not enable the flag. Next: connect real local predator exposure and audited dice receipts at the pre-mortality phase, qualify the complete CSV/Python reporting paths and matched seeds before activation. No probability coefficients changed.
