"""Read completed matched control/treatment summaries; never tune live state."""
import argparse
import json
import logging
import math
import statistics
from pathlib import Path

from accident_calibration_evidence import validate_role_exposure

LOG = logging.getLogger(__name__)
SEEDS = (1, 2, 3)
FLAGS = {"F": "-DPG_LAB_SPECTRUM_EXPERIMENT",
         "G": "-DPG_LAB_DISEASE_INTRODUCTION_EXPERIMENT",
         "H": "-DPG_LAB_PREDATOR_RUNTIME_EXPERIMENT",
         "I": "-DPG_LAB_WORK_ACCIDENT_EXPERIMENT"}
SHARED_SCHEMA = "-DPG_LAB_SHARED_HAZARD_EXPERIMENT"
HAZARD_SCHEMA = "-DPG_LAB_WILDLIFE_FATALITY_EXPERIMENT"


def treatment_flags(arm):
    if arm == "I":
        return {FLAGS[arm], HAZARD_SCHEMA, SHARED_SCHEMA}
    return {FLAGS[arm], HAZARD_SCHEMA} if arm == "H" else {FLAGS[arm]}
AGES = ("1", "5", "15")


def read_run(folder, arm, seed, years):
    data = json.loads((folder / "summary.json").read_text())
    if (data["arm"], data["requested_seed"], data["years"], data["tick"]) != (
            arm, seed, years, years*43200):
        raise ValueError("Unexpected qualification identity or horizon")
    revision = (folder / "source-revision.txt").read_text().strip()
    flags = (folder / "flags.txt").read_text().splitlines()
    compiler = (folder / "compiler.txt").read_text()
    if data["revision"] != revision or len(set(flags)) != len(flags) or not compiler:
        raise ValueError("Incomplete qualification build provenance")
    for key in ("demographic_audit", "economic_work_audit", "career_time_audit"):
        evidence = data[key]
        if evidence["source_revision"] != revision or evidence["checkpoint_tick"] != data["tick"]:
            raise ValueError("Mismatched audit provenance")
    # Verify the executed gate exposure as well as the treatment label.
    gate = data["demographic_audit"]["disease_evidence"]["opportunities"]["introduction_gate"]
    faces = 500 if arm == "G" else 5
    if (gate["attempts"] < 0 or gate["skipped"] or
            not math.isclose(gate["expected_successes"], gate["attempts"]*faces/10000,
                             rel_tol=1e-12, abs_tol=1e-12)):
        raise ValueError("Disease gate exposure disagrees with treatment")
    # H's additional outcomes are only measured in H, not imputed in E.
    wildlife = data["demographic_audit"].get("wildlife_evidence")
    if arm == "H":
        if (not wildlife or wildlife["scope"] != "recorded_wilderness_exposure_only" or
                wildlife["fatalities"] != data["wildlife_deaths"] or
                wildlife["fatalities"] != data["demographic_audit"]["wildlife_deaths"] or
                not 0 <= wildlife["encounters"] <= wildlife["opportunities"] or
                not 0 <= wildlife["predator_threats"] <= wildlife["encounters"] or
                wildlife["attacks"] != wildlife["escapes"] + wildlife["injuries"] + wildlife["fatalities"] or
                not 0 <= wildlife["attacks"] <= wildlife["predator_threats"] or
                not math.isclose(wildlife["expected_encounters"],
                                 wildlife["gate_winning_faces"]/1000, rel_tol=1e-12)):
            raise ValueError("Invalid audited wilderness treatment")
    elif wildlife is not None or (arm != "I" and "wildlife_deaths" in data):
        raise ValueError("Unexpected wildlife treatment in baseline")
    accident = data["demographic_audit"].get("work_accident_evidence")
    if arm == "I":
        if accident:
            validate_role_exposure(accident, data["career_time_audit"]["paid_ticks"])
        if (not accident or accident["scope"] != "actual_completed_paid_task_exposure" or
                accident["fatalities"] != data["accident_deaths"] or
                accident["accidents"] != accident["injuries"] + accident["fatalities"] or
                not 0 <= accident["accidents"] <= accident["opportunities"] or
                accident["opportunities"] != sum(data["career_time_audit"]["paid_ticks"].values()) or
                not math.isclose(accident["expected_accidents"], accident["opportunities"]/1000) or
                any(data[k] for k in ("wildlife_deaths","violence_deaths","warfare_deaths","disaster_deaths"))):
            raise ValueError("Invalid audited accident treatment")
    elif accident is not None or "accident_deaths" in data:
        raise ValueError("Unexpected accident treatment")
    return data, set(flags), compiler


def rate(num, den, scale=1):
    if not math.isfinite(den) or den < 0 or num < 0:
        raise ValueError("Invalid measurement denominator")
    return num*scale/den if den else None


