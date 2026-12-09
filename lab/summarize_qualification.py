"""Summarize a completed, runner-verified 25- or 100-year qualification arm."""
import csv
import json
import logging
import sys
from pathlib import Path

from audit_personality_prefix import meta
from audit_statistic_coverage import coverage
from accident_calibration_evidence import validate_accident_evidence

LOG = logging.getLogger(__name__)
CAUSES = ("starvation", "dehydration", "old_age", "childbirth", "disease", "parental_childbirth")


def summarize(root, arm, out, years=25):
    if years not in (25, 100):
        raise ValueError("unsupported qualification horizon")
    info = meta(root / "run.meta")
    tick = years * int(info["ticks_per_year"])
    if (arm in ("H", "J", "L")) != (info.get("predator_runtime_version") == "1"):
        raise ValueError("Predator treatment identity mismatch")
    if (arm in ("I", "K", "L")) != (info.get("work_accident_version") in ("1", "2")):
        raise ValueError("Work accident treatment identity mismatch")
    if (arm == "L") != (info.get("combined_hazard_version") == "1"):
        raise ValueError("Combined hazard treatment identity mismatch")
    causes = CAUSES + (("wildlife_deaths",) if arm in ("H","I","J","K","L") else ())
    if arm in ("I", "K", "L"):
        causes += ("accident_deaths","violence_deaths","warfare_deaths","disaster_deaths")
    final = meta(root / f"final-{tick}.meta")
    if final["status"] != "complete" or int(final["tick"]) != tick:
        raise ValueError("incomplete qualification run")
    for field in ("requested_seed", "accepted_seed", "cadence", "source_revision", "profile_identity"):
        if final[field] != info[field]:
            raise ValueError(f"run/final provenance mismatch: {field}")
    prefix = f"seed-{info['requested_seed']}"
    candidates = [(p, meta(p / "segment.meta")) for p in (root / "segments").glob("*.segment")]
    segments = sorted((int(m["start_tick"]), int(m["end_tick"]), p) for p, m in candidates)
    rows = []
    previous = 0
    for start, end, path in segments:
        if start != previous or not start < end <= tick:
            raise ValueError("invalid completed segment prefix")
        previous = end
        with (path / f"{prefix}.years.csv").open(newline="", encoding="utf-8") as stream:
            row = list(csv.DictReader(stream))[-1]
        if int(row["tick"]) != end:
            raise ValueError("missing annual boundary statistics")
        if int(row["living"]) + int(row["deaths"]) != int(row["births"]) + int(row.get("created", 0)) + 2:
            raise ValueError("population identity conservation failed")
        if sum(int(row[k]) for k in causes) != int(row["deaths"]):
            raise ValueError("death causes do not reconcile")
        # Storage-pressure boundaries may split a year without advancing
        # the calendar. Every boundary reconciles, but annual charts do not
        # count a partial checkpoint as an extra year.
        if end % int(info["ticks_per_year"]) == 0:
            rows.append(row)
    if previous != tick or len(rows) != years:
        raise ValueError("missing annual checkpoints")
    last = rows[-1]
    founders, mortals, created = 0, 0, 0
    for _, _, path in segments:
        with (path / f"{prefix}.pixels.csv").open(newline="", encoding="utf-8") as stream:
            for row in csv.DictReader(stream):
                if row["event"] == "creation":
                    created += 1
                if row["event"] == "birth" or (row["event"] == "death" and row["birth_tick"] == row["tick"]
                                               and int(row.get("genesis_generation_id", 0)) == 0):
                    if (row["parent1"], row["parent2"]) == ("1", "2"):
                        founders += 1
                    else:
                        mortals += 1
    if founders + mortals != int(last["births"]):
        raise ValueError("birth provenance does not reconcile")
    result = {"arm": arm, "requested_seed": int(info["requested_seed"]),
              "accepted_seed": info["accepted_seed"], "revision": info["source_revision"],
              "profile": info["profile_identity"], "tick": tick, "years": years,
              "founder_deliveries": founders, "mortal_deliveries": mortals,
              "land_sha256": __import__("hashlib").sha256(
                  (segments[0][2] / f"{prefix}.land.csv").read_bytes()).hexdigest(),
              "annual_population": [int(row["living"]) for row in rows]}
    result.update({key: int(last[key]) for key in ("living", "peak", "births", "deaths",
                    "discoveries", "annual_attempts", "annual_advances", "annual_failures",
                    "configured_ppm", "effective_ppm", *causes)})
    if arm in ("E", "F", "G", "H", "I", "J", "K", "L"):
        if created != int(last["created"]) or created != 20 * int(last["genesis_count"]) or founders:
            raise ValueError("Genesis accounting mismatch")
        result.update(created=created, genesis_count=int(last["genesis_count"]))
    if arm in ("D", "E", "F", "G", "H", "I", "J", "K", "L"):
        audit = json.loads((out / "personality-audit.json").read_text())
        if audit["mortal_identities"] != result["births"] + created or audit.get("created", 0) != created or audit["living_mortals"]+2 != result["living"]:
            raise ValueError("personality audit totals disagree with simulation")
        result["personality_audit"] = audit
        result["natural_experience_coverage"] = "nonempty" if audit["receipts"] else "no_events_observed"
    if arm in ("E", "F", "G", "H", "I", "J", "K", "L"):
        demographic = json.loads((out / "demographic-audit.json").read_text())
        if (demographic["checkpoint_tick"] != tick or
                demographic["source_revision"] != info["source_revision"] or
                any(demographic[key] != result[key] for key in
                    ("living", "births", "deaths", "disease", "created"))):
            raise ValueError("demographic audit disagrees with qualification")
        if info.get("disease_roll_evidence_version") == "2":
            disease = demographic["disease_evidence"]
            if (not disease["raw_dice_faces_recorded"] or disease["verified_draws"] !=
                    sum(r["attempts"] for r in disease["opportunities"].values())):
                raise ValueError("Incomplete verified disease draws")
        if arm in ("H", "J", "L") and (demographic["wildlife_deaths"] != result["wildlife_deaths"] or
                            demographic["wildlife_evidence"]["fatalities"] != result["wildlife_deaths"]):
            raise ValueError("Wildlife mortality accounting mismatch")
        result["demographic_audit"] = demographic
    if arm in ("G", "J", "K", "L"):
        if any(info.get(key) != value for key, value in (
                ("disease_introduction_version", "1"),
                ("disease_introduction_winning_faces", "500"),
                ("disease_introduction_total_faces", "10000"),
                ("disease_introduction_interval", "3600"))):
            raise ValueError("missing or incompatible disease treatment identity")
    elif "disease_introduction_version" in info:
        raise ValueError("unexpected disease treatment in control arm")
    if arm == "F":
        spectrum = json.loads((out / "spectrum-audit.json").read_text())
        if spectrum["checkpoint_tick"] != tick or spectrum["events"] != years:
            raise ValueError("spectrum history does not cover qualification horizon")
        result["spectrum_audit"] = spectrum
    economic = json.loads((out / "economic-work-audit.json").read_text())
    if economic["checkpoint_tick"] != tick or economic["source_revision"] != info["source_revision"]:
        raise ValueError("Economic work audit provenance mismatch")
    result["economic_work_audit"] = economic
    career_time = json.loads((out / "career-time-audit.json").read_text())
    if (career_time["checkpoint_tick"] != tick or
            career_time["source_revision"] != info["source_revision"] or
            career_time["living_mortals"] + 2 != result["living"] or
            career_time["mortal_identities"] != result["births"] + result.get("created", 0) or
            any(count != economic["registered_role_tasks"].get(role, 0)
                for role, count in career_time["paid_ticks"].items())):
        raise ValueError("Career time audit disagrees with population/economic totals")
    result["career_time_audit"] = career_time
    if arm in ("I", "K", "L"):
        exposure = result["demographic_audit"]["work_accident_evidence"]
        validate_accident_evidence(exposure, career_time["paid_ticks"], result,
                                   result["demographic_audit"], combined=arm == "L")
    # The runner has already reopened and verified the committed prefix.
    # Inventory every CSV field, including new producer fields not named here.
    audit_coverage = coverage(segments, prefix)
    with (out / "statistic-coverage.json").open("x", encoding="utf-8") as stream:
        json.dump(audit_coverage, stream, indent=2, sort_keys=True)
        stream.write("\n")
    result["statistic_coverage"] = {
        "file": "statistic-coverage.json",
        "tables": len(audit_coverage["tables"]),
        "fields": sum(len(t["fields"]) for t in audit_coverage["tables"].values()),
        "scope": audit_coverage["scope"],
    }
    # Preserve every measured annual field for calibration; do not invent
    # rates or merge cumulative counters from different seeds.
    with (out / "annual-statistics.csv").open("x", newline="", encoding="utf-8") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(rows[0]))
        writer.writeheader()
        writer.writerows(rows)
    return result


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    try:
        print(json.dumps(summarize(Path(sys.argv[1]), sys.argv[2], Path(sys.argv[3]),
                                   int(sys.argv[4]) if len(sys.argv) > 4 else 25), sort_keys=True))
    except (OSError, ValueError, KeyError, TypeError, IndexError):
        LOG.exception("Qualification summary rejected")
        raise SystemExit(1)
