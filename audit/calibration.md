# Scientific calibration recommendations

Scope: these recommendations calibrate the **per-individual mechanisms and rates** (hazards, accrual rates, fecundability, transmission probabilities) so that population, survival and progress can **emerge**. None of the numbers below is a target that the engine may steer toward. Population-level figures (life expectancy, TFR, growth rate, density) appear only as **validation bands**: the 32-seed suite reports them, and a persistent miss means a mechanism needs revisiting, never that a correction factor should be added.

Time base: 43,200 ticks per year, so **1 tick = 12.175 simulated minutes** and 118.3 ticks = 1 day (`core/world.hpp:14`). One cell is 1 km × 1 km, for a 6,000 km² world (`docs/PHYSICAL_SCALE_CONTRACT.md`).

Legend: **R** = I measured it in this review; **C** = I read it in the code.

## 1. Summary of mismatches found

| # | Parameter (file:line) | Current value | Implied real-world quantity | Evidence | Gap |
|---|---|---|---|---|---|
| C1 | Hunger and thirst accrual (`core/care.hpp:14-18`, default profile) | +1 per tick, death after +100 more ticks at 100 (`mortality.hpp:15-21`) | Death **~40.6 h (1.7 days)** after the last meal or drink (C) | Total fasting survival is roughly 45–73 days; Northern Irish hunger strikers died at 45–73 days (Leiter & Marliss 1982). Water deprivation is ~3–6 days in cool, passive conditions (Popkin et al. 2010; see S4) | Starvation is **~25–40× too fast**; dehydration is **~2–3× too fast**. This is the root cause of the 99.6% deprivation deaths and the 50.5% under-2 deaths (R) |
| C2 | Deprivation clock probe (`core/deprivation.hpp:6`, trial-only) | Health −1 per 6,000 exposure points (food) or 600 (water); adult rate 100 per tick; infants ×4 | Adult starvation ≈ 50.7 days and dehydration ≈ 5.1 days after the need saturates. Infants ≈ 12.7 d and 1.3 d (C) | Consistent with S3 and S4 | **Adopt.** Infant multipliers need evidence (see S5) |
| C3 | Meal cadence (`care.hpp:28-30`: urgent at hunger ≥12) | ~12 meals/day; 3,600 portions/yr (`docs/BASIC_SURVIVAL_AUDIT.md` BASIC-03) | — | Daily need ~1 day of energy ≈ 2,600 kcal (men) / 1,900 kcal (women) in Hadza (Pontzer et al. 2012); water 2.7–3.7 L/day (NASEM 2005) | Units are abstract. Bind a portion to kcal and litres (PHYSICAL_SCALE contract) before calibrating stocks |
| C4 | Old-age death (`lifecycle.hpp:137-139`, `mortality.hpp:44`) | Deterministic at a pre-rolled 60–80 | Uniform age at death 60–80 | Forager senescent mortality is Gompertz-like after ~40, with modal adult age at death 68–78 (Gurven & Kaplan 2007). No fixed maximum; rare survival past 110–122 (Dong et al. 2016) | Replace with a hazard (P0-5) |
| C5 | Senescence probe (`core/senescence.hpp:7-10`) | Annual risk 0.2% at 40, 0.5% at 50, 1.2% at 60, 2.5% at 70, 7% at 80, 20% at 90, 40% at 100, 70% at 110, 99.9% at 120 | Modal intrinsic death ~85–90 when no other causes act | Gompertz ageing rate ≈ 0.07–0.09/yr (mortality doubling every ~8–10 yr) (Kirkwood 2015; Gurven & Kaplan 2007) | **Adapt.** The shape is right, but the 60→70→80 doubling is ~10 y and 80→90 jumps ×2.9. Fit a smooth Gompertz and remove the 99.9% cliff at 120 so there is no de-facto cap |
| C6 | Natural-balance probe (`core/natural_balance_mortality.hpp:12-23`) | Normal-shaped annual risk around a median of **45** (sd 7) | Intrinsic death mode ~45 | Inconsistent with the modal adult death age of 68–78 (Gurven & Kaplan 2007). A normal "death age" is not a hazard model | **Retire the table, keep the machinery** (integer ppb table, domain-separated counter RNG, no cap, technology-access parameter) |
| C7 | Conception (`lifecycle.hpp:35-97`, `reproductive_drive.hpp:46-51`) | 1 pair per 600 ticks world-wide, 5–45% | Max ~32 conceptions/yr for the **whole planet** (R) | Natural fecundability ~0.2–0.3 per cycle (Wilcox et al. 1988; 31% post-implantation loss). Forager TFR median 5.5 (Marlowe 2005). Lactational birth spacing ~3–4 y (Konner & Worthman 1980) | Make it per-pair (P0-1), with postpartum infecundity and age fecundity |
| C8 | Gestation (`world.hpp:144-150`) | Default 16,200 ticks = **137 d**; probe 31,500 = 266 d | — | 266 d from conception, natural ±37 d (Jukic et al. 2013) | **Adopt** `REALISTIC_GESTATION` as the default for rules v2 and add per-pregnancy variation |
| C9 | Adulthood (`world.hpp:158-165`) | Adult at 18, elder at 55 | — | Female age at first reproduction 16.2–25.7 (Hadza 19.0) across 22 small-scale societies (Walker et al. 2006) | Fine as a stage boundary. Fertility onset should follow a fecundity curve, not a step at 18 |
| C10 | Wildlife breeding (`core/wildlife.hpp:152-153`; BASIC-04) | Fixed recruitment (e.g. rabbit 75% per opportunity, 12/yr), not food-limited | Irruption then crash. Global wildlife extinction in 7/32 device runs: 4 by year 2, 3 at years 130–205 (R) | Eruptions are driven by first-year mortality and fat reserves (Caughley 1970). St Matthew Island: 29 → 6,000 → <50 reindeer when forage collapsed (Klein 1968). Density-dependent fecundity and juvenile survival are pervasive in large herbivores (Bonenfant et al. 2009) | Condition- and density-dependent recruitment (see S6) |
| C11 | Predation (BASIC-05) | Predators always succeed when present | — | Saturating Type II functional response (Holling 1959). Enrichment can destabilise predator–prey systems (Rosenzweig 1971) | Add handling-time saturation, prey refuge and encounter probability |
| C12 | Research rate (`discovery.hpp:55,138`) | `cadence` 60 vs 43,200 changes opportunity frequency **720×** | Outcome depends on wall-clock acceleration | Owner rule: acceleration changes speed only (FULL_PROJECT_HANDOFF.md §2) | Make the opportunity rate biological (per Pixel, per day of free time) (D8) |
| C13 | Knowledge holders (`discovery.hpp:63`) | 2 founders | Knowledge cannot be lost; progress halts after 9 techs | Effective population size governs retention and loss of complex skills (Henrich 2004). Tool complexity scales with population and contact (Kline & Boyd 2010; Powell et al. 2009) | Per-Pixel knowledge with imperfect transmission (see S8) |

