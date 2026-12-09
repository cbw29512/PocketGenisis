"""Read-only mortality audit of a runner-verified Genesis segment prefix."""
import argparse
import json
import logging
from collections import Counter
from pathlib import Path

from disease_segment_statistics import summarize
from age_exposure import summarize_age_exposure
from observatory_evidence import DEATH_CAUSES, final_row, rows, uint, pixel_id
from observatory_segment_prefix import committed_prefix
from report_demographics import survival

LOG = logging.getLogger(__name__)


def individual_records(segments, prefix, cause_names=DEATH_CAUSES):
    people = {}
    for start, end, folder in segments:
        for row in rows(folder / f"{prefix}.pixels.csv",
                        ("tick", "event", "pixel_id", "birth_tick", "death_cause",
                         "initial_age_years", "genesis_generation_id")):
            ident = int(pixel_id(row["pixel_id"]))
            tick, born = (uint(row[k], k) for k in ("tick", "birth_tick"))
            cause = uint(row["death_cause"], "death cause")
            event = row["event"]
            initial = uint(row["initial_age_years"], "initial age", 18)
            generation = int(pixel_id(row["genesis_generation_id"]))
            if not start <= tick <= end or born > tick or ident == 0:
                raise ValueError("Invalid individual chronology")
            if (event not in ("birth", "creation", "death", "sample")
                    or (event == "death" and cause not in cause_names)
                    or (event != "death" and cause != 0)):
                raise ValueError("Invalid individual event")
            if ident <= 2:
                if event != "sample" or born != 0 or initial or generation:
                    raise ValueError("Invalid founder record")
                continue
            if bool(generation) != bool(initial) or (generation and initial != 18):
                raise ValueError("Invalid Genesis age")
            prior = people.get(ident)
            if prior is None:
                if (tick != born or event not in ("birth", "creation", "death")
                        or (event == "death" and (cause != 4 or generation))
                        or (event == "creation") != bool(generation)):
                    raise ValueError("Missing or invalid mortal origin")
                prior = dict(id=ident, birth=born, initial=initial, generation=generation,
                             live_birth=event == "birth", origin=event, last=tick, dead=False)
            elif (prior["dead"] or prior["last"] > tick or prior["birth"] != born
                    or prior["initial"] != initial or prior["generation"] != generation
                    or event in ("birth", "creation")):
                raise ValueError("Invalid lifetime transition")
            prior.update(last=tick, dead=event == "death", cause=cause)
            people[ident] = prior
    return list(people.values())


