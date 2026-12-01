# Independent review brief — PocketGenesis

Code baseline: dca69ca7749c6393c17dbe09d630045009eb63c5, draft PR #30.
Review this revision and its ancestry; identify the exact revision audited.
MVP.md is authoritative scope. Do not modify or deploy the world during review.

## Owner requirements
- Autonomous offline civilization; two immortal founders, mortal Pixels,
  independent seeded worlds, persistent identity/history, no scripted eras or
  guaranteed equilibrium. Fair chaos, physical entropy and adaptation.
- Elecrow is the authoritative live world. NucBox experiments are separate;
  Observatory is read-only, with provenance and stale-state indicators.
- Real local resources, finite geology, regenerative biomass, actual paid
  extraction, hauling, storage, processing, use, waste and recycling.
- Workforce entry at 18; one primary existing effective 0–100 attribute
  per profession; actual relevant experience, training and eligibility.
  Annual review with proposed 5/10/20 FTE year ranks. Adaptive retirement,
  career stability, displacement from deployed technology and real demand,
  skill retention, revival of obsolete occupations, and actual mentorship.
- Occupational risk based on exposure and occupation-specific causes.
  Applicable residual risk stays positive; absent exposure has no victim.
- Technology must be supported by real resources, workers and infrastructure.
  Ordinary levels 1–5, proposed 1% benefit/0.5% causal counterweight;
  unlimited AI research with bounded benefits and increasing energy/water
  requirements. Exact numerical curves remain subject to calibration.
- No forced population balancing; demographic and resource outcomes emerge
  through causal constraints. Maintain the simulation calendar and save/replay.

## Evidence and limitations
At 9a51a8fe2d8596d4643607de2c355cf784bf474a, Host core run 46553471616
and NucBox simulation lab run 46553471618 succeeded. Host logs confirm
PASS advanced geology, staffed mining and ore logistics. This is prior
revision evidence, not qualification of the current head. Latest baseline
runs 46555549623, 46555549448, 46555549456 were in progress when checked.
No physical Elecrow upload or production qualification.

The 147-node technology catalog is design-only, with 27 material-need
annotations. Advanced geology, mining, hauling and career policy are
candidate primitives; no full autonomous occupation registry, earned
career accrual, job matching, industrial recipes, occupational hazards,
multi-site facility integration or persistent career state is established.
The career test's seeded draw was independently reproduced: 93/100000
stable (0.093%) and 20100/100000 obsolete (20.1%) consideration decisions.
These are prescribed scenario probabilities, not observed career transfers.

## Priority calibration question
The owner questions whether 0.1% stable annual reconsideration is too low.
It is a provisional primitive-world anchor, not historical evidence.
Modern OECD occupational changes are about 10% annually under age 30 and
3% around age 45; BLS projected 6.4% annual occupational transfers for
2016–26. These outcomes differ from willingness to reconsider and use
different populations/definitions. Do not copy modern rates into ancient
societies. Review mobility by age, tenure, feasible alternatives, training
cost, actual labor demand, displacement and local institutions. Compare
0.1%, 0.5%, 1%, 2%, 5% consideration scenarios before choosing a curve.
Count consideration, attempted retraining and completed occupational
transfers separately. Preserve stable careers without suppressing mobility
when actual opportunities appear. No numeric policy change authorized here.

References:
https://www.oecd.org/en/publications/promoting-better-career-choices-for-longer-working-lives_1ef9a0d0-en/full-report/component-6.html
https://www.bls.gov/opub/mlr/2019/article/occupational-separations.htm

## Review these first
docs/MVP.md, docs/MASTER_TRACKER.md, docs/ARCHITECTURE.md,
docs/DATA_SCHEMA.md, docs/NATURAL_BALANCE_MORTALITY.md,
docs/SIMULATION_DESIGN_REFERENCES.md, docs/HOW_POCKETGENESIS_WORKS.md,
docs/OBSERVATORY_CONTRACT.md, core/career_policy.hpp, core/skill_book.hpp,
core/utility_ai.hpp, core/survival.hpp, core/world.hpp,
core/terrain_resources.hpp, core/mining_work.hpp, core/ore_logistics.hpp,
core/integrated_world.hpp, lab/technology_catalog.json, relevant tests,
checkpoint codecs and CI workflows.

## Review questions
1. Identify incompatible or duplicate state/logic, especially existing skill
   XP versus earned career experience, work scheduling and safety exposure.
2. Trace a complete worker/resource transaction; identify labor double-spend,
   resource duplication, magical access, ownership/occupancy and death issues.
3. Propose a bounded, deterministic, portable architecture for local demand,
   vacancy, training, career review, retirement and technology displacement.
4. Assess FTE calibration, productivity, mortality/fertility interactions,
   occupational risks, correlated disasters, demographics and workforce loss.
5. Assess technology graph feasibility, physical inputs, alternative pathways,
   diminishing returns, decay, resource/energy/water conservation and
   long-horizon stability without forced balance.
6. Assess storage, migration, archive growth, replay, ESP32 RAM/timing,
   observability and independent accelerated seed ensembles.
7. Prioritize defects and missing prerequisites over new feature suggestions.

Return findings ranked P0/P1/P2/P3 with file/line evidence, reproduction
or proposed test, impact, minimal corrective approach, dependencies, and
estimated hardware impact where measurable. Separate verified defects,
hypotheses and speculative improvements. Identify anything that should
be deferred. No fabricated tests, historical evidence or performance claims.
