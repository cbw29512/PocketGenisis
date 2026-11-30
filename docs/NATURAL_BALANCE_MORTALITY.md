# Natural balance and longevity contract
Owner-approved 2026-11-30. Applies across PocketGenesis systems.

## Fundamental world law
Natural balance, not forced balance. Every advantage can introduce consequences;
modest skew, adaptation, prosperity, migration, decline, recovery and extinction
are legitimate. Never create hidden subsidies, mortality multipliers based merely
on population, or a target population to force equilibrium. Resource competition,
actual crowding, sanitation, pollution, food, water, and disease act through
their own measured local mechanisms. Technology may improve these conditions and
may also reduce natural age-related mortality where actually accessible.

## State and lifecycle
Use existing stable citizen ID, birth tick, world seed, ticks_per_year and health.
The two founders are immortal and remain exempt from death. No assigned lifespan
or maximum age in the proposed annual senescence path. Natural mortality
aggregates otherwise unmodeled biological deterioration; explicit causes of
death keep their existing health, provenance and archive mechanics. Never count
the same cause twice. No new saved fields in the isolated candidate.

## Candidate calibration
The new core/natural_balance_mortality.hpp is an integer-only conditional annual
hazard kernel. At birthday a, q = 1 - S(a)/S(a-1), with normal survival
S(a) at a provisional median and standard deviation seven years. The table uses
parts per billion and a monotone nonfatal upper-tail plateau beyond median+60.
Example medians 45, 55, 80 and 100 are experimental, not historical estimates.
An age 80 median gives approximately one in 1.014 billion surviving through the
122nd birthday check. The annual birthday roll remains isolated from other RNG.
No population-only hazard is introduced. Technology-derived median is a caller
input, not a calendar-era switch; no authoritative mapping exists yet.

## Integration / Definition of Done
- Preserve existing authoritative mortality ordering, stable IDs, death archive,
  founder immunity and deterministic birthday cadence.
- Derive accessible longevity technology from actual local knowledge/capability;
  do not use global discovery history alone. Explicitly model access and loss.
- Keep starvation, dehydration, disease, combat and other explicit hazards
  separate; add pollution only through measured exposure with no duplicated risk.
- Version the simulation rules and prove replay/checkpoint behavior; do not
  silently load a saved world under different rules.
- Run existing host regression tests and multi-seed full-world NucBox cohorts,
  recording birth and death causes, age quantiles, density, stocks and technology.
- Build and measure the actual Elecrow trial (RAM, flash, timing), then upload
  only the verified revision to the physical board. Preserve existing world.
- Do not activate candidate before these gates; existing senescence remains
  authoritative. This branch does not claim a device update or production readiness.
