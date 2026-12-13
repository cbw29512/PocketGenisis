"""Replay paid task receipts against each Pixel's persisted work counters.

Memory is bounded by live identities and events on one tick, not lifetime
history. Read only a checkpoint-verified committed prefix.
"""
import argparse
import heapq
import itertools
import json
import logging
from collections import Counter
from pathlib import Path

from audit_economic_work import ROLES
from audit_manure_work import receipts as manure_receipts, death_drops, cargo_slots
from audit_cordage_work import receipts as cordage_receipts
from audit_clothing_work import receipts as garment_receipts
from audit_equipment_production import receipts as equipment_receipts
from audit_material_tools import tool_receipts
from audit_career_support import SupportEvidence
from audit_material_handoffs import handoffs
from observatory_evidence import rows, uint, pixel_id
from observatory_segment_prefix import committed_prefix

LOG = logging.getLogger(__name__)
ROLES_TRACKED = tuple(range(4, 9))
COUNTERS = tuple(f"career_role_{role}_paid_ticks" for role in ROLES_TRACKED)
STAMP = "career_last_paid_tick"
RANKS = tuple(f"career_role_{role}_paid_rank" for role in ROLES_TRACKED)


def paid_rank(ticks, year):
    years = ticks // year
    return 3 if years >= 20 else 2 if years >= 10 else 1 if years >= 5 else 0
MAX_U64 = (1 << 64) - 1


def work_rows(folder, prefix, table):
    for row in rows(folder / f"{prefix}.{table}.csv",
                    ("tick", "actor_id", "role_id", "task")):
        actor = int(pixel_id(row["actor_id"]))
        role = uint(row["role_id"], "role")
        expected = ROLES[table].get(row["task"])
        if expected is None or not actor or role != (expected if actor >= 3 else 0):
            raise ValueError("Invalid career task attribution")
        if role:
            yield uint(row["tick"], "tick"), actor, role


def tracked_roles(info):
    version = info.get("career_work_time_version")
    if version == "1":
        return ROLES_TRACKED
    if version == "2" and info.get("material_work_version") in ("1", "2", "3"):
        return (*ROLES_TRACKED, 10)
    if (version in ("3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21") and info.get("material_work_version") == "3" and
            info.get("recovery_runtime_version") in (("3", "4") if version in ("12", "13", "14", "15", "16", "17", "18", "19", "20", "21") else ("3",))):
        if version in ("13", "14", "15", "16", "17", "18", "19", "20", "21"):
            if info.get("teaching_work_version") != "1":
                raise ValueError("Missing paid teaching policy")
            if version in ("14", "15", "16", "17", "18", "19", "20", "21"):
                if info.get("pollution_ledger_evidence_version") != ("5" if version in ("15", "16", "17", "18", "19", "20", "21") else "4"):
                    raise ValueError("Missing paid water finder policy")
                if version in ("16", "17", "18", "19", "20", "21"):
                    if info.get("portable_food_delivery_version") != "1":
                        raise ValueError("Missing paid food delivery policy")
                    if version in ("17", "18", "19", "20", "21"):
                        if info.get("animal_tracking_version") != "1":
                            raise ValueError("Missing paid animal tracking policy")
                        if version in ("18", "19", "20", "21"):
                            if info.get("cooperative_hunting_version") != "1":
                                raise ValueError("Missing paid cooperative hunting policy")
                            if version in ("19", "20", "21"):
                                if info.get("seasonal_observation_version") != "1":
                                    raise ValueError("Missing paid seasonal observation policy")
                                if version in ("20", "21"):
                                    if info.get("migration_routes_version") != "1":
                                        raise ValueError("Missing paid route guidance policy")
                                    if version == "21":
                                        if info.get("carrying_version") != "1":
                                            raise ValueError("Missing paid carrying policy")
                                        return (*ROLES_TRACKED, 9, 10, 2, 3, 1, 11, 13, 14, 15, 16, 17, 18, 19, 20, 21)
                                    return (*ROLES_TRACKED, 9, 10, 2, 3, 1, 11, 13, 14, 15, 16, 17, 18, 19, 20)
                                return (*ROLES_TRACKED, 9, 10, 2, 3, 1, 11, 13, 14, 15, 16, 17, 18, 19)
                            return (*ROLES_TRACKED, 9, 10, 2, 3, 1, 11, 13, 14, 15, 16, 17, 18)
                        return (*ROLES_TRACKED, 9, 10, 2, 3, 1, 11, 13, 14, 15, 16, 17)
                    return (*ROLES_TRACKED, 9, 10, 2, 3, 1, 11, 13, 14, 15, 16)
                return (*ROLES_TRACKED, 9, 10, 2, 3, 1, 11, 13, 14, *((15,) if version == "15" else ()))
            return (*ROLES_TRACKED, 9, 10, 2, 3, 1, 11, 13)
        if version == "12":
            return (*ROLES_TRACKED, 9, 10, 2, 3, 1, 11)
        if version in ("10", "11"):
            return (*ROLES_TRACKED, 9, 10, 2, 3, 1)
        if version == "9":
            return (*ROLES_TRACKED, 9, 10, 2, 3)
        return (*ROLES_TRACKED, 9, 10, 2) if version == "8" else (*ROLES_TRACKED, 9, 10)
    raise ValueError("Unsupported career work time policy")


