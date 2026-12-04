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
The first pre-marine 25-year natural-world trials had zero fish catches, so they
did not exercise moisture relief. Physical maps keep Pixels on land while fish
live in mapped river, lake and ocean tiles. The full-engine candidate now permits
a paid catch from an immediately adjacent mapped water tile while the Pixel
remains on a land bank. The focused scenario uses an ocean shoreline and verifies
the Pixel does not enter the water.
A four-seed integrated shoreline-meal test requires exactly one paid catch,
hunger relief of 12 after normal need accrual, and thirst of 10 in control versus
7 in the moisture candidate. It also round-trips the full checkpoint. This proves
the meal transaction and its moisture effect; it does not prove a population-level
survival benefit.

## 2026-12-04 — Marine fishing and saltwater separation
Physical ocean tiles now initialize a separate marine fish habitat with 6–8
fish per ocean tile and an independent forage budget. Ocean fish remain part of
the conserved fish ledger, reproduce and migrate only within connected mapped
water bodies, and can be caught from an adjacent land shoreline. Pixels never
occupy water to fish. The full-engine scenario verifies the 6–8 starting range
for every marine tile and confirms the fisher remains on land.
The drinking-water transaction rejects ocean tiles even if a test or corrupted
state places a nonzero Tile.water stock there. Physical drinking search returns
reachable land tiles with existing local water stock only; it does not select
raw river/lake tiles. Fish food moisture is a food effect, not permission to
drink saltwater.

## 2026-12-04 — Four-seed 25-year matched-world results
The current full-engine matched-world workflow completed 25 years for requested
seeds 1, 2, 5 and 42, with annual checkpoint reloads. Cumulative fish catches
at year 25 were:

| Seed | Control catches | Candidate catches | Control mortal descendants | Candidate mortal descendants | Control total Pixels | Candidate total Pixels |
|---:|---:|---:|---:|---:|---:|---:|
| 1 | 75 | 32 | 2 | 2 | 4 | 4 |
| 2 | 17 | 12 | 3 | 2 | 5 | 4 |
| 5 | 16 | 14 | 2 | 2 | 4 | 4 |
| 42 | 201 | 215 | 2 | 2 | 4 | 4 |

The two immortal Founders are separate from `living_mortals`; total Pixels
equals mortal descendants plus those two Founders. The evidence logger now
prints both counts and labels adult descendants separately. All eight year-25
outcomes reported zero starvation deaths and zero dehydration deaths; all four
matched-world jobs passed annual checkpoint restoration. The candidate did not
consistently increase fishing: it caught fewer fish in seeds 1, 2 and 5, and
more in seed 42. Fish catches are behavior/exposure evidence, not a direct
measurement of moisture relief or proof of improved survival. Total populations
remained very small (four or five Pixels), so these four worlds are functional
regression evidence, not sufficient population or dehydration calibration.
Keep the moisture rule isolated and opt-in pending broader multi-seed and
longer-horizon review.

## 2026-12-04 — Potable-water safety gate
Raw river, lake and pond-like Surface::lake inventory is not automatically
potable. Pixels cannot stand on or debit a water tile directly, and the current
drinking transaction does not draw raw surface stock from an adjacent bank.
A positive Tile.water value on a river/lake tile is not evidence of safe water.

The current engine has no authoritative contamination, water-quality or
potable-water designation, and no qualified boiling/filtration/purification
transaction. Therefore raw surface water remains unavailable to Pixel drinking
until those mechanics exist. The existing land Tile.water stock remains
the current abstract drinkable-water inventory for the simulation. It is not a
verified well or physical groundwater model, and contamination in that local
stock is not simulated; the current contract assumes it is potable. This is a
simplifying model assumption, not a real-world safety guarantee. Wells and
treatment remain runtime capabilities to wire through real source, stock, cost
and consumption transactions. Ocean saltwater is never potable without an
actual treatment process.


## Saltwater is not freshwater inventory
Ocean tiles carry marine fish and saltwater surface identity, but their
Tile.water freshwater stock and terrestrial food/wood/stone stocks are zero.
The physical-surface validator enforces this invariant. World admission counts
accessible land freshwater separately from marine fish, and wildlife water
transfers cannot draw drinking stock from the ocean. Marine forage and fish
support do not debit or create human drinking water.
