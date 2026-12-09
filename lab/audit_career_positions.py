"""Reconcile actual site-owned position receipts with committed building state."""
import argparse
import json
import logging
from collections import Counter
from pathlib import Path

from observatory_evidence import rows, uint, pixel_id
from observatory_segment_prefix import committed_prefix

LOG = logging.getLogger(__name__)
RELEASES = {"death", "ruin", "qualification_lost", "absence", "worker_missing", "transfer", "retired"}


def audit(root, through):
    info, segments = committed_prefix(root, through, ("career-positions", "building-samples"))
    prefix = f"seed-{info['requested_seed']}"
    # building ID -> (manager, since, assignments, vacancies)
    state = {}
    active = {}
    version = info.get("farm_position_version")
    if version not in (None, "1", "2", "3"):
        raise ValueError("Unsupported workplace position policy")
    farm_positions = version in ("1", "2", "3")
    reviewed = version == "3"
    review_version = info.get("workplace_review_version")
    transfers = review_version in ("2", "3", "4", "5", "6", "7")
    retirement = review_version in ("4", "5", "6", "7")
    if reviewed != (review_version in ("1", "2", "3", "4", "5", "6", "7")):
        raise ValueError("Workplace review identity mismatch")
    stamps = {}
    primary = {}
    role_kinds = {1: "Shelter"}
    if farm_positions:
        role_kinds[4] = "Prepared field"
    if version in ("2", "3"):
        role_kinds.update({6: "Livestock enclosure", 7: "Food store"})
    building_roles = {}
    building_slots = {}
    counts = Counter()
    tenure_ticks = 0
    for start, end, path in segments:
        fields = ("tick", "pixel_id", "building_local_id", "site_slot", "role_id",
                  "event", "since", "assignments", "vacancies")
        if reviewed:
            fields += ("review_age", "decision", "rank", "reconsider_factor", "reconsider_bps", "required", "staffed")
        pending = {}
        last_reviews = {}
        current_tick = start
        for row in rows(path / f"{prefix}.career-positions.csv", fields):
            tick = uint(row["tick"], "tick")
            if tick < current_tick or (tick != current_tick and pending):
                raise ValueError("Unfinished or nonchronological career transfer")
            if tick != current_tick:
                last_reviews.clear()
                current_tick = tick
            ident = int(pixel_id(row["pixel_id"]))
            building, since, assigned, vacant = (
                uint(row[k], k) for k in ("building_local_id", "since", "assignments", "vacancies"))
            kind = row["event"]
            role = uint(row["role_id"], "role")
            key = (role, ident)
            if (not start <= tick <= end or not 0 < building <= since <= tick or
                    not ident or role not in role_kinds or vacant > assigned):
                raise ValueError("Invalid position receipt")
            if building_roles.setdefault(building, role) != role:
                raise ValueError("Workplace role changed for immutable building identity")
            slot = uint(row["site_slot"], "site slot")
            if building_slots.setdefault(building, slot) != slot:
                raise ValueError("Workplace site slot changed for immutable building identity")
            manager, old_since, old_assigned, old_vacant = state.get(building, (0, 0, 0, 0))
            if reviewed:
                age, decision, rank, factor, bps, required, staffed = (uint(row[k], k) for k in fields[-7:])
                if kind != "reviewed" and any((age, decision, rank, factor, bps, required, staffed)):
                    raise ValueError("Non-review receipt contains review context")
            if kind == "reviewed":
                if (not reviewed or role == 1 or manager != ident or since != old_since or
                        (assigned, vacant) != (old_assigned, old_vacant) or primary.get(ident) != building or
                        age < 18 or age <= stamps.get(building, 0) or decision not in ((1, 3, 5) if retirement else (1, 3)) or rank > 3 or
                        not 50 <= factor <= 150 or not 1 <= staffed <= required+int(transfers) or not required or
                        (staffed <= required and bps not in (0, max(1, 10*factor//100))) or
                        (staffed > required and (not transfers or not (0 if retirement else 1) <= bps <= 3000)) or
                        (decision == 3 and not bps)):
                    raise ValueError("Invalid essential-workplace review")
                stamps[building] = age
                last_reviews[building] = (ident, decision, required, staffed)
            elif kind == "appointed":
                if manager or key in active or since != tick or (
                        assigned, vacant) != (old_assigned + 1, old_vacant):
                    raise ValueError("Invalid career appointment")
                # A transfer must replace the source and appoint its former
                # incumbent to a different-role vacancy within this tick.
                if transfers:
                    for source, entry in list(pending.items()):
                        former, old_role, replaced, moved = entry
                        if building == source:
                            if ident == former or role != old_role or replaced:
                                raise ValueError("Invalid source replacement")
                            replaced = True
                        if ident == former:
                            if building == source or role == old_role or moved:
                                raise ValueError("Invalid transfer destination")
                            moved = True
                        if replaced and moved:
                            del pending[source]
                        else:
                            pending[source] = (former, old_role, replaced, moved)
                state[building] = (ident, since, assigned, vacant)
                active[key] = building
                if reviewed and role != 1:
                    if ident in primary:
                        raise ValueError("Duplicate primary economic workplace")
                    primary[ident] = building
                    stamps[building] = 0
            elif kind in RELEASES:
                if manager != ident or old_since != since or active.get(key) != building or (
                        assigned, vacant) != (old_assigned, old_vacant + 1):
                    raise ValueError("Invalid career departure")
                if kind == "worker_missing":
                    raise ValueError("Position departed without authoritative worker history")
                if kind in ("transfer", "retired"):
                    if kind == "retired" and not retirement:
                        raise ValueError("Unsupported retirement")
                    review = last_reviews.get(building)
                    if (not transfers or not review or review[0] != ident or review[1] != (5 if kind == "retired" else 3) or
                            review[3] != review[2]+1 or building in pending):
                        raise ValueError("Transfer without reviewed actual surplus")
                    pending[building] = (ident, role, False, kind == "retired")
                tenure_ticks += tick - since
                state[building] = (0, 0, assigned, vacant)
                del active[key]
                if reviewed and role != 1:
                    if primary.pop(ident, None) != building:
                        raise ValueError("Missing primary workplace on release")
                    stamps[building] = 0
            else:
                raise ValueError("Unknown career event")
            counts[kind] += 1
        if pending:
            raise ValueError("Unfinished career transfer at segment boundary")
        # Check every end-of-segment snapshot, not merely the final total.
        fields = ("tick", "building_local_id", "site_slot", "manager_id", "manager_since",
                  "manager_assignments", "manager_vacancies")
        found = {}
        if farm_positions:
            fields += ("building_kind",)
        if reviewed:
            fields += ("manager_review_age",)
        for row in rows(path / f"{prefix}.building-samples.csv", fields):
            if uint(row["tick"], "tick") != end or not row["manager_assignments"]:
                continue
            building = uint(row["building_local_id"], "building id")
            if (building in building_slots and
                    uint(row["site_slot"], "site slot") != building_slots[building]):
                raise ValueError("Workplace site slot differs from checkpoint snapshot")
            if building in found:
                raise ValueError("Repeated building position snapshot")
            if farm_positions and building in building_roles and row["building_kind"] != role_kinds[building_roles[building]]:
                raise ValueError("Workplace role conflicts with building type")
            if reviewed and building in stamps and uint(row["manager_review_age"], "review age") != stamps[building]:
                raise ValueError("Workplace review stamp differs from checkpoint snapshot")
            found[building] = (int(pixel_id(row["manager_id"])) if row["manager_id"] else 0,
                               uint(row["manager_since"], "since"),
                               uint(row["manager_assignments"], "assignments"),
                               uint(row["manager_vacancies"], "vacancies"))
        if any(found.get(k) != v for k, v in state.items()) or any(
                v != state.get(k, (0, 0, 0, 0)) for k, v in found.items()):
            raise ValueError("Career receipts do not reconcile with persisted building positions")
    return dict(checkpoint_tick=through, source_revision=info["source_revision"],
                scope="site_responsibility_not_full_time_employment",
                events=dict(counts), active_positions=len(active),
                completed_responsibility_ticks=tenure_ticks,
                **({"active_farm_positions": sum(role == 4 for role, _ in active),
                    "active_shelter_positions": sum(role == 1 for role, _ in active),
                    **({"active_store_positions": sum(role == 7 for role, _ in active),
                        "active_livestock_positions": sum(role == 6 for role, _ in active)} if version in ("2", "3") else {})} if farm_positions else {}))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--through-tick", required=True, type=int)
    args = parser.parse_args()
    try:
        print(json.dumps(audit(args.root, args.through_tick), sort_keys=True))
        return 0
    except (OSError, KeyError, TypeError, ValueError):
        LOG.exception("Career position audit failed")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
