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


## Planned social, governance and military evidence extension (MVP)

Future schema versions must expose actual individual encounter/fight, trade, governance authorization, military service/rank and aggregate war events, linked by stable Pixel, settlement and conflict IDs. Annual and historical views include the full required statistics listed in [MVP.md](MVP.md#required-statistics-and-release-evidence) and [MILITARY_ECONOMY_CONTRACT.md](MILITARY_ECONOMY_CONTRACT.md), including both sides' strength components, rolls, casualty/impairment/desertion counts, disease, resources, civilian labor displacement and recovery. Individual fights are never reported as wars. Current v1 six-cause death array is unchanged; introduce new supported causes only with a versioned schema and accurate archive accounting. Distinguish unavailable/unimplemented from observed zero. No invented stats, no observer mutation, no duplicate event after replay. This is a planned telemetry requirement, not an existing feed.


### Planned war history and personal timelines

Expose a single authoritative war history with stable conflict IDs, actual participating governments, outcome and long-term consequences. Link each directly involved Pixel's timeline to the war with event year, role, side, documented survival/injury/desertion/death outcome and historical rank when applicable. Distinguish direct civilian exposure from military service and ordinary residence; never label an uninvolved resident a veteran. Show later recovery or impairment only from actual recorded changes. Preserve links across migration, demobilization, death and archival history; replay is idempotent. Report war rarity and recovery statistics from the lab evidence contract, distinguishing missing/unimplemented data from observed zero. This extension is planned, not part of the current v1 producer.

## Local receive-only collector

`python3 lab/observatory_device_relay.py OBSERVER_DIRECTORY/device.sqlite --world-id UUID < CAPTURE_FILE` consumes the existing PG_METRICS_V1 lines from an operator-controlled capture. Experimental mode is default; `--official` explicitly selects matching official telemetry, not official world creation. It persists accepted checkpoint generations transactionally, ignores exact retransmissions and refuses conflicting or regressive records and foreign world/rules/mode. Latest state retains its receipt time and unknown transport status; resident telemetry is not a complete lifetime archive. No serial commands, authenticated transport, public delivery or device qualification are supplied by this adapter.

Authenticated capture: `python3 lab/observatory_capture_auth.py sign --key-file PRIVATE_KEY --world-id UUID --official` converts trusted capture stdin into HMAC-SHA256 envelopes. `receive` requires the same key and `--database` and checks every envelope before committing. The key must be an owner-only 32-byte regular file; the signature authenticates the trusted capture host, not physical firmware. Unsigned official ingest and mixing unsigned/authenticated histories are refused. No key provisioning, network deployment or official launch performed.

Checkpoint history projection: `tools/observer_checkpoint_history.cpp` is a host-side offline copy reader compiled with the matching admitted PGID profile, not a new device runtime. It uses the independent identity manifest and existing semantic recovery, refuses degraded rollback, and emits only Pixel identity/last-observation and first-discovery JSON. The same projection consumes the already admitted PGIA disk history through its existing index and disk-backed name registry, preserving retired parents and cause records. Do not equate this with full continuous event history; the actual current disposable firmware still prohibits official worlds. No copy should be made from a concurrently written card; no world modification or deployment authorized.
