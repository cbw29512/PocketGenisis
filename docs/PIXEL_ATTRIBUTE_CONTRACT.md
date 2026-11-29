# Inherited capability experiment — lab only

## State first
Endurance is the first of the approved seven candidate capability attributes.
One uint8 score, 0..100, reference 50, stored per Citizen (including founders
and death records). Separate from personality, health, learned skills and
existing experimental 3d6 occupational aptitude. Future attributes must
have a real action mechanic before admission; no inert stat bonuses.

Seed-domain-separated founding roll: average three uniform 0..100 draws.
Child inherits rounded-down parental mean plus uniform -10..+10 variation,
clamped 0..100. Separate deterministic stream based on accepted seed and
stable identity; no canonical RNG consumed. These are fictional inheritance
parameters, not validated quantitative genetics. Developmental nutrition,
experience and age-dependent capacity remain unimplemented.

## Endurance action contract
Reuse fatigue accrual/rest. Over 1600 ticks, fatigue increments are
250 - endurance; neutral 50 gives exactly 200 (one per eight ticks).
A deterministic identity phase preserves the neutral legacy schedule.
The bounds 125% to 75% of reference are sensitivity assumptions, not
human physiology. No health bonus, free food, change to fertility, or
immunity. Founders use the same formula. Preserve fatigue cap/rest intent,
normal action priorities, and current immortal floor.

## Definition of done
Test deterministic bounded inheritance, neutral exact parity, ordered
fatigue rates, actual rest intent, independence of RNG, and unchanged
resource stocks. Add optional endurance column to all individual birth,
death and sample evidence. Compare the endurance treatment against
family-provisioning with identical seeds and horizons (family provisioning
itself passed host and lab CI but has no demographic qualification).
Measure death age and cause, fatigue samples, work and population, not
population alone. Sampled actions are not exact time budgets.
No production deployment: explicit codec refusal, persistence and target
memory tests needed; all other attribute effects and realistic deprivation
and resource units still open.

## Independent perception treatment
One uint8 inherited perception score 0..100 (neutral 50), independent seed
domain from endurance, same three-draw founding distribution and parental
mean +/-10 bounded variation. Reuse the same inheritance helpers. In the
existing local food/water search, map the score to 6..10 Manhattan tiles
(rounded nearest, neutral 8). Apply to both plant and wildlife/fish search
and caregiver searches. The search radius is an abstract local resource
awareness budget, NOT eyesight across 6–10 km; physical movement and local
observability remain uncalibrated. Nearest source and stable tie order,
real movement, actual consumption and memory rules are unchanged. Founder
legacy distant emergency fallback remains unchanged, limiting its effect
on founders; removal is a separate intervention. Max 220 candidates vs
144 at reference. No new RNG draws in the decision path, no extra food,
health or fertility. Record score at birth/death/snapshot. Compare
inherited-perception independently atop family-provisioning, not atop
endurance. Test neutral search parity, bounded radius, actual movement,
stock preservation and separate inheritance streams. Persistence refuses
this flag until field/schema and physical search are qualified.

## Independent strength treatment
Inherited uint8 strength 0..100, same deterministic parental inheritance,
independent domain, no existing RNG use. Compare family-provisioning,
family-carrying (fixed 2 food/1 water) and inherited-strength (same
carrying policy, food capacity 1 for scores 0–24, 2 for 25–74, 3 for
75–100). Neutral 50 preserves existing portable rules. No change to water
capacity, gathering eligibility, actual debit, action count, spoilage,
sharing or death ledger. Strength is an abstract load-size sensitivity
parameter, not calibrated mass/strength or a bonus to food production.
No benefit until the Pixel actually acquires supplies. Existing adolescent
and adult gathering restriction remains; age-specific strength, physical
load cost, acquisition of real vessels, and strength-dependent labor are
not implemented. Compare per-Pixel histories, inventory conservation and
age-specific mortality; do not rank treatments by headcount. No firmware
or persistent save admission. Test full low/neutral/high capacities,
actual transfers and conservation, inherited score and bounds.

## Owner-approved universal attribute rule
Every attribute must have an actual bounded mechanical effect. Reference
score 50 preserves its comparison rule. High scores may help an individual
and community through actual action, production, teaching or care. Low
scores may make an otherwise eligible action harder, but cannot alone make
it impossible. No global stat aura, guarantee of success or survival,
hidden rescue, direct fertility bonus or population target. Real physical
constraints still apply. Cooperation, learning, tools and infrastructure
can compensate for weaknesses; future group-level qualification must use
matched low/reference/high combinations without rerolling unfavorable worlds.
Evaluate actual work, resources, discovery latency, mortality and costs.

