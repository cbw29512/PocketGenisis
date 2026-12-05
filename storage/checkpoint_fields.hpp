#ifdef PG_LAB_GENESIS_ORIGIN_EXPERIMENT
#error "Legacy checkpoint cannot serialize Founder origin and biological age"
#endif
#pragma once
#ifdef PG_SKILLS_PROBE
#error "Skills require versioned active and archive codec, migration and qualification"
#endif
#ifdef PG_RPG_AGING_PROBE
#error "Aging rules require qualified persistent replay and inventory semantics"
#endif
#ifdef PG_PARENTAL_DEVELOPMENT_PROBE
#error "Parental development requires versioned citizen and archive persistence"
#endif
#ifdef PG_INHERITED_INTELLIGENCE_PROBE
#error "Inherited intelligence requires versioned citizen and archive persistence"
#endif
#ifdef PG_INHERITED_STRENGTH_PROBE
#error "Inherited strength requires qualified persistent inventory and citizen rules"
#endif
#if defined(PG_DEPRIVATION_CLOCK_PROBE) || defined(PG_INHERITED_CONSTITUTION_PROBE)
#error "Deprivation and constitution require versioned persistence and qualification"
#endif
#ifdef PG_INHERITED_PERCEPTION_PROBE
#error "Inherited perception requires qualified persistent citizen and archive rules"
#endif
#ifdef PG_INHERITED_ENDURANCE_PROBE
#error "Inherited endurance requires versioned citizen and archive persistence"
#endif
#ifdef PG_BUILDING_UPKEEP_PROBE
#error "Maintenance skill requires integrated schema 5; legacy checkpoints unsupported"
#endif
#ifdef PG_PORTABLE_SUPPLIES_PROBE
#error "Portable supplies require a versioned citizen, world and archive schema"
#endif
#ifdef PG_RESOURCE_MEMORY_PROBE
#error "Resource memory requires a versioned persistent citizen and history schema"
#endif
#include "world.hpp"
// The current canonical codec predates the optional Citizen drive fields.
// Fail closed rather than silently discard motivations or accept a probe
// save that would change the simulation after reload. Remove only when a
// versioned codec and explicit migration/replay tests cover these fields.
#if defined(PG_FATIGUE_PROBE) || defined(PG_REPRODUCTIVE_DRIVE_PROBE)
#error "Disposable Citizen drives are not supported by the canonical checkpoint codec"
#endif
#include "world_codec_fields.hpp"
