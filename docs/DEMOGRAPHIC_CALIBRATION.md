# Demographic calibration contract

## Objective

Population history must emerge from three separate systems:

1. Biological fertility: age and health of both parents.
2. Reproductive motivation: household conditions, family priorities and locally available work/career opportunities.
3. Survival: pregnancy outcome, infant/child mortality, nutrition, infection, accidents and age-related mortality.

Do not model historical eras as fixed birth-rate switches. Technology changes specific capabilities and trade-offs; the observed population curve is an outcome.

## Research reference bands

The data and source URLs are recorded in `lab/demographic_reference.json`.

- Kaplan, Hill, Lancaster and Hurtado's equal-weight forager mean reports 60% survival to age 15, mean first reproduction at 19.7, mean last reproduction at 39.0 and a 41.3-month interbirth interval following a surviving infant. The paper reports that more than 15% survive to age 70.
- The Agta study reports 19% of live births dying before age one, 13.9% between ages one and five, and 6% between ages five and fifteen. These age-band fractions imply 61.1% survival to age fifteen. Permanent settlement was associated with higher infection and child mortality, while cultivation/sedentization also increased fertility and reproductive success.
- Historical northern Finland is not identical: agricultural families had more births and shorter birth intervals, and maternal mortality was lower. Offspring survival means were descriptively higher, but survival differences did not significantly contribute to population growth; the 6.2% growth advantage was attributed to age-specific fecundity.
- Severe underweight and wasting are strongly associated with under-five mortality. These hazard ratios are relative risks, not annual death probabilities. Evidence directly linking preconception underweight to live birth is much weaker.

The studies disagree on the net health effect of agriculture because ecology, settlement, food security and infection differ. The engine must represent those mechanisms rather than choose one universal agriculture multiplier.

## Candidate state schema

Under the disposable host-only `PG_LAB_FAMILY_WINDOW_EXPERIMENT` profile:

- `Citizen.last_reproductive_draw_tick`: persistent tick of the last actual reproductive initiation draw.
- `Citizen.nutrition_condition`: integer 0..100 chronic food-adequacy proxy, initialized at 100 and serialized with the citizen.
- Existing `health`, `hunger`, `thirst`, age, parent IDs and reproductive-drive state remain authoritative.

The nutrition field is a slow reversible proxy derived from hunger history. It is not a measure of diet diversity, micronutrients, body mass or clinical wasting. It must not be described as a complete nutrition model.

## Candidate conception logic

`P₀ = 0.50 × age_factor × health_factor × motivation_factor`; then apply the nutrition odds multiplier to `P₀` in odds space.

All factors are integer fixed-point values in basis points:

- Age factor: the lower of the two parents' age-fertility factors. The candidate biological curve declines gradually through age 55. The observed mean last-reproduction age near 39 is an outcome shaped by behavior, health, survival and birth spacing; it is not a biological cutoff.
- Health factor: the lower parental health divided by 100.
- Nutrition odds multiplier: 0.91 at nutrition condition zero, increasing linearly to 1.00 at condition 100. This is a low-certainty proxy for the reported 0.91 implantation odds ratio; it is applied in odds space, not as a 9% probability subtraction, and is not a demonstrated live-birth effect.
- Motivation factor: current local reproductive-drive score, from 10% to 100%. This is separate from biological fertility. Career, education and household opportunity costs can later feed this factor when those systems are operational.

The 50% baseline applies only to a peak-age, full-health, well-nourished pair at maximum motivation. It is not a guaranteed annual birth rate. The existing D1000 roll, pair eligibility, gestation and two-parent inheritance remain in place. One actual draw consumes the annual initiation for both participants, whether it succeeds or fails; eligibility rejections do not. A participant cannot be selected for a second pair later that same year.

## Nutrition and survival

The candidate updates nutrition condition once per simulated day from persistent hunger:

- Hunger 72+: lose two condition points/day.
- Hunger 48–71: lose one point/day.
- Hunger 24 or lower: recover one point/day.
- Intermediate hunger: hold condition.

The candidate applies nutrition condition to conception odds, birth risk, infection exposure/damage and starvation damage. These coefficients are provisional model parameters, not direct conversions of published hazard ratios. The annual CSV/JSON reports include mean, percentiles and counts below 70, 40 and 20 so the effect can be measured.

## Technology and changing priorities

`lab/demographic_technology_effects.json` maps candidate pathways to existing technology IDs. It is design-only. No calendar-era switch is allowed.

- Farming can increase food security and the value of household labor, while settlement density can increase infection exposure.
- Storage and food preservation can stabilize nutrition; spoilage remains a cost.
- Sanitation, water treatment, vaccination and antimicrobials can reduce disease mortality.
- Schools, literacy, factories and automation can increase education/career opportunity costs and reduce reproductive motivation.
- Medicine and sanitation do not automatically reduce biological fertility.

The technology runtime contract currently does not qualify these demographic effects. Do not apply coefficients until local retention and actual capability execution are verified.

## Outstanding qualification

The current primitive mortality median of 45 is explicitly provisional and is not accepted as a historical life-expectancy target. A separate age-specific mortality model is still required to reproduce infant/child survival and adult longevity without mislabeling childhood deaths as old age.

Before NucBox acceptance, run matched seeds against the existing 20-mortal control and reconcile conception draws, age/health/nutrition modifiers, birth outcomes, nutritional distributions, cohort survival, cause-specific deaths, resource accounting, checkpoint replay, CPU, RSS and evidence size. No Elecrow firmware change is authorized by this candidate.

## December 5 qualification repair
Host core failed the chronic-malnutrition/acute-starvation regression on 63b3fe1. The fixture passed tick 1 to deprivation::update despite its adult birth_tick being later; this selected the infant exposure rate. The repaired test uses the actual adult tick and verifies the reference rate is 100 before comparing damage. No nutrition coefficients or production mechanics changed. This remains a divergent experiment, not included in consolidated lab/full-engine; exact-head CI and reconciliation of overlapping demographic mechanics are required before integration.
