# CI-01 — Qualification optimization

Baseline: WP01 PR #49 head 6eeef27, Elecrow run 46929385706. The six serial
firmware builds took 45m47s (job 143633564713); integrated Genesis trial
took 5m55s (job 143633564821). Slowest serial compile was 8m46s.
These are observed old timings, not promised matrix timings.

## Workflow policy

- Use draft PRs for work in progress; host regression checks continue.
  Firmware/checkpoint jobs are deferred and their final qualification
  gates explicitly fail with a draft diagnostic. NucBox smoke is deferred.
- Batch changes locally or in a draft. Mark ready at a work-package boundary.
  Ready/synchronize events rerun the qualification for the current candidate.
- Every ready non-documentation PR runs all six firmware configurations,
  the Genesis trial, and all ten mutation shards at the original PR case
  counts. Only a diff composed entirely of docs Markdown and root README.md
  may skip heavy firmware/checkpoint checks; unknown paths run full CI.
- Before merge, verify the latest candidate and current base; no cancelled,
  skipped, missing, old-revision or draft checks count as actual qualification.
  For a docs-only PR verify the successful selector result and actual diff.
- GitHub integration branch was reported unprotected at CI-01 inspection.
  Workflow gates are not server-side merge enforcement. Until repository
  rules require the aggregate gates and host checks, maintainers must enforce
  the exact-revision policy manually. Do not merge on a green badge alone.
- Preserve all firmware artifacts, mutation counts and deterministic checks;
  no device upload or official-world changes.

## Cache policy

Pinned PlatformIO 6.1.18, platform/config hash, runner image/architecture,
and environment-specific library caches. Native PlatformIO object cache
is restricted to identical Git trees and environments for initial rollout.
No restored firmware binaries or broad .pio/build cache. Cross-source
object reuse remains deferred until cold/warm equivalence is established.
Packages and pinned libraries can be reused across compatible revisions.
PR caches may be scoped to their merge ref; cross-PR hits are not guaranteed.

## Acceptance evidence (open until executed)

- CI-01A: verify cache miss and subsequent hit; compare cold/warm results.
- CI-01B: verify all six matrix jobs and separate trial success.
- CI-01C: verify draft deferral, ready full qualification and docs-only
  handling; actual engine changes must run all checks. Review server-side
  merge protection separately; no automatic enforcement claimed.
- CI-01D: use batched draft-to-ready qualification.
- CI-01E: record actual matrix wall time, queue time and cache behavior
  against baseline. No speedup claimed yet.