def material_rows(folder, prefix):
    for row in rows(folder / f"{prefix}.material-work.csv", ("tick", "actor_id")):
        actor = int(pixel_id(row["actor_id"]))
        if actor < 3:
            raise ValueError("Invalid material career actor")
        yield uint(row["tick"], "tick"), actor, 10


def care_rows(folder, prefix, version="3"):
    # The existing treatment receipt is authoritative. Do not count injury
    # admission, assessment, recovery or death closure as caregiver labor.
    fields = ("tick", "kind", "pixel_id", "provider_id", "treatment_tick",
              "rule", "care_level", "wood_paid")
    previous = 0
    for row in rows(folder / f"{prefix}.recovery.csv", fields):
        if row["kind"] != "4":
            continue
        tick, patient, provider, paid_at = (uint(row[k], k, MAX_U64) for k in
            ("tick", "pixel_id", "provider_id", "treatment_tick"))
        if (tick < previous or paid_at != tick or patient < 3 or provider < 3 or
                provider == patient or row["rule"] != "2" or row["care_level"] not in (("1", "2", "3", "4", "5") if version == "4" else ("1",)) or
                row["wood_paid"] != "1"):
            raise ValueError("Invalid paid wound care receipt")
        previous = tick
        yield tick, provider, 9


def construction_rows(folder, prefix):
    # Physical progress and actual tool crafting share this existing ledger.
    for row in rows(folder / f"{prefix}.technology-tool-work.csv",
                    ("tick", "actor_id", "work_before", "work_after")):
        actor = int(pixel_id(row["actor_id"]))
        if actor >= 3:
            yield uint(row["tick"], "construction tick"), actor, 2


def research_rows(folder, prefix):
    # Progress-only rows and terminal rolls are the actual work receipts.
    # Assignment, teaching and abandonment never earn research credit.
    fields = ("tick", "pixel_id", "event_kind", "work", "drawn", "admitted")
    for row in rows(folder / f"{prefix}.research-rolls.csv", fields):
        kind = uint(row["event_kind"], "research event", 7)
        if kind not in (0, 2, 3, 4, 7):
            continue
        actor = int(pixel_id(row["pixel_id"]))
        work = uint(row["work"], "research work", 30)
        if actor < 3 or (kind == 0 and
                (not 0 < work < 30 or row["drawn"] != "0" or row["admitted"] != "0")) or (
                kind != 0 and (work != 30 or row["drawn"] != "1")):
            raise ValueError("Invalid paid research receipt")
        yield uint(row["tick"], "research tick"), actor, 3


def shelter_rows(folder, prefix):
    # Building lifecycle already identifies actual repairs and their workers.
    fields = ("tick", "event_kind", "building_kind", "repairer_id", "builder_id")
    for row in rows(folder / f"{prefix}.buildings.csv", fields):
        if row["event_kind"] != "repaired":
            continue
        actor = int(pixel_id(row["repairer_id"]))
        if actor < 3 or row["building_kind"] != "Shelter" or row["builder_id"]:
            raise ValueError("Invalid paid shelter repair")
        yield uint(row["tick"], "repair tick"), actor, 1