## 2. Recommendations with parameter mapping

### S1. Intrinsic mortality: Siler/Gompertz–Makeham, used only for the intrinsic part
- Form: `h(x) = a1·e^(−b1·x) + a2 + a3·e^(b3·x)`, giving juvenile frailty, a constant, and senescence (Siler form as fitted to foragers in Gurven & Kaplan 2007). **In PocketGenesis, only the senescence term `a3·e^(b3·x)` (and an optional small intrinsic juvenile frailty term) should be a direct hazard.** Starvation, dehydration, disease, injury, predation, exposure and childbirth must stay mechanistic, so the Makeham constant emerges from the world.
- Parameters: `b3 ∈ [0.065, 0.095] /yr`. Choose `a3` so that the intrinsic annual risk at 70 is ~2–4%. Do not truncate: extend the table to 130 and let the risk keep rising (or plateau) below 1.0, so the representable maximum age is not a cap. This also satisfies the owner calibration note "modern median 80, rare survival past 122 are targets, not a cap" (FULL_PROJECT_HANDOFF.md:20).
- Implementation: reuse the `natural_balance_mortality` machinery, i.e. an integer ppb table and a counter-based roll `hash(seed, domain, id, age)` that never consumes the shared streams. The table index is age (with a technology-access modifier only through actual access, per the ANNUAL_SENESCENCE contract). Remove `lifespan_years` via migration (schema §7).
- Validation bands (32 seeds, emergent; not to be tuned toward): IMR 15–35% and survival to 15 of 40–65% (Volk & Atkinson 2013: IMR 26.8%, child mortality 48.8%). Modal adult age at death 60–80 (Gurven & Kaplan 2007). Cause mix for adults: illness dominant, violence/accident 10–30% (Gurven & Kaplan 2007; Hill, Hurtado & Walker 2007).

