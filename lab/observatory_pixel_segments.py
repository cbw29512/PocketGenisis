"""Read one Pixel's recorded lifetime across a verified segment prefix."""
import argparse
import json
import logging
from pathlib import Path

from observatory_evidence import rows, uint, pixel_id, DEATH_CAUSES, active_hazard_causes
from observatory_segment_prefix import committed_prefix
from observatory_pixel_timeline import SOURCES, timeline_page

LOG = logging.getLogger(__name__)
MAX_PAGE = 1000
MAX_ID = (1 << 64) - 1
# These fields are explicit attribution links, not inferred causal credit.
TABLES = {
    "timeline": (),  # Special chronological projection of source receipts.
    "pixels": ("pixel_id",),
    "guardianship": ("child_id", "previous_guardian_id", "guardian_id"),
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
    "portable-food-deliveries": ("recipient_id", "actor_id"),
    "animal-tracking": ("recipient_id", "actor_id"),
    "cooperative-hunting": ("actor_id", "helper_id"),
    "seasonal-observations": ("actor_id",),
    "migration-routes": ("actor_id", "recipient_id"),
    "carrying-work": ("actor_id", "recipient_id"),
    "pollution": ("actor_id", "provider_id"),
    # Census frames are recorded memberships, not inferred continuous affiliation.
    "residence": ("pixel_id",),
    "polity-membership": ("pixel_id",),
    # Historical chair/worker fields are explicit links, not new action credit.
    "food-council": ("chair_id", "last_worker_id", "last_work_chair_id"),
    "water-treatment": ("recipient_id", "provider_id"),
    "technology-tool-work": ("actor_id",),
    "material-work": ("actor_id",),
    "prospecting": ("actor_id",),
    "equipment-production": ("actor_id",),
    "military-service-events": ("pixel_id",),
    "war-participants": ("pixel_id",),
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


def fatal_event(row, kind, cause):
    """Validate optional versioned source attribution; never infer a cause."""
    has_id = "death_event_id" in row
    has_kind = "death_event_kind" in row
    if has_id != has_kind:
        raise ValueError("Incomplete death event schema")
    if not has_id:
        return None, None
    event_id, event_kind = row["death_event_id"], row["death_event_kind"]
    if not event_id and not event_kind:
        return None, None
    if (kind != "death" or not event_id or not event_kind
            or not uint(event_id, "death event ID", MAX_ID)):
        raise ValueError("Invalid death event attribution")
    allowed = {"hazard": range(7, 12), "asteroid": (11,), "nuclear_warfare": (10,),
               "strategic_warfare": (10,)}
    if event_kind not in allowed or cause not in allowed[event_kind]:
        raise ValueError("Death event and cause disagree")
    # Keep the unsigned ID as text for lossless JavaScript clients.
    return str(int(event_id)), event_kind


def life_rows(segments, prefix, target, genesis, causes):
    identity = None
    death = None
    death_cause = None
    death_event_id, death_event_kind = None, None
    death_receipt_ref = None
    latest = None
    count = 0
    born_kind = None
    fields = IDENTITY + ("tick", "event", "death_cause") + (ORIGIN if genesis else ())
    for start, end, path in segments:
        for ordinal, row in enumerate(rows(path / f"{prefix}.pixels.csv", fields), 1):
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
            event_id, event_kind = fatal_event(row, kind, cause)
            current = {key: row[key] for key in IDENTITY + (ORIGIN if genesis else ())}
            if identity is None:
                identity = current
                # The full-directory reader also requires stable names and
                # canonical, earlier parent identities. A single-Pixel query
                # cannot prove parents exist without scanning their histories,
                # but it can reject invalid identity shape and chronology.
                ident = int(target)
                parents = [int(pixel_id(row[key])) for key in ("parent1", "parent2")]
                if row["pixel_id"] != target or not row["name_v1"].endswith(f" #{target}"):
                    raise ValueError("Invalid Pixel identity")
                founder = ident <= 2
                if founder:
                    if parents != [0, 0]:
                        raise ValueError("Invalid founder parent identity")
                    if kind != "sample" or born != 0 or at != 0:
                        raise ValueError("Missing founder origin")
                    if genesis and (uint(row["genesis_generation_id"], "Genesis generation", MAX_ID)
                                    or uint(row["initial_age_years"], "initial age", 18)):
                        raise ValueError("Invalid founder Genesis origin")
                elif any(parent < 1 or parent >= ident for parent in parents):
                    raise ValueError("Invalid mortal parent identity")
                if not founder:
                    if kind not in ("birth", "creation", "death") or at != born:
                        raise ValueError("Missing mortal origin")
                    if kind == "death" and cause != 4:
                        raise ValueError("Invalid fatal delivery")
                    if genesis:
                        gen = uint(row["genesis_generation_id"], "Genesis generation", MAX_ID)
                        age = uint(row["initial_age_years"], "initial age", 18)
                        if (kind == "creation" and
                                (not 3 <= gen <= ident < gen + 20 or age != 18 or parents != [1, 2])
                                or kind != "creation" and (gen or age or parents == [1, 2])):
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
                death_receipt_ref = f"pixels:{start}:row:{ordinal}"
                death_cause = cause
                death_event_id, death_event_kind = event_id, event_kind
            latest = at
            count += 1
    if identity is None:
        raise LookupError("Pixel identity not recorded")
    if death is None and latest != segments[-1][1]:
        raise ValueError("Missing living Pixel final observation")
    return dict(identity=identity, origin_event=born_kind, death_tick=death,
                death_cause_code=death_cause, death_cause=causes.get(death_cause),
                death_event_id=death_event_id, death_event_kind=death_event_kind,
                death_receipt_ref=death_receipt_ref,
                last_observed_tick=latest, observation_rows=count)


def page(segments, prefix, target, table, start_tick, end_tick, offset, limit):
    suffix = "pixels" if table == "family" else table
    links = TABLES[table]
    found, total, records = 0, 0, []
    for start, end, folder in segments:
        path = folder / f"{prefix}.{suffix}.csv"
        if not path.exists():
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
    evidence = tuple(SOURCES) if table == "timeline" else (
        ("pixels",) if selected == "pixels" else ("pixels", selected))
    info, segments = committed_prefix(root, through, evidence)
    return query_verified(info, segments, through, ident, table, start_tick,
                          end_tick, offset, limit)


def query_verified(info, segments, through, ident, table="pixels", start_tick=0,
                   end_tick=None, offset=0, limit=MAX_PAGE):
    """Internal projection from an already verified, ordered committed prefix."""
    if not 1 <= ident <= MAX_ID or table not in TABLES:
        raise ValueError("Invalid Pixel or evidence table")
    end_tick = through if end_tick is None else end_tick
    if not 0 <= start_tick <= end_tick <= through or offset < 0 or not 1 <= limit <= MAX_PAGE:
        raise ValueError("Invalid query range or page")
    target, prefix = str(ident), f"seed-{info['requested_seed']}"
    result = life_rows(segments, prefix, target, "genesis_policy_version" in info,
                       profile_death_causes(info))
    if table == "timeline":
        result.update(timeline_page(segments, prefix, target, start_tick, end_tick, offset, limit, result,
                                    unified="food_stock_evidence_version" in info,
                                    parenthood=info.get("parenthood_policy_version") == "1",
                                    disease_version=info.get("disease_episode_version"),
                                    accepted_seed=int(info["accepted_seed"])))
    else:
        result.update(page(segments, prefix, target, table, start_tick, end_tick, offset, limit))
    result.update(checkpoint_tick=through, accepted_seed=info["accepted_seed"],
                  source_revision=info["source_revision"], profile_identity=info["profile_identity"],
                  ticks_per_year=int(info["ticks_per_year"]),
                  scope="recorded_evidence_not_continuous_life_or_causal_credit",
                  repeated_boundary_samples_possible=True)
    return result