def paid_work_rows(info, folder, prefix):
    sources = [work_rows(folder, prefix, table) for table in ROLES]
    roles = tracked_roles(info)
    if 21 in roles:
        from audit_carrying import paid_rows
        sources.append(paid_rows(folder,prefix))
    if 20 in roles:
        from audit_migration_routes import paid_rows
        sources.append(paid_rows(folder,prefix,int(info["map_width"]),int(info["map_height"])))
    if 19 in roles:
        from audit_seasonal_observation import paid_rows
        sources.append(paid_rows(folder, prefix, int(info["map_width"]), int(info["map_height"])))
    if 18 in roles:
        from audit_cooperative_hunting import paid_rows
        sources.append(paid_rows(folder, prefix))
    if 17 in roles:
        from audit_animal_tracking import paid_rows
        sources.append(paid_rows(folder, prefix, int(info["map_width"]), int(info["map_height"])))
    if 16 in roles:
        from audit_portable_delivery import paid_rows
        sources.append(paid_rows(folder, prefix, int(info["map_width"]), int(info["map_height"])))
    if 15 in roles:
        from audit_waste_handler import paid_rows
        sources.append(paid_rows(folder, prefix))
    if 14 in roles:
        from audit_water_finder import paid_rows
        sources.append(paid_rows(folder, prefix))
    if 13 in roles:
        from audit_teaching_work import paid_rows
        sources.append(paid_rows(folder, prefix))
    if 11 in roles:
        from audit_prospecting import paid_rows
        sources.append(paid_rows(folder, prefix))
    if 2 in roles:
        sources.append(construction_rows(folder, prefix))
    if 3 in roles:
        sources.append(research_rows(folder, prefix))
    if 1 in roles:
        sources.append(shelter_rows(folder, prefix))
    if 10 in roles:
        sources.append(material_rows(folder, prefix))
    if 9 in roles:
        sources.append(care_rows(folder, prefix, info.get("recovery_runtime_version", "3")))
    version = info.get("manure_paid_work_version")
    if version not in (None, "1", "2", "3") or (version in ("2", "3") and info.get("work_accident_version") not in ("3", "4")):
        raise ValueError("Unsupported manure work policy")
    if version:
        sources.append((tick, actor, role) for tick, actor, role, *_ in manure_receipts(folder, prefix, version, slots=cargo_slots(info)))
    batch = info.get("material_batch_version")
    if batch not in (None, "1") or (batch and info.get("work_accident_version") not in ("3", "4")):
        raise ValueError("Unsupported material batch policy")
    multiple = batch == "1"
    cordage = info.get("cordage_work_version")
    if cordage not in (None, "1", "2") or (cordage and 10 not in roles):
        raise ValueError("Unsupported cordage work policy")
    if cordage:
        sources.append((tick, actor, 10) for tick, actor, _ in cordage_receipts(folder, prefix, multiple))
    clothing = info.get("clothing_work_version")
    if clothing not in (None, "1", "2", "3", "4") or (clothing and cordage != "2"):
        raise ValueError("Unsupported clothing work policy")
    if clothing:
        sources.append((tick, actor, 10) for tick, actor, *_ in garment_receipts(folder, prefix, clothing, multiple))
    if clothing in ("3", "4"):
        sources.append((tick, actor, 10) for tick, actor, _, kind, *_ in tool_receipts(folder, prefix, clothing)
                       if kind in ("craft", "repair"))
    handoff_version = info.get("material_handoff_version")
    if handoff_version not in (None, "1", "2") or (handoff_version and (not multiple or clothing not in ("2", "3", "4") or 10 not in roles)):
        raise ValueError("Unsupported material handoff policy")
    if handoff_version:
        sources.append((tick, actor, 10) for tick, actor, *_ in handoffs(folder, prefix, handoff_version))
    equipment = info.get("equipment_production_evidence_version")
    if equipment not in (None, "1", "2") or (equipment and (not multiple or 10 not in roles)):
        raise ValueError("Unsupported equipment production evidence")
    if equipment:
        sources.append((r[0], r[1], 10) for r in equipment_receipts(folder, prefix, equipment))
    merged = heapq.merge(*sources, key=lambda row: row[0])
    if info.get("work_accident_version") not in ("3", "4"):
        return merged
    def ordered():
        for _, group in itertools.groupby(merged, key=lambda row: row[0]):
            yield from sorted(group, key=lambda row: row[1])
    return ordered()


