# Physical scale and subsistence contract — approved 2026-11-29

## Owner decision
Each terrain cell represents a 1 km by 1 km horizontal footprint. The
existing 100 by 60 grid covers 6,000 square kilometres including water;
this is not a claim that all 6,000 cells are habitable or productive land.
Adjacent orthogonal cell centres are one kilometre apart. The terrain
cell is an aggregate geographic patch, not a single tree, meal or house.

## State and units
- Immutable geography: cell side 1000 m, area 1,000,000 m²; coordinate
  bounds and map dimensions unchanged. New physical calibration must
  bind its version to founding metadata, checkpoints and lab manifests.
- Existing uint16 Tile food/water/wood/stone remain abstract stocks until
  the corresponding physical unit and capacity are defined. Do not
  reinterpret or multiply current inventory values on restore.
- Candidate nutrition schema must separate consumption demand from
  deprivation exposure and injury. Record age/activity and real intake;
  food energy, potable water and material mass require explicit units.
- Candidate ecology schema must distinguish standing edible stock from
  sustainable production, accessible harvest, spoilage, wildlife use,
  water availability and human extraction. Productive area can be less
  than the full cell. No universal minimum stock or population quota.
- Candidate movement schema needs intra-cell location or journey
  progress, elapsed time, terrain and effort. A tick is about 12.2
  biological minutes (365-day reference year); existing one-cell-per-
  tick movement is not yet physically calibrated. No silent speed change.

## Definition of done
1. Establish reference demand/yield/harvest budgets with cited ranges,
   assumptions and uncertainty for each existing biome. An ordinary
   productive tile with accessible water should support one healthy
   individual under ordinary conditions, with potential harvestable
   surplus; no guarantee in drought, winter, or depleted terrain.
2. Verify actual resource conservation: opening stock + real production
   + transfers in = closing stock + consumption + transfers out + losses.
   Keep stored resources separate from natural stocks. No free meals,
   free vessels, regeneration floors or artificial fertility increases.
3. Proactive foraging, observed resource memory, bounded exploration,
   gathering, preparation and family care must spend real actions and
   consume real stocks. Age, health and caregiving affect feasible work.
4. Reproduction uses real eligibility, realistic gestation and recovery;
   no target headcount. Preserve mortality from genuine hazards.
5. Compare matched starting maps and seeds with rules-15 baseline and
   isolated interventions, including unsuccessful runs. Measure age
   cohort survival, actual intake, local scarcity, reserve balance,
   movement, births, deaths, work and environmental impact. Measure
   target memory, throughput and save/restore before device activation.
6. Version any changed rules and persistence; keep existing rules-15
   world and history intact. New geography interpretation is approved,
   but legacy stock and movement formulas are not yet calibrated.

## Initial arithmetic audit (existing abstract rules)
One adult accrues one hunger point/tick; one food debit removes 12
points. Nominal annual demand is 43,200/12 = 3,600 units before cooking
or other interventions. Normal grassland natural cap is 100 units;
unmodified annual food renewal potential is (2+2+1+0)*180 = 900 units.
These are code-derived abstract quantities, not real yields. The mismatch
must be investigated in combination with other food sources, seasonal
storage, access, and realistic demand rather than applying a blanket
multiplier. Do not infer human carrying capacity from these numbers.
