# Food moisture: disposable full-engine experiment

## Objective and state contract
Only an actual freshly caught fish consumed by an eligible Pixel receives the
provisional three-point intrinsic moisture relief. Hunger relief remains 12.
There is no extra drinking-water stock debit, no new resource production, no
new persistent Citizen field and no random draw. Untyped food and stored meat
remain unchanged pending a typed composition ledger. Dried food has zero
candidate moisture. These are simulator need points, not litres or physiology.

Control uses PGLF rules 1. The opt-in lab experiment uses rules 2 and mixes
the moisture rule version and coefficient into the composite profile identity.
Both retain the same wire layout. Cross-profile admission fails explicitly.
Existing firmware and ordinary full-lab builds do not enable the candidate.

## Qualification
The paired workflow tests actual paid fish transactions and runs the same four
requested seeds for 25 years with annual checkpoint reload and exact roundtrip.
Record accepted seed, adult/mortal counts, causes of death and cumulative fish
caught. Fish caught is exposure evidence, not a measured sum of moisture relief;
if no fish are caught, the natural comparison is not evidence of effect size.
Do not infer calibration or effectiveness solely from mortality differences.
The test is disposable host CI, not physical Elecrow or NucBox timing evidence.
No automatic migration of saves or production deployment.


## 2026-12-04 — Shoreline access correction
The first four 25-year natural-world trials completed with zero fish caught in both
control and candidate, so those trials did not exercise moisture relief. Physical
maps place freshwater fish in river/lake tiles, while Pixels are land-only. The
candidate now permits one actual fish catch from an immediately adjacent
river/lake tile while the Pixel remains on a land bank. Search and consumption
use the same shoreline rule; ocean fish and standing on water are not allowed.
A four-seed integrated scenario now requires exactly one paid catch, hunger
relief of 12 after the normal annual need accrual, and thirst of 11 in control
versus 8 in the moisture candidate. It also round-trips the resulting full
checkpoint. Natural-world 25-year trials remain necessary to measure how often
the AI discovers and uses this option; the seeded scenario proves mechanics,
not population-level benefit.


## 2026-12-04 — Marine fishing and saltwater separation
Physical ocean tiles now initialize a separate marine fish habitat with a
higher starting fish density than rivers/lakes and an independent forage
budget. Ocean fish remain part of the conserved fish ledger, reproduce and
migrate only within connected mapped water bodies, and can be caught from an
adjacent land shoreline. Pixels never occupy water to fish.
The drinking-water transaction rejects ocean tiles even if a test or corrupted
state places a nonzero Tile.water stock there. Ordinary drinking search returns
reachable land banks only. Fish food moisture is a food effect, not permission
to drink saltwater.

## 2026-12-04 — Freshwater drinking from shore
A Pixel may now drink from a mapped river or lake while remaining on adjacent
land. The search returns the reachable bank, and the paid consumption transaction
debits exactly one unit from the selected freshwater tile only when its existing
Tile.water stock is positive. If the bank itself has local freshwater stock,
that local stock is consumed first. Ocean tiles are never eligible, including
when an adversarial test inserts a nonzero water value.

The current eligibility rule is mapped freshwater classification plus positive
stock. Water quality, pollution and contamination are not yet represented, so
this does not prove that every river or lake is safe. A future water-quality
mechanic must gate the same source-selection and debit boundary. Pond-like sinks
currently use the existing Surface::lake classification. The freshwater and
integrated checkpoint identities were advanced so earlier saves cannot silently
resume under the new drinking rule.


## Saltwater is not freshwater inventory
Ocean tiles carry marine fish and saltwater surface identity, but their
Tile.water freshwater stock and terrestrial food/wood/stone stocks are zero.
The physical-surface validator enforces this invariant. World admission counts
accessible land freshwater separately from marine fish, and wildlife water
transfers cannot draw drinking stock from the ocean. Marine forage and fish
support do not debit or create human drinking water.