## Independent intelligence treatment
Inherited uint8 intelligence 0..100, independent domain, same founding
and parental variation. Existing research completion chance (including
personality) multiplied by 80..120%, rounded nearest and clamped 1..99.
Neutral 50 exactly preserves existing odds (existing rules 25..75%).
Same prerequisites, material debit, 30 work units, action eligibility,
existing research RNG and teaching. Low intelligence may still succeed;
high intelligence may fail. No free experiment or global knowledge.
The existing executable discovery system is founder-only: descendants
inherit the score and have evidence, but cannot yet exercise research.
Do not claim community inventors are supported until ordinary mortal
knowledge and teaching are implemented. No change to learning speed,
knowledge retention, or other tasks in this isolated candidate. Compare
family-provisioning vs inherited-intelligence at identical seeds, and
record actual research attempts/failures/timing. Sensitivity assumption,
not real psychometrics. Persistence refuses flag. No device admission.

## RPG birth rolls and maturity — owner-directed alternative
Do not overwrite the inherited baseline. Independent 3d6 rolls at birth
for each implemented capability, mapped 3..18 to 0..100 by nearest
integer; founders roll as adults. Birth rolls use accepted seed, stable
identity and existing separate attribute domains. No rerolls, no parent
bias in this treatment, no effect on canonical RNG. Raw potential remains
immutable and recorded even on death. Derived effective score = floor(raw
potential * maturity quarters / 4): ages 0–1 25%, 2–11 50%, 12–17 75%,
18+ 100% (elders retain adult potential; existing age effects separate).
No additional per-citizen state. Apply derived score to fatigue, resource
awareness, food carry acquisition and research chance. Constitution's
existing age vulnerability is retained; compare effective constitution
with the age-matched neutral score to avoid double-penalizing childhood.
Existing action eligibility remains, e.g. infants cannot independently
research or gather. Stored inventory validated against adult maximum;
actual new gathering is capped by current maturity. No developmental
regression or elder stat loss in this treatment. All modifiers provisional.
Matched profiles: combined-capabilities (five existing inherited attributes
plus family carrying and deprivation), rpg-rolls (only birth distribution
changes), rpg-development (adds maturity). This isolates roll and growth
from one another; no claim of all-seven implementation. Record maturity
percent with existing raw score evidence. No persistence or device release;
existing attribute checkpoint guards reject every combined profile.

## Owner clarification: keep independent 3d6 core, add parental influence
Core 3d6 potential remains immutable and independent of parent scores.
A separate signed aptitude per implemented attribute is computed at birth
from (floor(mean parental RAW potential) - 50) / 10, truncated toward
zero, giving -5..+5. Parents' modifiers never compound. Founders have
zero parental modifier. Childhood food care: one credit per actual paid
food care transaction before adulthood, including nonbiological caregivers,
cap 4096. +1 endurance and constitution potential adjustment per 1024
credits, max +4; no credit from water, failed care, self-foraging or mere
proximity. This is an experimental nurture proxy, not measured nutrition
or parenting quality; a child not needing assistance is not penalized.
Adjusted potential = clamp(raw + separate aptitude + applicable nurture,
0..100). Then apply existing 25/50/75/100% maturation. Stored raw roll,
parental adjustments and credit are separately auditable. No free supply,
health, fertility, action unlock or teaching; learning/education and actual
nutrition/activity development need separate mechanics. Compare
rpg-parental-development vs rpg-development using matched seeds. State
adds five signed bytes and a bounded uint16 counter before alignment.
Exact coefficients provisional, all seven attributes not yet implemented;
no device admission. Test parent neutrality, extreme bias, actual paid
care, no free credit, unchanged birth rolls and effective maturity.

## Owner-approved aging and immortal founders
Derived age scaling only; no new stored age, no changes to raw rolls,
parental aptitude, nurture history, lifespan or knowledge. Founders IDs
1 and 2 ALWAYS retain 100% of every attribute, regardless of world age;
existing hunger, thirst, injury and fatigue rules remain, and immortality
floor is unchanged. Mortals ages 55–69 old, 70+ ancient: physical
strength/endurance/constitution 75/50%, perception 85/65%, intelligence
100/90%. Dexterity/adaptability not implemented yet. Existing elder life
stage still covers both old and ancient, so no lifecycle enum/schema
change. Existing elder deprivation vulnerability retained and constitution
compared to its age-matched reference. Current gathering uses current
capacity; grandfathered holdings remain valid against lifetime capacity,
no silent resource deletion or extra gathering above current capacity.
Knowledge retention is unchanged, not a new teaching system. Existing
60–80-year mortal lifespan remains. Record age scaling in Pixel evidence.
Compare rpg-aging against rpg-parental-development, no production save
admission. A 1,000-year target is a stress test: current lab stops at 4098
active/8192 total history reservations, not biological extinction. Do not
raise limits blindly, drop archives or continue from a reset world.
