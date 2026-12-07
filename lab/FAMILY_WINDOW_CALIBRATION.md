# Statistical reproduction calibration

## Scope

Opt-in host experiment: compile the existing full-engine runner with
`-DPG_LAB_FAMILY_WINDOW_EXPERIMENT`. Do not enable the new policy on the
device or silently resume a checkpoint from the 20-mortal control.

The 100-year matched control observed 196 actual mortal initiation draws,
38 successes, 36.21 expected successes and 35 delivered mortal children.
119 of 154 births came from the Garden. The experiment changes opportunity
admission, not the age-fertility curve, dice distribution or gestation law.

## Canonical state and parameters

- The existing Citizen owns one new absolute `last_conception_tick` stamp.
  Zero means no actual initiation yet. A failed or successful die consumes
  that initiator's annual opportunity; an eligibility rejection does not.
  The stamp follows identity through compaction, the death archive and
  checkpoint round trips.
- Existing World pregnancies remain authoritative for parental busy status.
- `core/family_rules.hpp` defines the host candidate's named integer
  thresholds and window length. Values are exported in run.meta and mixed
  into checkpoint/history identity. A changed calibration starts a new
  matched experiment, rather than resuming a different set of rules.
- The unchanged age-fertility anchors remain in `core/age_fertility.hpp`.
  The existing 5–45% motivation range is retained; actual D1000 winning
  faces are adjusted by the lower parent's fertility in basis points.

## Logic

1. Open a deterministic, staggered 12-pulse window per adult per calendar
   year, with each pulse 600 ticks apart. Start slots fit within that year.
2. Check health, hunger, thirst, fatigue, access to real food and fresh water,
   adult age, gestation admission and local eligible partners.
3. On an ordinary survival action immediately before an eligible pulse,
   a healthy, free adult may seek a nearby partner using existing land
   movement. Urgent survival, caregiving and rest retain priority.
4. Require the actual meeting within the configured two-step land path.
   Resources may be on the current tile, a reachable tile within awareness,
   or in unexpired carried supplies. No resources are granted or debited
   merely to check access.
5. If rejected, emit a reason and retry on a later pulse within the window.
   Age exclusions are recorded only at nominal window opening.
6. If admitted, make the existing deterministic D1000 draw, record its exact
   odds/outcome, and stamp the initiator regardless of success.
7. Only a successful draw schedules a real gestation. Both parents become
   busy through the existing lifecycle; no overlapping pregnancy, instant
   child, forced population growth or invented resource transaction.

## Evidence and acceptance

- Existing conception-rolls.csv stays unchanged in schema.
- New conception-rejections.csv records tick, year, initiator_id and reason.
  These are eligibility observations, not failed probability trials. A
  person may have several rejections; the denominator for dice calibration
  is the actual roll count only.
- Reconcile expected success as the sum of winning_faces/total_faces per
  actual draw. Check unique (initiator_id,year) for mortal rolls.
- Compare mortality, births by parent type, opportunity/rejection counts,
  age-specific fertility, population trajectories and CPU/RSS/evidence size
  against the same accepted seeds 1–3 under the 20-mortal control.
- Validate no repeated die after checkpoint reload, actual reachable
  resource access, blocked water paths and ordinary movement.
- No claim that the new population curve is historically calibrated until
  the matched 100-year experiments complete. Mortality, technology-linked
  longevity, full event execution and all-metric certification remain
  separate qualification work.