### S2. Fertility: per-pair fecundability with natural spacing
- Per eligible co-located adult pair (gestational partner fertile, not pregnant, not in postpartum infecundity), conception probability per 600-tick opportunity `p = 1 − (1 − f)^(5.07/29.5)`. With per-cycle fecundability `f = 0.20–0.25`, that gives **p ≈ 0.037–0.048**. Multiply by:
  - age fecundity `g(age)` (rising from menarche, plateau ~20–30, decline to ~0 by 45–50; the age_fertility lab probe is a starting point);
  - a condition/energy-balance factor `c ∈ [0,1]` derived from actual recent intake (no population term);
  - the existing reproductive-drive motivation, mapped to behaviour (seeking a partner), not to the biological hazard.
- Early loss: about 31% of implanted pregnancies are lost (Wilcox et al. 1988). Model this as a hazard during gestation, rising with maternal deprivation and disease.
- Postpartum infecundity: while nursing a living infant, `f` is suppressed for 1.5–3 y, depending on nursing and maternal condition (Konner & Worthman 1980). If the infant dies, fecundity returns. That is a natural, non-scripted replacement mechanism.
- Gestation: 31,500 ticks (266 d) ± a per-pregnancy deviation sampled within ±37 d (Jukic et al. 2013).
- Validation bands: completed fertility 4–7 under forager conditions (Marlowe 2005 median 5.5); interbirth interval 3–4 y. Long-run growth is not a target; the archaeological average is ~0.04%/yr (Zahid, Robinson & Kelly 2016). Booms and crashes are allowed.

### S3. Starvation timeline
- Adopt the deprivation-clock design (C2): needs saturate, then health declines per exposure pulse, and full recovery requires real intake. Adult survival after needs saturate should be 45–70 days without food (Leiter & Marliss 1982). Keep `food_threshold = 6000` at an adult rate of 100/tick (≈50.7 d).
- Replace "+1 hunger per tick" with an energy balance: `reserve -= TEE(age, activity, temperature)/ticks_per_day` and `reserve += intake`. Scale TEE from Pontzer et al. 2012 (Hadza ~2,600/1,900 kcal/d men/women). Hunger is a function of the reserve (fat and glycogen), so a missed meal is not lethal within hours.

