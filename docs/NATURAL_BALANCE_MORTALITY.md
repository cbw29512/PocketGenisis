# Natural balance and longevity contract
Owner-approved 2026-11-30. Applies across PocketGenesis systems.

## Fundamental world law
Natural balance, not forced balance. Every advantage can introduce consequences;
modest skew, adaptation, prosperity, migration, decline, recovery and extinction
are legitimate. Never create hidden subsidies, mortality multipliers based merely
on population, or a target population to force equilibrium. Resource competition,
actual crowding, sanitation, pollution, food, water, and disease act through
their own measured local mechanisms. Technology may improve these conditions and
may also reduce natural age-related mortality where actually accessible.

## State and lifecycle
Use existing stable citizen ID, birth tick, world seed, ticks_per_year and health.
The two founders are immortal and remain exempt from death. No assigned lifespan
or maximum age in the proposed annual senescence path. Natural mortality
aggregates otherwise unmodeled biological deterioration; explicit causes of
death keep their existing health, provenance and archive mechanics. Never count
the same cause twice. No new saved fields in the isolated candidate.

## Candidate calibration
The new core/natural_balance_mortality.hpp is an integer-only conditional annual
hazard kernel. At birthday a, q = 1 - S(a)/S(a-1), with normal survival
S(a) at a provisional median and standard deviation seven years. The table uses
parts per billion and a monotone nonfatal upper-tail plateau beyond median+60.
Example medians 45, 55, 80 and 100 are experimental, not historical estimates.
An age 80 median gives approximately one in 1.014 billion surviving through the
122nd birthday check. The annual birthday roll remains isolated from other RNG.
No population-only hazard is introduced. Technology-derived median is a caller
input, not a calendar-era switch; no authoritative mapping exists yet.

## Integration / Definition of Done
- Preserve existing authoritative mortality ordering, stable IDs, death archive,
  founder immunity and deterministic birthday cadence.
- Derive accessible longevity technology from actual local knowledge/capability;
  do not use global discovery history alone. Explicitly model access and loss.
- Keep starvation, dehydration, disease, combat and other explicit hazards
  separate; add pollution only through measured exposure with no duplicated risk.
- Version the simulation rules and prove replay/checkpoint behavior; do not
  silently load a saved world under different rules.
- Run existing host regression tests and multi-seed full-world NucBox cohorts,
  recording birth and death causes, age quantiles, density, stocks and technology.
- Build and measure the actual Elecrow trial (RAM, flash, timing), then upload
  only the verified revision to the physical board. Preserve existing world.
- Do not activate candidate before these gates; existing senescence remains
  authoritative. This branch does not claim a device update or production readiness.

## Integration increment — authoritative tick seam
The shared mortality pipeline accepts an explicit old-age policy, with legacy
behavior as the default. The ordered core tick forwards the policy after
survival and disease and before lifecycle and renewal. Explicit fatal injury
wins before the natural birthday check; the original archive and compaction
paths remain unchanged. No change to saved fields or production defaults.
Regression fixtures exercise the existing archive, conditional median shift,
founder exemption, RNG isolation, birthday cadence and ordered full core tick.
Injected medians 45/80 are experimental controls, not actual tech access.

Current executable discovery catalog contains fire, stone tools, shelter,
cooking, storage and optional farming/irrigation/husbandry/amendment/drying.
Cooking and shelter already affect nutrition and recovery through actual local
service and resource use. Do not award a second blanket natural lifespan bonus
for their discovery. No medicine or direct biological longevity capability is
implemented here. Future local capability mapping must prove access, delivery,
loss and distinct effects; use actual exposure for population pressures and
pollution. A primitive median is an unvalidated natural-mortality calibration,
not historical life expectancy at birth. Compare cause-specific age survival
rather than conflating the two.

The full integrated livestock/terrain/device caller chain still needs the
explicit policy and a qualified persistent rules version. Legacy lifespan_years
remains a compatibility field until migration and replay are proven. Do not
enable a runtime switch or alter existing saves. CI for the new seam and
full-tick fixture is required before claiming qualification.

## World ownership and portability
Each compatible device owns its independent world, seed, UUID, history and
local saves. The Elecrow is authoritative for the original public world; the
website is a read-only window into device telemetry, never a second simulation
or a controller. A disconnected observer shows last verified data and staleness.
NucBox disposable lab runs are separate from live world authority. No required
internet, cloud subscription, or public telemetry to run a personal world.

