#pragma once
// A real optional lab policy, never a new default or a release rate.
// The same compile-time input must be bound to checkpoints and run metadata.
#ifdef PG_MILITARY_VOLUNTEER_FACES
#ifndef PG_LAB_MVP_WIRING_EXPERIMENT
#error "Military volunteer policy requires full MVP owner integration"
#endif
#if PG_MILITARY_VOLUNTEER_FACES < 1 || PG_MILITARY_VOLUNTEER_FACES >= 100
#error "Military acceptance faces must be 1..99, never automatic certainty"
#endif
#define PG_LAB_MILITARY_VOLUNTEER_RUNTIME_EXPERIMENT
#endif