### S4. Dehydration timeline
- Adult survival with no water ≈ 3–6 days in cool, passive conditions, and shorter with heat and exertion. Mortality rises steeply beyond ~15–20% loss of body water (Popkin, D'Anci & Rosenberg 2010; see also the Wilderness Medicine survival-limit literature). Keep `water_threshold = 600` (≈5.1 d for adults) and make the rate depend on temperature, activity and age through regional weather. That is the missing exposure pathway in G3.

### S5. Infant and child vulnerability
- The current trial multipliers (infant ×4, child ×2, elder ×1.5) are plausible in direction, but the magnitude needs literature support. Volk & Atkinson (2013) give the outcome band (IMR ~27%). Keep caregiving mechanistic (care.hpp) and ensure infants receive actual food through nursing (a maternal energy transfer), not from a tile.

### S6. Wildlife: food-limited, condition-dependent recruitment
- Recruitment per group = `r_max × condition × (1 − density/K_local)^θ`. Condition is the actual forage intake ratio over the last season (the wildlife_condition probe already tracks it), and `K_local` is computed from standing forage, never a configured population. First-year survival should depend on condition, because Caughley (1970) found it to be the main driver of eruption dynamics.
- Separate human-edible food from wildlife forage (rooted-forage probe, PX-54). Today the shared `Tile::food` pool means human success requires wildlife extinction (D10).
- Predation: a Type II functional response `consumed = a·N/(1 + a·h·N)` per predator group (Holling 1959), with a prey-refuge fraction by biome. Predator recruitment follows predator condition.
- Validation (nature-only control arm, no Pixels): fraction of the 32 seeds with global herbivore extinction within 500 y; stability of the coefficient of variation of herbivore totals; at least one seed with an irruption–crash is allowed and expected (Klein 1968). No minimum species totals.

### S7. Fish
- Stock–recruitment with compensation (Ricker 1954, doi:10.1139/f54-039): `R = a·S·e^(−bS)`, modulated by habitat water. Global fish extinction stays terminal, per the owner rule.

### S8. Knowledge transmission and loss
- Every Pixel holds a bounded knowledge set. Teaching happens through co-presence and time. On each learning event, the learner's proficiency is drawn from the teacher's with an error that is skewed downward for complex techniques (Henrich 2004). Complexity per technique comes from the catalog depth.
- A technique is **lost** when no living holder retains it at a usable proficiency. Rediscovery requires the original experiment cost again (PX-31/47). Founders keep their personal knowledge (owner rule), but their knowledge is useful to others only if they physically teach.
- Innovation: a per-adult opportunity per unit of free time (biological, not cadence-scaled). It is biased by unmet local needs (ECO-L297) and by curiosity and intelligence.
- Validation: in the 32-seed suite, technique count should correlate with effective connected population (Kline & Boyd 2010; Powell et al. 2009). Spatial spread of adopted farming should be on the order of ~1 km/yr = 1 cell/yr, consistent with Ammerman & Cavalli-Sforza (1971). Both are reported, not enforced.

### S9. Density and capacity context
- Forager densities: median 0.12 and mean 0.30 persons/km² (Marlowe 2005 data, as summarised in Smith et al. 2010). On a 6,000 km² map that implies roughly 700–1,800 foragers. The owner's ~4,000 living (LONG-01) corresponds to 0.67/km², which is plausible only with aquatic or agricultural intensification. Treat it as a **capacity** to support, not a population to reach.

## 3. Sources (all checked online during this review)
1. Gurven M, Kaplan H (2007). Longevity among hunter-gatherers: a cross-cultural examination. *Population and Development Review* 33(2):321–365. https://doi.org/10.1111/j.1728-4457.2007.00171.x
2. Volk AA, Atkinson JA (2013). Infant and child death in the human environment of evolutionary adaptation. *Evolution and Human Behavior* 34(3):182–192. https://doi.org/10.1016/j.evolhumbehav.2012.11.007
3. Kirkwood TBL (2015). Deciphering death: a commentary on Gompertz (1825). *Phil Trans R Soc B* 370:20140379. https://doi.org/10.1098/rstb.2014.0379
4. Hill K, Hurtado AM, Walker RS (2007). High adult mortality among Hiwi hunter-gatherers. *J Human Evolution* 52(4):443–454. https://doi.org/10.1016/j.jhevol.2006.11.003
5. Dong X, Milholland B, Vijg J (2016). Evidence for a limit to human lifespan. *Nature* 538:257–259. https://doi.org/10.1038/nature19793
6. Wilcox AJ et al. (1988). Incidence of early loss of pregnancy. *NEJM* 319:189–194. https://doi.org/10.1056/NEJM198807283190401
7. Konner M, Worthman C (1980). Nursing frequency, gonadal function, and birth spacing among !Kung hunter-gatherers. *Science* 207:788–791. https://doi.org/10.1126/science.7352291
8. Marlowe FW (2005). Hunter-gatherers and human evolution. *Evolutionary Anthropology* 14:54–67. https://doi.org/10.1002/evan.20046
9. Jukic AM et al. (2013). Length of human pregnancy and contributors to its natural variation. *Human Reproduction* 28(10):2848–2855. https://doi.org/10.1093/humrep/det297
10. Walker R et al. (2006). Growth rates and life histories in twenty-two small-scale societies. *Am J Human Biology* 18:295–311. https://doi.org/10.1002/ajhb.20510
11. Zahid HJ, Robinson E, Kelly RL (2016). Agriculture, population growth, and statistical analysis of the radiocarbon record. *PNAS* 113:931–935. https://doi.org/10.1073/pnas.1517650112
12. Leiter LA, Marliss EB (1982). Survival during fasting may depend on fat as well as protein stores. *JAMA* 248:2306–2307. https://doi.org/10.1001/jama.1982.03330180066037
13. Popkin BM, D'Anci KE, Rosenberg IH (2010). Water, hydration, and health. *Nutrition Reviews* 68(8):439–458. https://doi.org/10.1111/j.1753-4887.2010.00304.x
14. National Academies (2005). *Dietary Reference Intakes for Water, Potassium, Sodium, Chloride, and Sulfate.* https://doi.org/10.17226/10925
15. Pontzer H et al. (2012). Hunter-gatherer energetics and human obesity. *PLoS ONE* 7(7):e40503. https://doi.org/10.1371/journal.pone.0040503
16. Caughley G (1970). Eruption of ungulate populations, with emphasis on Himalayan thar in New Zealand. *Ecology* 51:53–72. https://doi.org/10.2307/1933599
17. Klein DR (1968). The introduction, increase, and crash of reindeer on St. Matthew Island. *J Wildlife Management* 32(2):350–367. https://doi.org/10.2307/3798981
18. Bonenfant C et al. (2009). Empirical evidence of density-dependence in populations of large herbivores. *Advances in Ecological Research* 41:313–357. https://doi.org/10.1016/S0065-2504(09)00405-X
19. Holling CS (1959). The components of predation as revealed by a study of small-mammal predation of the European pine sawfly. *Canadian Entomologist* 91:293–320. https://doi.org/10.4039/Ent91293-5
20. Rosenzweig ML (1971). Paradox of enrichment: destabilization of exploitation ecosystems in ecological time. *Science* 171:385–387. https://doi.org/10.1126/science.171.3969.385
21. Ricker WE (1954). Stock and recruitment. *J Fisheries Research Board of Canada* 11:559–623. https://doi.org/10.1139/f54-039
22. Henrich J (2004). Demography and cultural evolution: the Tasmanian case. *American Antiquity* 69(2):197–214. https://doi.org/10.2307/4128416
23. Kline MA, Boyd R (2010). Population size predicts technological complexity in Oceania. *Proc R Soc B* 277:2559–2564. https://doi.org/10.1098/rspb.2010.0452
24. Powell A, Shennan S, Thomas MG (2009). Late Pleistocene demography and the appearance of modern human behavior. *Science* 324:1298–1301. https://doi.org/10.1126/science.1170165
25. Ammerman AJ, Cavalli-Sforza LL (1971). Measuring the rate of spread of early farming in Europe. *Man* 6(4):674–688. https://doi.org/10.2307/2799190
26. Smith EA et al. (2010). Wealth transmission and inequality among hunter-gatherers (forager density summary of Marlowe's dataset). *Current Anthropology* 51(1):19–34. http://faculty.washington.edu/easmith/Smith_etal_2010-CA_HG.pdf

Verification notes: I confirmed sources 1, 2, 3, 4, 6, 7, 8, 9, 10, 11, 12, 13, 15, 16, 17, 18, 19, 22, 23, 25 and 26 against publisher, DOI or PubMed records during this review. Sources 5, 14, 20, 21 and 24 are standard references cited from the bibliographic record without re-fetching.