## Matched full-world calibration increment
Use the existing senescence lab compiler flags and substitute only the old-age
policy flag. The host-only naturalbalance profile uses a provisional primitive
median of 45 and fixed spread 7, not a production value or a historical estimate.
The existing birth field is retained for compatibility but ignored for death
in this profile; its RNG draw is kept so other reproduction draws are unchanged.
No technology unlocks or population-only hazard; all existing external causes
and resource transactions remain active. Shared binary persistence is refused.

First run a short smoke, then a matched 100-year comparison:
```bash
python3 lab/run_species_audit.py /tmp/pg-natural-balance-smoke --years 1 --seeds 43 --profiles senescence naturalbalance --arms civilization --workers 2
python3 lab/run_species_audit.py "$HOME/pocket-genesis-lab/natural-balance-100y" --years 100 --seeds 42 43 44 45 --profiles senescence naturalbalance --arms civilization --workers 4
```
Use fresh output directories; compare accepted seed, births, old age deaths,
external causes, age structure, resources and capacity stops. Preserve all
partial evidence. A capacity stop is not a biological outcome. No physical
device or saved world update authorized by this test. Longer calibration
requires durable history and matched observations; the one-year CI run is
a wiring check, not a longevity qualification.

## Age-dependent fertility — owner-approved candidate
Reuse existing citizen IDs, birth ticks, calendar, conception opportunities,
parent eligibility, local stock and health checks, reproductive drive, and
gestation ledger. No added persistent fields, new birth engine, population target
or fertility-based cancellation of existing pregnancies.

Relative conception multipliers (basis points): 18=8000, 20=9500, 25=10000,
30=9000, 35=6500, 40=3500, 45=1000, 50=100, 55=0. Linear interpolation
between whole-year anchors; below 18 and from 55 onward zero. The existing
abstract two-parent model uses the lower partner multiplier; both founders
retain 100% relative fertility irrespective of age. Nutrition and health
remain governed by existing eligibility and motivation, not duplicate penalties.
Apply the modifier after the ordinary selected pair's successful conception
roll, via an isolated deterministic seed/ordered IDs/opportunity-tick roll.
No extra shared RNG consumption, additional pairing opportunity, or changed
gestation transaction. Lower fertility can reduce overall conception when the
selected pair is older; this preserves the original one-opportunity budget.
No sex-specific biology, assisted reproduction or pollution mechanism added.

Four matched lab profiles permit independent attribution of aging and fertility:
senescence (control), naturalbalance (mortality only), agefertility (fertility
only), naturalbalancefertility (both). Use matched accepted seeds and compare
age-specific conceptions/births, cause-specific mortality, resource pressures,
and capacity stops. The one-year combined CI smoke validates wiring, not
demographic calibration. Persistent codecs and device builds reject the
experimental fertility flag. No firmware activation until qualified.

```bash
python3 lab/run_species_audit.py "$HOME/pocket-genesis-lab/age-fertility-100y" --years 100 --seeds 42 43 44 45 --profiles senescence naturalbalance agefertility naturalbalancefertility --arms civilization --workers 4
```

## Universal causal calibration — owner direction
All systems use the same reasoning discipline: identify a mechanism and its
actual local prerequisites, separate causes from measured outcomes, define
bounded and independently calibrated relationships (not automatic 1:1
multipliers), account for resources, competing effects, delays, access and
loss, then validate matched worlds and extreme cases. Do not force equilibrium
or compensate for unfavorable outcomes by silently changing probabilities.
A benefit can affect multiple systems only through distinct justified causal
paths. No observer statistic, population target, epoch label or website input
may directly grant a capability. Track measured outcomes separately from
rule parameters and document assumptions, units, provenance and rules version.
Historical calibration is evidence-guided; speculative future technology is
explicitly labeled and not claimed to be established science.

### Biological and reproductive longevity
State contract: biological mortality median (years, accessible capability);
realized survival/life expectancy (cohort evidence, includes external causes);
qualifying reproductive-aging gain (years, separately justified accessible
capability); fertility end age and curve (derived from gain); parental ages
at conception/birth and age-specific birth/death counts (observed evidence).
Neither a mean observed death age nor maximum observed age is a substitute for
life expectancy. Include right-censored living cohorts and exclude immortal
founders from mortal statistics. Unsupported fields are unavailable, not zero.

