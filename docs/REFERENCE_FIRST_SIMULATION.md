# Reference-first simulation architecture

Owner direction: reuse established simulation principles before inventing or tuning mechanics. The target is an emergent permanent civilization on Elecrow, with NucBox as the accelerated laboratory. Preserve existing worlds, ledgers, deterministic behavior, compact aggregate wildlife, and no automatic resurrection or population targets.

## Verified reference models

| Reference | Documented mechanism | Pocket Genesis adaptation |
|---|---|---|
| [USGS Soil-Water-Balance](https://www.usgs.gov/software/soil-water-balance-swb-estimating-groundwater-recharge) | Gridded daily soil water balance, precipitation and temperature-driven recharge | Integer water budget with finite storage, recharge, runoff and losses; distinguish accessible drinking water from soil moisture and aquatic habitat |
| [USGS water cycle](https://www.usgs.gov/special-topics/water-science-school/water-cycle) | Precipitation, infiltration, springs, snowmelt, groundwater, evapotranspiration | Diffuse terrestrial water availability; surface channels are not the sole source |
| [Madingley ecosystem research](https://pmc.ncbi.nlm.nih.gov/articles/PMC5046893/) | Cohorts sharing functional traits; body mass, metabolism, feeding, reproduction, growth, mortality and dispersal | Compact species cohorts with energetic condition, diets and resource budgets instead of individual wildlife objects |
| [NetLogo Wolf Sheep Predation](https://ccl.netlogo.org/netlogo/models/WolfSheepPredation) and [Docked Hybrid](https://ccl.northwestern.edu/netlogo/models/WolfSheepPredation%28DockedHybrid%29) | Grass regeneration, energy intake, predator-prey dynamics; individual versus aggregate comparison | Reference laboratory model for verifying resource transactions and aggregate approximations |
| [NetLogo Sugarscape](https://ccl.northwestern.edu/netlogo/models/Sugarscape2ConstantGrowback) | Local agent movement and replenishing spatial resources | Pixel resource-seeking reference |
| [RimWorld nutrition](https://rimworldwiki.com/wiki/Nutrition) and [food types](https://rimworldwiki.com/wiki/Food_types) | Different nutritional needs and edible resource types | Separate grazing, browsing and edible food categories; no assumption that all vegetation is human food |
| [Dwarf Fortress aquifers](https://dwarffortresswiki.org/index.php/Aquifer) | Subsurface water sources | Source discovery and wells; do not adopt unlimited water as physical truth |
| [Timberborn developer account](https://www.gamedeveloper.com/design/deep-dive-timberborn-s-water-mechanics) | Water-driven moisture gradients on adjacent land | Lightweight spatial moisture and irrigation feedback, not a full fluid solver |
| [Eco biomes](https://wiki.play.eco/en/Biomes) and [animals](https://wiki.play.eco/en/Animals) | Climate ranges, habitat changes, harvesting and population consequences | Local suitability, land-use feedback and ecological consequences |
| [The Sims 4 Seasons](https://www.ea.com/ea-studios/motive/news/seasons-release) | Seasonal weather affects daily activities | Agent needs and weather-aware activity; not a documented physical water-cycle model |

## Implementation order

1. Audit existing transactions against references; identify reuse versus replacement. Separate data schema, state ownership, units, update cadence, conservation and extinction behavior before code.
2. Water: use an explicitly conserved conceptual water budget. Local precipitation/recharge is possible on any land tile; accessible storage remains finite and may reach zero. Keep current diffuse-land-water candidate isolated as a simple proxy, not a validated physical model. Preserve matched founding states in comparisons.
3. Vegetation: distinguish edible human harvest from grass/browse and other animal food. Select minimal state only after an actual Elecrow memory budget audit.
4. Wildlife: aggregate by species and energetic condition; adapt published cohort principles; verify against simple reference predator-prey models. No fixed survival quotas. Use existing lab species ledger.
5. Pixels: reference needs, learning, movement and decision models; link to actual local supplies, seasonal conditions and technology. Avoid replacing already functioning mechanisms without evidence.
6. Marine life, predator encounters, agriculture, civilization and persistent history use the same reference-first workflow.

No source code or assets copied from commercial games. Check license for any third-party implementation before reuse; scientific papers and example models do not imply permission to redistribute implementation code. The cited models are established references, not validation of our fictional-world calibration. Use short paired tests for diagnostics, larger runs only for qualification. Do not claim production readiness until the existing gates pass.
