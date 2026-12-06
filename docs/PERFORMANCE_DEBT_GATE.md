# Existing engine performance debt
Owner paused the disposable Arm E control after year 70; do not resume with changed rules.
Measured year 28: 185 living, 12.27 s; year 58: 1050, 78.55 s; year 70: 1325, 146.95 s. These are segment elapsed times, not isolated CPU timings.

## Changes
- Reuse stable live slots in caregiver and utility projections; reject distant caregivers first.
- Legal adjacent land movement bypasses bounded BFS; no changes to detours, sanctuary or tile rules.
- Repair shelter regression fixture to exercise actual fatal injury and unknown-source rejection.
- Opt-in `PG_PROFILE_SEGMENTS=1` for disposable full-engine runs writes LAB_SEGMENT_TIMING diagnostics to stderr. Three disjoint measured intervals per completed tick: engine step, evidence.step, post-step accounting. Excludes pre-step ledger copy, setup, annual snapshot and durable publication. Report nanoseconds and tick count; do not claim timings cover total runtime. Profiling is not a gameplay flag and does not alter checkpoint identity.

## Gate
Exact-head host tests, golden horizon, consolidated qualification and device build must pass. Compare identical accepted seeds, geography and horizon on isolated control/candidate builds. Measure uninstrumented throughput separately from instrumented attribution. No speedup claim before measurements. Profile within the engine after identifying the dominant category; do not trade fidelity or evidence for speed. Preserve original stopped-run evidence; no deployment or long benchmark yet.
