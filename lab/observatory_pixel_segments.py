"""Read one Pixel's recorded lifetime across a verified segment prefix."""
import argparse
import json
import logging
from pathlib import Path

from observatory_evidence import rows, uint, pixel_id, DEATH_CAUSES, active_hazard_causes
from observatory_segment_prefix import committed_prefix

LOG = logging.getLogger(__name__)
MAX_PAGE = 1000
MAX_ID = (1 << 64) - 1
# These fields are explicit attribution links, not inferred causal credit.
TABLES = {
    "pixels": ("pixel_id",),
    "family": ("parent1", "parent2"),
    "events": ("pixel_id",),
    "research-rolls": ("pixel_id", "teacher_id"),
    "buildings": ("builder_id", "repairer_id"),
    "building-samples": ("builder_id", "last_repairer_id", "manager_id"),
    "disease": ("pixel_id",),
    "disease-rolls": ("pixel_id",),
    "conception-rolls": ("initiator_id", "partner_id"),
    "conception-rejections": ("initiator_id",),
    "personality-events": ("pixel_id", "child_id"),
    "animal-harvests": ("actor_id",),
    "farm-work": ("actor_id", "learner_id"),
    "livestock-work": ("actor_id",),
    "food-work": ("actor_id", "recipient_id"),
    "career-positions": ("pixel_id",),
    "career-support": ("pixel_id", "storekeeper_id"),
    "food-withdrawals": ("recipient_id", "provider_id"),
    "pollution": ("actor_id", "provider_id"),
    "technology-tool-work": ("actor_id",),
    "material-work": ("actor_id",),
    "material-handoffs": ("actor_id", "recipient_id"),
    "material-tools": ("actor_id",),
    "clothing-work": ("actor_id", "recipient_id"),
    "cordage-work": ("actor_id",),
    "manure-work": ("actor_id",),
    "manure-drops": ("actor_id",),
    "recovery": ("pixel_id", "provider_id"),
    "wildlife-encounters": ("pixel_id",),
    "work-accidents": ("actor_id",),
    "conflicts": ("actor_id", "other_id"),
    "disaster": ("pixel_id",),
}
IDENTITY = ("pixel_id", "birth_tick", "name_v1", "parent1", "parent2")
ORIGIN = ("genesis_generation_id", "initial_age_years")


def profile_death_causes(info):
    return {**DEATH_CAUSES, **active_hazard_causes(info)}


# Current producers must have a declared header even for zero events.
HAZARD_TABLES = {"wildlife-encounters": 7, "work-accidents": 8, "conflicts": 9, "disaster": 11}


def life_rows(segments, prefix, target, genesis, causes):
    identity = None
    death = None
    death_cause = None
    latest = None
    count = 0
    born_kind = None
    fields = IDENTITY + ("tick", "event", "death_cause") + (ORIGIN if genesis else ())
    for start, end, path in segments:
        for row in rows(path / f"{prefix}.pixels.csv", fields):
            if pixel_id(row["pixel_id"]) != target:
                continue
            at = uint(row["tick"], "tick")
            if not start <= at <= end or (latest is not None and at < latest):
                raise ValueError("Invalid Pixel sample chronology")
            born = uint(row["birth_tick"], "birth_tick")
            kind, cause = row["event"], uint(row["death_cause"], "death_cause")
            if (born > at or death is not None or kind not in ("sample", "birth", "creation", "death")
                    or (kind == "death" and cause not in causes)
                    or (kind != "death" and cause != 0)):
                raise ValueError("Invalid Pixel lifetime record")
            current = {key: row[key] for key in IDENTITY + (ORIGIN if genesis else ())}
            if identity is None:
                identity = current
                founder = int(target) <= 2
                if founder and (kind != "sample" or born != 0 or at != 0):
                    raise ValueError("Missing founder origin")
                if not founder:
                    if kind not in ("birth", "creation", "death") or at != born:
                        raise ValueError("Missing mortal origin")
                    if kind == "death" and cause != 4:
                        raise ValueError("Invalid fatal delivery")
                    if genesis:
                        gen = int(row["genesis_generation_id"])
                        age = int(row["initial_age_years"])
                        if (kind == "creation" and (not gen or age != 18)
                                or kind != "creation" and (gen or age)):
                            raise ValueError("Invalid Genesis origin")
                    elif kind == "creation":
                        raise ValueError("Creation outside Genesis profile")
                born_kind = kind
            elif current != identity or kind in ("creation", "birth"):
                raise ValueError("Changed identity or repeated origin")
            if kind == "death":
                if int(target) <= 2:
                    raise ValueError("Founder death")
                death = at
                death_cause = cause
            latest = at
            count += 1
    if identity is None:
        raise LookupError("Pixel identity not recorded")
    if death is None and latest != segments[-1][1]:
        raise ValueError("Missing living Pixel final observation")
    return dict(identity=identity, origin_event=born_kind, death_tick=death,
                death_cause_code=death_cause, death_cause=causes.get(death_cause),
                last_observed_tick=latest, observation_rows=count)


