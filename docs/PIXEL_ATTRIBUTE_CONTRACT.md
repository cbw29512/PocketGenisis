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