def pixel_rows(folder, prefix, ranked=False, tracked=ROLES_TRACKED, clothing=False, occupation=False, last_role=False, retirement=False):
    counters = tuple(f"career_role_{role}_paid_ticks" for role in tracked)
    ranks = tuple(f"career_role_{role}_paid_rank" for role in tracked)
    for row in rows(folder / f"{prefix}.pixels.csv",
                    ("tick", "event", "pixel_id", "birth_tick", "death_cause",
                     *counters, STAMP, *(ranks if ranked else ()),
                     *(("career_occupation", "career_occupation_since") if occupation else ()),
                     *(("career_last_paid_role",) if last_role else ()),
                     *(("career_retired_since", "career_support_site") if retirement else ()),
                     *(("clothing_issued_tick", "clothing_made", "clothing_received") if clothing else ()))):
        yield uint(row["tick"], "tick"), row


def occupation_appointments(folder, prefix, displacement=False, shelter_closure=False):
    """Replay actual vacancy admission, not a preference or helper task."""
    for row in rows(folder / f"{prefix}.career-positions.csv",
                    ("tick", "pixel_id", "role_id", "event")):
        event = row["event"]
        if event != "appointed" and not (displacement and event == "ruin"):
            continue
        role = uint(row["role_id"], "role")
        if role in (4, 6, 7) or (shelter_closure and role == 1 and event == "ruin"):
            yield uint(row["tick"], "appointment tick"), 6, (int(pixel_id(row["pixel_id"])), role, event)