def page(segments, prefix, target, table, start_tick, end_tick, offset, limit,
         required=False):
    suffix = "pixels" if table == "family" else table
    links = TABLES[table]
    found, total, records = 0, 0, []
    for start, end, folder in segments:
        path = folder / f"{prefix}.{suffix}.csv"
        if not path.exists():
            if required:
                raise ValueError(f"Missing active hazard evidence: {suffix}")
            continue
        found += 1
        for row in rows(path, ("tick", *links)):
            at = uint(row["tick"], "tick")
            if not start <= at <= end:
                raise ValueError(f"Evidence outside segment: {suffix}")
            if not start_tick <= at <= end_tick:
                continue
            matched = [key for key in links if row[key] and pixel_id(row[key]) == target]
            if not matched:
                continue
            if table == "family" and not (row["event"] in ("birth", "creation")
                    or row["event"] == "death" and row["birth_tick"] == row["tick"]):
                continue
            if offset <= total < offset + limit:
                records.append({"segment_start_tick": start, "matched_as": matched, "row": row})
            total += 1
    return dict(table=table, segments_present=found, segments_missing=len(segments)-found,
                matched_rows=total if found else None, records=records,
                next_offset=offset+limit if offset+limit < total else None,
                coverage="unavailable" if not found else "partial" if found < len(segments) else "recorded")


def query(root, through, ident, table="pixels", start_tick=0, end_tick=None,
          offset=0, limit=MAX_PAGE):
    if not 1 <= ident <= MAX_ID or table not in TABLES:
        raise ValueError("Invalid Pixel or evidence table")
    end_tick = through if end_tick is None else end_tick
    if not 0 <= start_tick <= end_tick <= through or offset < 0 or not 1 <= limit <= MAX_PAGE:
        raise ValueError("Invalid query range or page")
    selected = "pixels" if table == "family" else table
    evidence = ("pixels",) if selected == "pixels" else ("pixels", selected)
    info, segments = committed_prefix(root, through, evidence)
    target, prefix = str(ident), f"seed-{info['requested_seed']}"
    result = life_rows(segments, prefix, target, "genesis_policy_version" in info,
                       profile_death_causes(info))
    result.update(page(segments, prefix, target, table, start_tick, end_tick, offset, limit,
                       required=HAZARD_TABLES.get(table) in active_hazard_causes(info)))
    result.update(checkpoint_tick=through, accepted_seed=info["accepted_seed"],
                  source_revision=info["source_revision"], profile_identity=info["profile_identity"],
                  ticks_per_year=int(info["ticks_per_year"]),
                  scope="recorded_evidence_not_continuous_life_or_causal_credit",
                  repeated_boundary_samples_possible=True)
    return result
