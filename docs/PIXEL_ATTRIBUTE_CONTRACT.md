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