def audit(root, through):
    info, segments = committed_prefix(root, through)
    tracked = tracked_roles(info)
    counters = tuple(f"career_role_{role}_paid_ticks" for role in tracked)
    ranks = tuple(f"career_role_{role}_paid_rank" for role in tracked)
    role_index = {role: index for index, role in enumerate(tracked)}
    persistent_occupation = info.get("career_work_time_version") in ("4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21")
    last_role = info.get("career_work_time_version") in ("5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21")
    displacement = info.get("career_work_time_version") in ("6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21")
    retirement = info.get("career_work_time_version") in ("7", "8", "9", "10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21")
    supports = SupportEvidence(info.get("workplace_review_version") in ("5", "6", "7"),
                               info.get("workplace_review_version") in ("6", "7"),
                               info.get("food_stock_evidence_version") == "2",
                               info.get("workplace_review_version") == "7", 11 in tracked, 13 in tracked, 14 in tracked, 15 in tracked, 16 in tracked, 17 in tracked, 18 in tracked, 19 in tracked, 20 in tracked, 21 in tracked) if retirement else None
    retired_jobs = {}
    last_roles = {i: 0 for i in (1, 2)} if last_role else {}
    occupations = {i: (0, 0) for i in (1, 2)} if persistent_occupation else {}
    version = info.get("career_paid_rank_version")
    if version not in (None, "1"):
        raise ValueError("Unsupported paid-rank policy")
    ranked = version == "1"
    year = uint(info["ticks_per_year"], "ticks per year")
    if not year:
        raise ValueError("Invalid calendar")
    prefix = f"seed-{info['requested_seed']}"
    # identity -> (arrival, initial age, five counters, last credited tick)
    active = {i: (0, 0, [0]*len(tracked), 0) for i in (1, 2)}
    next_id = 3
    clothing_version = info.get("clothing_work_version")
    family_clothing = clothing_version in ("2", "3", "4")
    garments = {i: (0, 0, 0) for i in (1, 2)} if family_clothing else {}
    paid = Counter()
    retired = Counter()
    samples = 0
    archived_ranks = Counter()
    # Derive promotions from actual paid actions, not age or sampling cadence.
    promotions = Counter()
    # Only current loads survive across segment boundaries. Death removes
    # ownership; the economic auditor separately checks aggregate waste.
    cargo = {}
    cargo_version = info.get("manure_paid_work_version")
    slots = cargo_slots(info)
    spatial_drops = info.get("manure_cargo_lifecycle_version") in ("4", "5", "6")
    if spatial_drops and cargo_version not in ("2", "3"):
        raise ValueError("Spatial cargo evidence requires individual cargo ownership")
    for start, end, folder in segments:
        initial = set()
        final = set()
        work = paid_work_rows(info, folder, prefix)
        events = ((tick, 0, row) for tick, row in pixel_rows(folder, prefix, ranked, tracked, family_clothing, persistent_occupation, last_role, retirement))
        tasks = ((tick, 1, (actor, role)) for tick, actor, role in work)
        clothes = ((r[0], 2, r) for r in garment_receipts(folder, prefix, clothing_version, info.get("material_batch_version") == "1")) if family_clothing else iter(())
        loads = ((r[0], 3, r) for r in manure_receipts(folder, prefix, cargo_version, ownership=True, slots=slots)) if cargo_version in ("2", "3") else iter(())
        drops = ((r[0], 4, r) for r in death_drops(folder, prefix, slots)) if spatial_drops else iter(())
        stocks = ((uint(r["tick"], "stock tick"), 5, r) for r in rows(
            folder / f"{prefix}.services.csv", ("tick", "manure_carried"))) if spatial_drops else iter(())
        appointments = occupation_appointments(
            folder, prefix, displacement, info.get("career_work_time_version") in ("11", "12", "13", "14", "15", "16", "17", "18", "19", "20", "21")
        ) if persistent_occupation else iter(())
        support_actions = supports.segment(folder, prefix, start, end) if retirement else iter(())
        for tick, group in itertools.groupby(heapq.merge(events, tasks, clothes, loads, drops, stocks, appointments, support_actions, key=lambda r: r[0]),
                                              key=lambda r: r[0]):
            if not start <= tick <= end:
                raise ValueError("Career evidence outside committed segment")
            records, actions, clothing_actions, cargo_actions, drop_actions, stock_rows, job_actions, retirement_actions = ([] for _ in range(8))
            buckets = (records, actions, clothing_actions, cargo_actions, drop_actions, stock_rows, job_actions, retirement_actions)
            for _, kind, row in group:
                buckets[kind].append(row)
            pending_drops = {actor: (tile, units) for _, actor, tile, units in drop_actions}
            if len(pending_drops) != len(drop_actions) or (drop_actions and tick <= start):
                raise ValueError("Duplicate or out-of-segment death drop")
            # Initial/fresh origins precede actual work; death and sample rows
            # reflect the completed engine tick. Fatal delivery has no live origin.
            origins = [r for r in records if r["event"] in ("birth", "creation") or
                       (r["event"] == "death" and r["death_cause"] == "4" and
                        int(r["birth_tick"]) == tick and int(r["pixel_id"]) not in active)]
            for row in sorted(origins, key=lambda r: int(r["pixel_id"])):
                ident = int(pixel_id(row["pixel_id"]))
                born = uint(row["birth_tick"], "birth")
                age = uint(row.get("initial_age_years", "0"), "initial age", 18)
                if ident != next_id or born != tick or (age != (18 if row["event"] == "creation" else 0)):
                    raise ValueError("Invalid career identity origin")
                active[ident] = (born, age, [0]*len(tracked), 0)
                if family_clothing:
                    garments[ident] = (0, 0, 0)
                if persistent_occupation:
                    occupations[ident] = (0, 0)
                if last_role:
                    last_roles[ident] = 0
                next_id += 1
            for _, actor, role, _, _, _, before, after in cargo_actions:
                if (tick <= start or actor not in active or (actor, role) not in actions or
                        cargo.get(actor, 0) != before):
                    raise ValueError("Fertilizer cargo ownership mismatch")
                if after:
                    cargo[actor] = after
                    if len(cargo) > slots:
                        raise ValueError("Fertilizer cargo capacity exceeded")
                else:
                    cargo.pop(actor, None)
            for garment in clothing_actions:
                _, actor, _, made, recipient, received = garment[:6]
                market = garment[6] if len(garment) == 7 else 0
                if (tick <= start or actor not in active or recipient not in active or
                        (actor, 10) not in actions):
                    raise ValueError("Garment without live participants and paid work")
                born, age, _, _ = active[recipient]
                if not market and recipient != actor and tick-born >= max(0, 18-age)*year:
                    raise ValueError("Nondependent garment recipient")
                issued, old_made, old_received = garments[actor]
                if made != old_made+1:
                    raise ValueError("Garment maker history mismatch")
                garments[actor] = (issued, made, old_received)
                issued, old_made, old_received = garments[recipient]
                if received != old_received+1 or (issued and tick-issued < year):
                    raise ValueError("Duplicate or premature garment replacement")
                garments[recipient] = (tick, old_made, received)
            if info.get("work_accident_version") in ("1", "2") and len(actions) > 1:
                raise ValueError("Multiple paid actions in a single-slot world tick")
            for actor, role in actions:
                if tick <= start or actor not in active or actor in retired_jobs:
                    raise ValueError("Work before origin, after retirement, or after death/boundary")
                born, age, counts, last = active[actor]
                if tick <= last or tick-born < max(0, 18-age)*year:
                    raise ValueError("Duplicate or underage paid work")
                previous_rank = paid_rank(counts[role_index[role]], year)
                counts[role_index[role]] += 1
                new_rank = paid_rank(counts[role_index[role]], year)
                if ranked and new_rank > previous_rank:
                    promotions[f"{role}:{new_rank}"] += 1
                active[actor] = (born, age, counts, tick)
                paid[str(role)] += 1
                if last_role:
                    last_roles[actor] = role
                if persistent_occupation and not occupations[actor][0]:
                    occupations[actor] = (role, tick)
            for actor, role, event in job_actions:
                if event == "ruin":
                    if tick <= start or actor not in active:
                        raise ValueError("Displacement without actual incumbent and closure")
                    # Shelter responsibility may be supplemental.
                    if role == 1 and occupations[actor][0] != role:
                        continue
                    if occupations[actor][0] != role:
                        raise ValueError("Displacement without actual incumbent and closure")
                    occupations[actor] = (0, 0)
                    continue
                if tick <= start or actor not in active or (actor, role) not in actions:
                    raise ValueError("Primary occupation transfer without actual paid vacancy admission")
                if occupations[actor][0] != role:
                    occupations[actor] = (role, tick)
            for actor, site, since, role, reentry in retirement_actions:
                if tick <= start or actor not in active:
                    raise ValueError("Retirement outside live career")
                if reentry:
                    if retired_jobs.pop(actor, None) != (since, site):
                        raise ValueError("Re-entry without actual retirement")
                else:
                    if actor in retired_jobs or occupations[actor][0] != role:
                        raise ValueError("Retirement without current occupation")
                    occupations[actor] = (0, 0)
                    retired_jobs[actor] = (since, site)
            seen_samples = set()
            for row in records:
                ident = int(pixel_id(row["pixel_id"]))
                kind = row["event"]
                if ident not in active or kind not in ("birth", "creation", "death", "sample"):
                    raise ValueError("Invalid career lifetime transition")
                born, age, counts, last = active[ident]
                observed = [uint(row[k], k, MAX_U64) for k in counters]
                stamp = uint(row[STAMP], STAMP, MAX_U64)
                if (born != uint(row["birth_tick"], "birth") or
                        age != uint(row.get("initial_age_years", "0"), "initial age", 18) or
                        observed != counts or stamp != last):
                    raise ValueError(f"Paid work counter mismatch for Pixel {ident} at {tick}")
                if ranked and [uint(row[k], k, 3) for k in ranks] != [paid_rank(n, year) for n in counts]:
                    raise ValueError(f"Paid-work rank mismatch for Pixel {ident} at {tick}")
                if last_role and uint(row["career_last_paid_role"], "last paid role", 65535) != last_roles[ident]:
                    raise ValueError("Last actual paid role mismatch")
                if retirement and tuple(uint(row[k], k, MAX_U64) for k in ("career_retired_since", "career_support_site")) != retired_jobs.get(ident, (0, 0)):
                    raise ValueError("Retirement and support history mismatch")
                if persistent_occupation:
                    observed_job = (uint(row["career_occupation"], "occupation", 65535),
                                    uint(row["career_occupation_since"], "occupation since", MAX_U64))
                    if observed_job != occupations[ident]:
                        raise ValueError("Persistent occupation history does not reconcile")
                if family_clothing:
                    observed_garment = tuple(uint(row[k], k, MAX_U64) for k in
                        ("clothing_issued_tick", "clothing_made", "clothing_received"))
                    if observed_garment != garments[ident]:
                        raise ValueError("Garment ownership history mismatch")
                if kind == "death":
                    if ident < 3:
                        raise ValueError("Founder death")
                    for role, count in zip(tracked, counts):
                        retired[str(role)] += count
                        if ranked and count:
                            archived_ranks[f"{role}:{paid_rank(count, year)}"] += 1
                    del active[ident]
                    retired_jobs.pop(ident, None)
                    if last_role:
                        del last_roles[ident]
                    if persistent_occupation:
                        del occupations[ident]
                    held = cargo.pop(ident, 0)
                    if spatial_drops and held:
                        tile = uint(row["y"], "death y", 59)*100 + uint(row["x"], "death x", 99)
                        if pending_drops.pop(ident, None) != (tile, held):
                            raise ValueError("Missing or incorrect death-location fertilizer drop")
                    if family_clothing:
                        del garments[ident]
                elif kind == "sample":
                    if ident in seen_samples:
                        raise ValueError("Duplicate career sample")
                    seen_samples.add(ident)
                    samples += 1
                elif any(counts):
                    raise ValueError("New identity inherited work time")
            if pending_drops:
                raise ValueError("Fertilizer drop lacks matching carrier death")
            if len(stock_rows) > 1 or any(uint(row["manure_carried"], "cargo stock", 4*slots) != sum(cargo.values()) for row in stock_rows):
                raise ValueError("Individual cargo does not reconcile with stock snapshot")
            if spatial_drops and tick in (start, end) and not stock_rows:
                raise ValueError("Missing cargo stock boundary")
            if tick == start:
                initial = seen_samples
                if initial != set(active):
                    raise ValueError("Missing initial career snapshot")
            if tick == end:
                final = seen_samples
        if not initial or final != set(active):
            raise ValueError("Missing boundary career snapshot")
    living = Counter()
    living_ranks = Counter()
    for _, _, counts, _ in active.values():
        for role, count in zip(tracked, counts):
            living[str(role)] += count
            if ranked and count:
                living_ranks[f"{role}:{paid_rank(count, year)}"] += 1
    if any(paid[str(r)] != retired[str(r)] + living[str(r)] for r in tracked):
        raise ValueError("Lifetime work totals do not reconcile")
    return dict(checkpoint_tick=through, source_revision=info["source_revision"],
                scope="paid_action_ticks_not_full_time_equivalent_years",
                living_mortals=len(active)-2, mortal_identities=next_id-3,
                samples_verified=samples, paid_ticks={str(r): paid[str(r)] for r in tracked},
                living_paid_ticks=dict(living), archived_paid_ticks={str(r): retired[str(r)] for r in tracked},
                **({"paid_rank_scope": "conservative_actual_action_time_only",
                    "living_role_rank_counts": dict(living_ranks),
                    "archived_role_rank_counts": dict(archived_ranks),
                    "earned_rank_promotions": dict(promotions)} if ranked else {}))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--through-tick", type=int, required=True)
    args = parser.parse_args()
    try:
        print(json.dumps(audit(args.root, args.through_tick), sort_keys=True))
        return 0
    except (OSError, ValueError, KeyError, TypeError):
        LOG.exception("Career work time audit failed")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
