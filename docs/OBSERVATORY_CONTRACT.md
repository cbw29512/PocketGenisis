# Observatory telemetry v1
## Objective
First deliver an offline, read-only snapshot projection from actual verified save state. No networking, new RNG, simulator mutation, invented historical event or public exposure.
## Data schema
One UTF-8 JSON object per line after the literal prefix PG_METRICS_V1 followed by a space.
- schema_version: integer 1; rules_version: integer from the integrated checkpoint rules.
- world_id: 32 lowercase hexadecimal UUIDv4 digits; official: boolean. Test worlds stay visibly labeled.
- tick, checkpoint_generation, lost_gestations, food, water, wood, stone: unsigned decimal strings (uint64). Tick is the actual committed simulation clock, not elapsed real time.
- history_scope: "resident"; founder_count, living_descendants, recorded_deaths, recorded_live_births, fatal_births, active_pregnancies: nonnegative bounded integers.
- life_stages: five counts in enum order (infant, child, adolescent, adult, elder), excludes immortal founders.
- death_causes: six counts in DeathCause numeric order (starvation, dehydration, old_age, childbirth, disease, parental_childbirth); unknown_deaths separate.
Resource sums describe raw terrain stocks, not stored/cooked food, and are not cumulative production.
No undiscovered minerals, seed, credentials, names or invented unimplemented metrics. Scope will be revised with durable external history.
## State logic
After validated restore or successful verified checkpoint only, project a const World and validated identity. Output is bounded; invalid input or insufficient buffer returns failure and an explicit diagnostic, not a simulation error. No network retry or backlog on device in v1. Repeated snapshot identity = world_id + generation + tick. Identical retransmission is idempotent; conflicting or regressive records must be quarantined by future collector, never overwrite. Different world UUIDs cannot be merged. Checkpoint rollback and transport gaps must be reported by consumer. No inference that missing snapshot means no change. No public test-world publishing without approval.
## Acceptance
Host tests cover exact data, UUID, invalid metadata, insufficient buffers, immutable input, counts and large tick values. Compile target and measure serial overhead; verify exact state equality with projection on/off. Future relay authenticates ingress and marks stale, test-world and rollback status. Live website and browser broadcast consume read-only derived records; no commands to world. Telemetry cannot be a prerequisite for advancing or saving.
