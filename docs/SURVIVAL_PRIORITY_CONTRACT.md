# Survival priority contract — Rule of Three
Owner direction: immediate air/physical safety, dangerous exposure, water, food, adequate reserves, then discretionary development. Priorities are conditional, not a scripted daily schedule or deterministic time of death.

## Inputs and state
Existing authoritative Citizen hunger/thirst (0..100), health, age, fatigue, carried stocks, local resources, caregiver requests, and settlement reserve target are reused. No duplicate needs or persistent fields in this increment. Future hazard assessment is transient: immediate life danger, dangerous exposure, hydration urgency, nutrition urgency. Hazard producers must derive those facts from actual environmental and actor state, not names of biomes. The common selector returns the highest active priority or none. Present runtime only supplies hydration/nutrition; do not activate environmental hazards before physical terrain, traversal and exposure are modeled.

## Clock and physiological constraints
Owner reference scales: 3 minutes air, 3 hours adverse exposure, 3 days water, 30 days food. These are rough relative triage references, not lethal countdowns. The 43200 ticks/year baseline gives ~12.17 simulated minutes/tick on a 365-day year; acute oxygen danger is sub-tick. Require event/substep resolution for acute hazards before implementing drowning. Do not rescale the world clock or existing deprivation thresholds in this change. Future injury rates need age, constitution, health, exertion, temperature, safe-water quality, and actual duration; immortal founders remain nonlethal but can be incapacitated.

## Flow
1. Immediate danger interrupts discretionary actions and lower-priority needs. Resolve safe movement or mitigation through existing movement/action budget; unavailable action is not a license to teleport.
2. Dangerous thermal/weather exposure: seek actual protection when necessary, not build shelter on every safe tile.
3. At existing urgent threshold 12, thirst outranks hunger when both urgent. If thirst not urgent, urgent hunger wins. Existing fallback may satisfy the other urgent need when the first cannot be met. No water or food created. Preserve care and founder travel restrictions. Apply same choice to self, dependent, incapacitated founder and proactive resource-memory search when both supplies are needed.
4. Existing portable-use-first and reserve-goal policies limit gathering and release work; their unit and integration tests must still pass.
5. Existing rest, work, teaching, discovery and exploration remain conditional on actual eligibility. Do not claim new occupations or knowledge propagation.

## Future environmental scenarios
Ocean: breathing danger if submerged, otherwise dangerous exposure or inability to reach safety; seek actual shore/flotation/boat. Salt water is not potable. Freshwater lake: drowning/exposure may still take precedence; hydration is only low priority when safe accessible drinking water and adequate hydration actually exist. Freshwater may be contaminated. Fish habitat overlay is not an ocean or swimmable lake. Safe land: no hazard flag merely for lack of a building. Future space vacuum, fire, injury and extreme temperatures use the same selector, with explicit producers and action handlers.

## Qualification
Unit tests for hazard precedence, safe context, urgent food alone, urgent water vs greater hunger, and no urgent needs. Integration tests for actual single debit, unavailable water fallback, dependent and founder assistance. Retain existing profiles for paired comparison; no production save migration. This is a decision-priority increment, not implemented drowning, weather injury, potable water treatment, or lifespan calibration.
Reference: New Zealand Civil Aviation Authority survival guide https://www.aviation.govt.nz/assets/publications/gaps/survival.pdf (rule of threes as approximate priorities).
