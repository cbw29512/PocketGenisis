#pragma once
// Disposable host profile for one full-engine lab binary.
// Include before any core header. Do not define the economy layout flags
// here: core/integrated_profile.hpp owns those and rejects a prior definition.
//
// Left off, because they do not compose with this profile:
//   PG_NATURAL_BALANCE_LAB_PROBE conflicts with annual senescence mortality.
//   PG_WINTER_FORAGE_PROBE writes human winter food that lush browse replaced.
//   PG_WILDLIFE_PREY_SWITCH_PROBE is the predator path encounter::hunt replaces.
//   PG_ADVANCED_GEOLOGY_LAB_PROBE has no world_step mine, haul, or smelt call.
//   PG_ELECROW_GENESIS_TRIAL is the device trial, not this host profile.

#define PG_DISPOSABLE_SCALE_PROBE
#define PG_DISPOSABLE_4096_PROBE
#define PG_LAB_DISEASE_EVIDENCE
// Host-only optional wall-clock phase diagnostics; not a persisted law.
#define PG_LAB_PHASE_PROFILE

#define PG_INFANT_CARE_PROBE
#define PG_SHELTER_CONDITION_PROBE
#define PG_BUILDING_UPKEEP_PROBE
#define PG_HOUSING_OCCUPANCY_PROBE
#define PG_STONE_TOOL_BENEFIT_PROBE
#define PG_REALISTIC_GESTATION_PROBE
#define PG_SETTLED_FOUNDER_PROBE

#define PG_SCARCITY_EXPLORATION_PROBE
#define PG_CARE_TRIAGE_PROBE
#define PG_AGE_NUTRITION_PROBE
#define PG_RESOURCE_MEMORY_PROBE
#define PG_FAMILY_PROVISIONING_PROBE
#define PG_PORTABLE_SUPPLIES_PROBE
#define PG_LAB_EXTERNAL_SUPPLY_ACCOUNTING
#define PG_PORTABLE_USE_FIRST_PROBE
#define PG_DEPRIVATION_CLOCK_PROBE
#define PG_DAILY_SUBSISTENCE_PROBE
#define PG_SURVIVAL_PRIORITY_PROBE
#define PG_UTILITY_AI_PROBE

#define PG_INHERITED_ENDURANCE_PROBE
#define PG_INHERITED_PERCEPTION_PROBE
#define PG_INHERITED_CONSTITUTION_PROBE
#define PG_INHERITED_STRENGTH_PROBE
#define PG_INHERITED_INTELLIGENCE_PROBE
#define PG_RPG_BIRTH_ROLL_PROBE
#define PG_RPG_MATURATION_PROBE
#define PG_PARENTAL_DEVELOPMENT_PROBE
#define PG_RPG_AGING_PROBE
#define PG_SKILLS_PROBE
#define PG_MORTAL_APTITUDE_PROBE
#define PG_AGE_FERTILITY_LAB_PROBE
#define PG_ANNUAL_FAMILY_PROBE
#define PG_LAB_FAMILY_EVIDENCE
#define PG_LAB_TECHNOLOGY_EVIDENCE
#define PG_LAB_FARM_WORK_EVIDENCE
#define PG_LAB_CAREER_EVIDENCE
#define PG_ANNUAL_SENESCENCE_PROBE
#define PG_LAB_PRIMITIVE_MORTALITY

#define PG_RESERVE_GOAL_PROBE
#define PG_FOOD_BATCH_PROBE
#define PG_FOOD_DRYING_PROBE
#define PG_STORE_USE_PROBE
#define PG_MORTAL_FARMING_PROBE
#define PG_FARM_APPRENTICE_PROBE
#define PG_FARM_SEED_SUPPLY_PROBE

#define PG_WILDLIFE_BREEDING_PROBE
#define PG_HABITAT_ECOLOGY_PROBE
#define PG_WILDLIFE_TOLERANCE_PROBE
#define PG_WILDLIFE_BUDGET_PROBE
#define PG_AQUATIC_HABITAT_PROBE
#define PG_WILDLIFE_MOVEMENT_BUDGET_PROBE
#define PG_WILDLIFE_SPECIES_CLOCK_PROBE
#define PG_WILDLIFE_PARTIAL_RATION_PROBE
#define PG_ROOTED_FORAGE_PROBE
#define PG_WILDLIFE_CONDITION_PROBE
#define PG_LUSH_FOUNDING_PROBE
#define PG_DIFFUSE_LAND_WATER_PROBE
#define PG_LAND_WATER_BUDGET_PROBE
#define PG_PHYSICAL_SURFACE_PROBE
#define PG_LAB_SANCTUARY_RESOURCE_FIX
#define PG_WILDLIFE_ACCESS_PROBE
#define PG_WILDLIFE_ESCAPE_PROBE
#define PG_WILDLIFE_AGE_PROBE
#define PG_WILDLIFE_ENCOUNTER_PROBE
#define PG_WILDLIFE_CAUSE_EVIDENCE