def run(root, through):
    info, segments = committed_prefix(root, through)
    if info.get("genesis_policy_version") not in ("7", "8"):
        raise ValueError("Genesis profile required")
    year = uint(info["ticks_per_year"], "ticks per year")
    if not year:
        raise ValueError("Invalid calendar")
    prefix = f"seed-{info['requested_seed']}"
    versions = {'predator_runtime_version': ('1', '2'), 'work_accident_version': ('1', '2', '3', '4'),
                'conflict_runtime_version': ('1', '2', '3', '4', '5')}
    for key, allowed in versions.items():
        if key in info and info[key] not in allowed:
            raise ValueError(f'Unsupported hazard policy version: {key}')
    disaster = info.get("spectrum_impact_version") in ("3", "4", "5", "6", "7", "8")
    predator = info.get('predator_runtime_version') in ('1', '2')
    cause_names = dict(DEATH_CAUSES)
    accident = info.get('work_accident_version') in ('1', '2', '3', '4')
    conflict = info.get('conflict_runtime_version') in ('1', '2', '3', '4', '5')
    combined = info.get('combined_hazard_version') == '1'
    triple = info.get('combined_conflict_version') == '1'
    if (('combined_hazard_version' in info and not combined) or
            ('combined_conflict_version' in info and not triple) or
            combined != (predator and accident) or
            triple != (combined and conflict) or
            (conflict and (predator or accident) and not triple)):
        raise ValueError('Combined hazard profiles not qualified')
    if predator or accident or conflict:
        cause_names[7] = 'wildlife_deaths'
    if accident or conflict:
        cause_names.update({8:'accident_deaths',9:'violence_deaths',10:'warfare_deaths',11:'disaster_deaths'})
    if disaster:
        cause_names[11] = "disaster_deaths"
    people = individual_records(segments, prefix, cause_names)
    last = final_row(segments[-1][2] / f"{prefix}.years.csv",
                     ("living", "births", "created", "deaths", *cause_names.values()), through)
    live = [p for p in people if not p["dead"]]
    dead = [p for p in people if p["dead"]]
    births = [p for p in people if p["live_birth"]]
    fatal = [p for p in people if p["origin"] == "death"]
    created = [p for p in people if p["origin"] == "creation"]
    causes = Counter(cause_names[p["cause"]] for p in dead)
    observed = dict(living=len(live)+2, births=len(births)+len(fatal),
                    created=len(created), deaths=len(dead))
    observed.update({name: causes[name] for name in cause_names.values()})
    if (any(uint(last[k], k) != v for k, v in observed.items())
            or any(p["last"] != through for p in live)
            or set(p["id"] for p in people) != set(range(3, len(people)+3))):
        raise ValueError("Demographic evidence does not reconcile")
    eligible = [p for p in births if through-p["birth"] >= 15*year]
    age_deaths = Counter()
    for p in dead:
        age = (p["last"]-p["birth"])//year + p["initial"]
        key = "fatal_delivery" if p["origin"] == "death" else (
            "under1" if age < 1 else "1_to_4" if age < 5 else
            "5_to_14" if age < 15 else "15_to_64" if age < 65 else "65_plus")
        age_deaths[key] += 1
    # Same authoritative lifetime records, including created adults and
    # external archive history. Fatal deliveries have no postnatal exposure.
    exposure = summarize_age_exposure(people, through, year)
    if (exposure["total_person_ticks"] != sum(p["last"]-p["birth"] for p in people)
            or exposure["total_deaths"] != len(dead)-len(fatal)):
        raise ValueError("Age exposure does not reconcile with mortality ledger")
    # Preserve named categories; a disabled or missing pathway is not zero risk.
    supported = set(DEATH_CAUSES.values())
    supported.update(name for enabled, name in (
        (predator, "wildlife_deaths"), (accident, "accident_deaths"),
        (conflict, "violence_deaths")) if enabled)
    if disaster:
        supported.add("disaster_deaths")
    total = exposure["total_deaths"]
    shares = {name: (100 * (causes[name] - (len(fatal) if name == "childbirth" else 0))
                    / total if total else None)
              for name in cause_names.values() if name in supported}
    wildlife = {}
    if predator:
        from audit_predator_prefix import audit
        wildlife["wildlife_evidence"] = audit(info, segments, prefix, people)
    if accident:
        inactive = ("warfare_deaths",) + (() if disaster else ("disaster_deaths",))
        if not conflict:
            inactive += ("violence_deaths",)
        if not predator:
            inactive += ("wildlife_deaths",)
        if any(causes[k] for k in inactive):
            raise ValueError("Inactive hazard caused death")
        from audit_work_accidents import audit
        wildlife["work_accident_evidence"] = audit(info, segments, prefix, people)
    if conflict:
        if info.get('conflict_observation_version') != ('2' if info.get('conflict_runtime_version') in ('3', '4', '5') else '1'):
            raise ValueError('Missing or unsupported conflict observation policy')
        inactive = ("warfare_deaths",) + (() if disaster else ("disaster_deaths",))
        if not predator:
            inactive += ("wildlife_deaths",)
        if not accident:
            inactive += ("accident_deaths",)
        if any(causes[k] for k in inactive):
            raise ValueError("Inactive hazard caused death")
        from audit_conflict_prefix import audit
        wildlife["conflict_evidence"] = audit(info, segments, prefix, people)
    if disaster:
        from audit_spectrum_prefix import run as spectrum_audit
        report = spectrum_audit(root, through)
        if report["disaster_fatalities"] != causes["disaster_deaths"]:
            raise ValueError("Disaster mortality differs from seeded spectrum evidence")
        wildlife["disaster_evidence"] = report
    return dict(scope="supplied_verified_prefix", checkpoint_tick=through,
                source_revision=info["source_revision"], requested_seed=info["requested_seed"],
                **observed, live_births=len(births), fatal_deliveries=len(fatal),
                birth_cohort_survival=survival(births, through, year),
                fixed_birth_cohort_to_15={age: row for age, row in
                                         survival(eligible, through, year).items()
                                         if int(age) <= 15},
                deaths_by_biological_age=dict(age_deaths),
                age_mortality_exposure=exposure,
                postnatal_death_shares_percent=shares,
                mortal_person_years=sum(p["last"]-p["birth"] for p in people)/year,
                disease_evidence=summarize(segments, prefix, causes["disease"], info,
                    [(p["id"], p["last"]) for p in dead if p["cause"] == 5]),
                unsupported_causes=([] if predator else ["wildlife"])+([] if accident else ["accident"])+([] if conflict else ["violence"])+["warfare"]+([] if disaster else ["disaster"]),
                **wildlife)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--through-tick", type=int, required=True)
    args = parser.parse_args()
    try:
        print(json.dumps(run(args.root, args.through_tick), sort_keys=True))
        return 0
    except (OSError, ValueError, KeyError, TypeError, IndexError):
        LOG.exception("Demographic prefix audit failed")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
