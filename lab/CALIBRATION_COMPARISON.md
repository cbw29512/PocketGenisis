# Matched calibration screening
After exact-head qualification, use a fresh directory and the same clean source revision/compiler for every run. Existing 25- and 100-year runner supports three requested seeds. Store output under ROOT/seed-N/E and ROOT/seed-N/G (or F). Run E versus G to isolate disease introduction; E versus F isolates annual world-event policy. Never compare results from different source revisions, accepted geography, horizons or combined treatments.

Example on the NucBox, from the qualified source checkout (not a live world):
```bash
set -euo pipefail
ROOT=$(mktemp -d "$HOME/pocket-genesis-lab/calibration-100y-XXXXXX")
for seed in 1 2 3; do
    mkdir -p "$ROOT/seed-$seed"
    for arm in E G; do
        bash lab/run_consolidated_qualification.sh "$seed" "$arm" "$ROOT/seed-$seed/$arm" 100
    done
done
python3 lab/compare_calibration_arms.py "$ROOT" --treatment G --years 100 > "$ROOT/comparison-G.json"
```

This is a screening protocol, not authorization to launch while readiness gates remain open. The comparison consumes runner-verified summaries and checks exact build flags, source revision, compiler, accepted map hash and treatment profile. It preserves separate matched pairs and descriptive deltas, matured live-birth denominators, person-time, actual disease opportunities, observed resource outputs and paid work ticks. Missing denominators remain null; unsupported mortality causes are not represented as measured zero. Three seeds do not establish historical accuracy or a robust optimum. Holdouts, longer runs, full cause-specific exposure coverage and performance remain required. No automatic coefficient adjustment or production promotion.

The consolidated CI workflow now downloads the compact input summaries from all nine successful matched-seed jobs and runs both comparisons. Missing pairs, build or map mismatch, and report generation failure block the workflow. Full per-run evidence remains a separate artifact. The two compact comparison JSON files are published as `matched-calibration-comparisons`; no coefficient is selected automatically.

The comparison validates the actual accumulated introduction-gate probability exposure against the selected arm (5 or 500 winning faces per 10,000) and includes configured versus effective D1000 annual research exposure, observed advances/failures and live birth/death rates per mortal person-year. Zero exposures produce null rates. This is descriptive accounting, not proof that the research probability model is historically accurate.

Arm H isolates wilderness predator exposure using two required flags (runtime and fatality schema) and the same E control. CI requires all twelve matched-seed jobs before publishing F/G/H comparisons. H reports exact audited exposure, encounters, threats, damage and fatalities separately from paired all-cause demographic and economic deltas. No wildlife exposure is imputed for the disabled control. This is screening, not a calibrated wildlife mortality rate or full settlement hazard qualification.