#define PG_EXCEPTIONAL_FALL_PROBE
#define PG_ANNUAL_WORLD_EVENT_PROBE
#define PG_D1000_RESEARCH_PROBE
#define PG_GARDEN_SANCTUARY_PROBE

// A single explicit integration candidate, not a qualified or default
// runner. Require the caller to choose the existing conflict parameters;
// never silently use the stress-fixture coefficients as balance values.
#ifdef PG_LAB_MVP_WIRING_EXPERIMENT
#if !defined(PG_CONFLICT_GATE_FACES) || !defined(PG_CONFLICT_ESCALATION_FACES) || !defined(PG_CONFLICT_MAX_DAMAGE)
#error "MVP wiring requires explicit existing conflict policy coefficients"
#endif
#define PG_LAB_GENESIS_ORIGIN_EXPERIMENT
#define PG_LAB_FAMILY_WINDOW_EXPERIMENT
#define PG_LAB_HIGHER_FERTILITY_EXPERIMENT
#define PG_LAB_PERSONALITY_DEVELOPMENT_EXPERIMENT
#define PG_LAB_PERSONALITY_PARENTHOOD_EXPERIMENT
#define PG_LAB_FOOD_MOISTURE_EXPERIMENT
#define PG_LAB_CAREER_TIME_EXPERIMENT
#define PG_LAB_WORD_KNOWLEDGE_EXPERIMENT
#define PG_LAB_SPARSE_RESEARCH_EXPERIMENT
#define PG_LAB_DISEASE_INTRODUCTION_EXPERIMENT
#define PG_LAB_WILDLIFE_FATALITY_EXPERIMENT
#define PG_LAB_SHARED_HAZARD_EXPERIMENT
#define PG_LAB_WORK_ACCIDENT_EXPERIMENT
#define PG_LAB_PREDATOR_RUNTIME_EXPERIMENT
#define PG_LAB_COMBINED_HAZARD_EXPERIMENT
#define PG_LAB_CONFLICT_RUNTIME_EXPERIMENT
#define PG_LAB_COMBINED_CONFLICT_EXPERIMENT
#define PG_LAB_RECOVERY_RUNTIME_EXPERIMENT
#define PG_LAB_WATER_TREATMENT_EXPERIMENT
#define PG_LAB_FARM_POSITION_EXPERIMENT
#define PG_LAB_HARVEST_EVIDENCE
#define PG_LAB_RAW_HIDE_EXPERIMENT
// This separate opt-in accepts a calibrated/owner-supplied D100 policy.
// Neither compilation nor the normal full-engine profile grants a rate.
#ifdef PG_MILITARY_VOLUNTEER_FACES
#if PG_MILITARY_VOLUNTEER_FACES < 1 || PG_MILITARY_VOLUNTEER_FACES >= 100
#error "Military acceptance faces must be 1..99, never automatic certainty"
#endif
#define PG_LAB_MILITARY_VOLUNTEER_RUNTIME_EXPERIMENT
#endif
// Reuse the existing versioned environmental and annual-event owners.
// Reserved catastrophe proposals remain explicitly non-executing.
#ifndef PG_LAB_SPECTRUM_EXPERIMENT
#define PG_LAB_SPECTRUM_EXPERIMENT
#endif
#ifndef PG_LAB_THERMAL_EXPERIMENT
#define PG_LAB_THERMAL_EXPERIMENT
#endif
#endif

// PG_LAB_FAMILY_WINDOW_EXPERIMENT is an opt-in host calibration profile.
// Its persistent conception stamp changes checkpoint and history identity.
// PG_LAB_SPECTRUM_EXPERIMENT is a separate host-only candidate. Its
// checkpoint identity differs; catastrophic/reserved faces remain no-effect.
// Selected by the unified development candidate above, never by default.

// Opt-in only: build with -DPG_LAB_FOOD_MOISTURE_EXPERIMENT to compare
// actual full-world behavior. Ordinary lab and firmware rules stay intact.
#ifdef PG_LAB_FOOD_MOISTURE_EXPERIMENT
#define PG_FOOD_MOISTURE_PROBE
#endif