Owner-approved provisional rule: one additional reproductive year per five
whole years of qualifying biological-aging improvement. Keep age 18 and peak
age 25 fixed, stretch the declining side through end age 55+floor(gain/5).
For a qualifying gain of 35 years the end age is 62; for zero gain it is 55.
Cleaner water, fewer childhood deaths, and longer realized life expectancy
alone do not confer reproductive-aging benefit. Loss of an accessible
capability removes its prospective benefit; already admitted gestations are
not cancelled for age alone. No hard mortality cap. Founders retain exemption.

The age_fertility::AgingBenefit input and deterministic curve are implemented
as a pure candidate with zero default and boundary tests. There is no actual
reproductive-aging technology service yet; do not feed population averages
or global discovery counters into this input. The conception eligibility,
reproductive-drive viability and elder boundary currently still exclude
mortals at 55; synchronize those gates with actual qualified fertility
capability before any nonzero benefit is used in the simulation. Do not change
general life stage, birth health, or gestation duration merely because the
fertility window changes. No production or checkpoint activation in this
increment. Telemetry of the new fields and full-world validation remain open.

### Demographic evidence implementation
The existing lab world writes `.longevity-rules.json` alongside individual
CSV evidence. This is compiled-rule metadata, not a claim about measured life
expectancy or per-Pixel technology access. The existing demographic reader now
exposes separate longevity statistics and rejects an incompatible rule calendar.
Matched civilization experiments export `demographics.json` on successful
completion using the same report. The source revision is recorded, with a
dirty tracked-source marker where applicable. Partial raw evidence remains
available when the run fails or reaches capacity.

For each age horizon (1, 5, 18, 25, 45, 55, 70, 80, 100, 122, 150), use only
live-birth cohorts old enough to have reached that age and compute the mean
observed years lived restricted to the horizon. A death exactly on the target
birthday is not counted as surviving through it. These are age-restricted
statistics, not extrapolated life expectancy. Each horizon can have a different
birth cohort; do not interpret this set as one fixed-cohort survival curve.
Preserve older fixed-cohort report fields for compatibility. Record living
mortals by age, oldest recorded mortal (alive/dead), actual archived death
causes by age among recorded live births, and parent ages at delivery including
fatal delivery identities, with founder and unknown parent slots separately
counted. Never infer conception ages or age-specific conception probability
from delivery ages. Actual attempt denominators, local technology access and
unrestricted realized life expectancy remain unavailable until qualified.
No changes to simulation decisions or persistent device format.

## Universal decay, chaos and adaptation — owner direction
Everything in the simulated civilization and ecology is subject to appropriate
decay, depletion, aging, degradation or loss over time. Nothing remains
permanently useful merely because it was built, acquired or discovered.
Different processes have independently calibrated rates, exposure, material,
usage, environmental conditions and timescales; never apply a blanket decay
percentage to all state. Distinguish deterioration from consumption and
transfers. Materials transform or enter waste/recycling stocks where modeled;
conservation laws are not overridden by entropy. The immortal founders retain
their explicit biological exemption, not immunity for their possessions,
infrastructure or society. Historical facts, immutable identity and audit
records must not decay as a simulation mechanic; physical storage reliability
is a separate engineering concern.

Wear, spoilage, soil exhaustion, equipment failures, knowledge loss,
ecological succession, erosion and institutional decline must arise from
their actual causal mechanisms. Maintenance, preservation, replacement,
replenishment, education, migration, rediscovery and adaptation consume actual
resources, labor and time. Technology can slow, prevent particular failure
modes, or reverse damage through specific mechanisms, not grant permanent
global immunity. Allow natural renewal and growth as well as decay. No
forced equilibrium, scripted disaster to punish success, or intervention to
rescue collapse. Fair seeded randomness and deterministic replay remain
mandatory.

For every new or existing durable asset/capability audit its decay mechanism,
rate and units, actual exposure, residual materials, repair/recovery mechanism,
state/ledger conservation, and evidence. Document unsupported mechanisms as
outstanding; do not pretend all are implemented. Track deterioration and
repair separately rather than infer either from net stock changes. Observe
population collapse/recovery, stock drawdown, local shortages, species loss,
building conditions and knowledge retention. Sampled statistics are not
physical thermodynamic entropy and must never control the simulation.

The read-only instability report now derives sampled mortal extinction and
recovery transitions (excluding the two founders), peak-to-trough drawdown,
net increases/decreases and sample gaps for population, food, water, wildlife
and fish from existing world CSVs. Unknown metrics remain unavailable.
Transitions between samples may be missed; no exact event times or causes are
inferred. Regression fixtures are committed; exact-head CI and real-world
evidence qualification remain outstanding. No new decay behavior or firmware
activation in this increment.
