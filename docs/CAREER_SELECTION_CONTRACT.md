# Personality-driven career selection candidate

Owner requirement: personality modifies choices throughout life, never dictates an occupation. Existing career_policy owns annual review, displacement and retirement; labor_demand owns measured staffing and transfer admission. The current full-engine aptitude profile already uses a probabilistic initial adult inclination; legacy choose_purpose is deterministic. Neither is a real occupation assignment. Preserve both profiles and their replay until versioned integration.

## State and decisions

The candidate in core/career_selection.hpp takes a bounded list of actual occupation options, sorted by stable nonzero role ID, with local required/staffed labor, existing effective aptitude, availability, qualifications and actual training availability. The caller supplies living adult mortal admission and ability to seek work after survival priority. No new persisted fields or occupation IDs are introduced. No vacancy, inaccessible training, unavailable role, or blocked work seeking means no eligible option. A candidate cannot grant a job, qualification, experience or material.

For each eligible option, derive provisional trait-free readiness from local vacancy proportion and aptitude (1–100); apply the existing lifecycle personality intent factor exactly once and the shared d100 allocator. All positive eligible choices remain possible. No eligible options means no decision; one means no roll; multiple require one actual supplied die. The receipt contains the selected registry ID, baseline weights, trait factors, eligibility and effective face counts. Caller must record actual role IDs and context with the receipt, not merely list positions.

## Runtime integration gates

Use actual role availability, capacity and training from the occupation registry. Distinguish training applicants from qualified productive workers, and never transfer a worker solely because their preference roll succeeded. Recheck labor_demand::can_transfer at commitment, reserve real vacancies/training, maintain earned experience and qualification, and record actual acceptance/rejection and occupation entry/exit ticks. Existing annual review probability, experience retention, retirement and legacy precision remain unchanged; do not convert rare 0.1% annual review into a 1% d100 floor. Version changes and durable review stamps must precede activation. No forced jobs, staffing targets, founder work or observer-driven decisions.

Tests cover exact d100 distributions for differing personalities, stronger actual demand and aptitude, empty/single choices, blocked survival/age, unavailable training, duplicate roles and existing essential-role transfer guard. Weights are provisional simulation choices, not research-calibrated effect sizes. CI and real registry/runtime integration pending. Frozen benchmark, default runtime, checkpoints and firmware unchanged.


## Origin-aware annual review

The career policy exposes review_with_origin with actual arrival tick and initial biological age, using the same age-keyed decisions and review stamp. The legacy ordinary-birth API delegates with zero offset. A Genesis-created 18-year-old may enter the workforce at arrival (including tick zero or a recovery cohort); subsequent review uses biological birthdays. The authoritative lifecycle must supply validated origin and durable stamps, reserve real jobs and commit decisions atomically before activation. Regression fixtures are submitted; no active occupation changes.

## Employment admission transaction

The host candidate in core/career_employment.hpp introduces explicit unassigned/training/employed/retired state, stable role ID, entry tick and review stamp, distinct from Purpose. It composes the existing personality-weighted choice and essential-worker transfer guard with live qualified worker places and separate training capacity. The caller provides real local role access/knowledge, aptitude, qualification, survival and alive status; no catalog flag alone creates a vacancy. A successful reservation precedes all non-fallible state/capacity updates. Founders, children, unavailable work, filled training, essential worker transfers and failed evidence reservations are rejected. Training never counts as qualified staff. The new host fixture checks entry at Genesis arrival and ordinary adulthood, transfer accounting and refusal paths. This is the executable admission boundary, not a persisted runtime registry: actual facility producers, role-specific training completion, death/displacement/retirement release, annual review commitment, durable employment history and codecs still must be wired before enabling an experimental runner. No official profile or benchmark changes.