def measurements(data):
    d = data["demographic_audit"]
    disease = d["disease_evidence"]
    if not disease["raw_dice_faces_recorded"]:
        raise ValueError("Missing actual disease draws")
    result = {key: data[key] for key in ("living", "peak", "births", "deaths", "discoveries")}
    person_years = d["mortal_person_years"]
    result["mortal_person_years"] = person_years
    result["live_births"] = d["live_births"]
    result["live_births_per_1000_person_years"] = rate(d["live_births"], person_years, 1000)
    result["deaths_per_1000_person_years"] = rate(data["deaths"], person_years, 1000)
    attempts, advances, failures = (data[k] for k in
                                   ("annual_attempts", "annual_advances", "annual_failures"))
    configured, effective = data["configured_ppm"], data["effective_ppm"]
    if (min(attempts, advances, failures, configured, effective) < 0 or
            advances + failures != attempts or configured > attempts*1000000 or
            effective > attempts*999000 or effective % 1000 or configured % 100):
        raise ValueError("Invalid annual research probability accounting")
    result.update(annual_research_attempts=attempts, annual_research_advances=advances,
                  annual_research_failures=failures,
                  annual_research_configured_expected_advances=configured/1000000,
                  annual_research_effective_expected_advances=effective/1000000,
                  annual_research_observed_success_percent=rate(advances, attempts, 100),
                  annual_research_effective_success_percent=rate(effective, attempts, 0.0001))
    for cause in ("starvation", "dehydration", "old_age", "disease", "parental_childbirth"):
        result[f"{cause}_deaths"] = data[cause]
        result[f"{cause}_deaths_per_1000_person_years"] = rate(data[cause], person_years, 1000)
    result["fatal_deliveries"] = d["fatal_deliveries"]
    result["fatal_deliveries_per_1000_deliveries"] = rate(d["fatal_deliveries"], data["births"], 1000)
    # Each age has its own matured live-birth denominator; never substitute total births.
    for age in AGES:
        cohort = d["birth_cohort_survival"][age]
        n, reached = cohort["eligible_births"], cohort["reached_age"]
        if not 0 <= reached <= n:
            raise ValueError("Invalid matured survival cohort")
        result[f"age_{age}_eligible_births"] = n
        result[f"age_{age}_mortality_percent"] = rate(n-reached, n, 100)
    for name, record in disease["opportunities"].items():
        n, success = record["attempts"], record["successes"]
        if not 0 <= success <= n:
            raise ValueError("Invalid disease draw totals")
        result[f"{name}_attempts"] = n
        result[f"{name}_successes"] = success
        result[f"{name}_expected_successes"] = record["expected_successes"]
        result[f"{name}_skipped"] = record["skipped"]
    for event, count in disease["events"].items():
        result[f"disease_event_{event}"] = count
    for role, count in data["career_time_audit"]["paid_ticks"].items():
        result[f"role_{role}_paid_ticks"] = count
    for key, value in data["economic_work_audit"]["reconciled_engine_totals"].items():
        result[f"economy_{key}"] = value
    return result


def compare(root, treatment, years):
    pairs = []
    common = None
    profiles = None
    for seed in SEEDS:
        control, cf, cc = read_run(root / f"seed-{seed}" / "E", "E", seed, years)
        changed, tf, tc = read_run(root / f"seed-{seed}" / treatment, treatment, seed, years)
        if (cf & (set(FLAGS.values()) | {HAZARD_SCHEMA, SHARED_SCHEMA}) or tf != cf | treatment_flags(treatment) or cc != tc
                or control["revision"] != changed["revision"]
                or control["accepted_seed"] != changed["accepted_seed"]
                or control["land_sha256"] != changed["land_sha256"]
                or control["profile"] == changed["profile"]):
            raise ValueError(f"Unmatched treatment pair: seed {seed}")
        provenance = (control["revision"], cf, cc)
        identity = (control["profile"], changed["profile"])
        if common is not None and (provenance != common or identity != profiles):
            raise ValueError("Mixed engine revisions, flags or profiles across seeds")
        common, profiles = provenance, identity
        a, b = measurements(control), measurements(changed)
        if a.keys() != b.keys():
            raise ValueError("Mismatched measurement schemas")
        pairs.append(dict(seed=seed, accepted_seed=control["accepted_seed"],
                          land_sha256=control["land_sha256"], control=a, treatment=b,
                          delta={k: b[k]-a[k] if a[k] is not None and b[k] is not None else None
                                 for k in a}))
        if treatment == "H":
            evidence = changed["demographic_audit"]["wildlife_evidence"]
            pairs[-1]["wildlife_treatment_only"] = dict(evidence,
                deaths_per_1000_person_years=rate(evidence["fatalities"], b["mortal_person_years"], 1000))
        if treatment == "I":
            evidence = changed["demographic_audit"]["work_accident_evidence"]
            pairs[-1]["accident_treatment_only"] = dict(evidence,
                deaths_per_1000_person_years=rate(evidence["fatalities"], b["mortal_person_years"], 1000))
    summary = {}
    for key in pairs[0]["delta"]:
        values = [p["delta"][key] for p in pairs if p["delta"][key] is not None]
        summary[key] = dict(pairs=len(values), mean=statistics.mean(values) if values else None,
                            minimum=min(values) if values else None, maximum=max(values) if values else None)
    return dict(scope="descriptive_matched_seed_calibration_not_historical_validation",
                revision=common[0], control="E", treatment=treatment, years=years,
                profiles={"E": profiles[0], treatment: profiles[1]},
                treatment_flag=FLAGS[treatment], treatment_flags=sorted(treatment_flags(treatment)),
                pairs=pairs, paired_deltas=summary,
                limitations=["three_seed_screening_only", "no_automatic_coefficient_selection",
                             "unavailable_denominators_are_null", "unsupported_hazards_not_measured"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--treatment", choices=FLAGS, required=True)
    parser.add_argument("--years", type=int, choices=(25,100), required=True)
    args = parser.parse_args()
    try:
        print(json.dumps(compare(args.root, args.treatment, args.years), sort_keys=True, allow_nan=False))
        return 0
    except (OSError, ValueError, KeyError, TypeError):
        LOG.exception("Calibration comparison failed")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
