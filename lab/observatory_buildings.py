"""Reconcile final building samples against their append-only event history."""
from bisect import bisect_right
from observatory_evidence import rows, uint
from observatory_building_events import (
    COUNT_FIELDS, KINDS, MAX_U64, SAMPLE_FIELDS, WORLD_HEIGHT, WORLD_WIDTH,
    optional_uint, read_building_events,
)

def building_history(event_path, sample_path, count_path, world_id, final_tick):
    state, events = read_building_events(event_path, world_id, final_tick)
    final_rows, sample_counts = {}, {}
    started_ticks = sorted(item["started"] for item in state.values())
    seen_tick, seen_ids = None, set()
    for row in rows(sample_path, SAMPLE_FIELDS):
        tick = uint(row["tick"], "building sample tick", MAX_U64)
        if tick > final_tick:
            raise ValueError("Future building sample")
        # All snapshots must identify the same permanent sites as the event log.
        # Reset the bounded identity set only at a new chronological boundary.
        if tick != seen_tick:
            seen_tick, seen_ids = tick, set()
        local = uint(row["building_local_id"], "building local id", MAX_U64)
        started = uint(row["started_tick"], "building start tick", MAX_U64)
        tile, x, y = (uint(row["tile"], "tile"), uint(row["x"], "x"),
                      uint(row["y"], "y"))
        if (tile >= WORLD_WIDTH * WORLD_HEIGHT or
                x != tile % WORLD_WIDTH or y != tile // WORLD_WIDTH):
            raise ValueError("Building sample coordinates do not match tile")
        slot = uint(row["site_slot"], "site slot")
        key = str(local)
        history = state.get(key)
        if (not history or local != started or started > tick or
                (row["building_kind"], slot, tile, x, y, started) !=
                (history["kind"], history["slot"], history["tile"],
                 history["x"], history["y"], history["started"])):
            raise ValueError("Historical building sample conflicts with permanent identity")
        if key in seen_ids:
            raise ValueError("Duplicate building identity at snapshot boundary")
        seen_ids.add(key)
        sample_counts[tick] = sample_counts.get(tick, 0) + 1
        if tick != final_tick:
            continue
        kind, stage = row["building_kind"], row["stage"]
        work, required = uint(row["work"], "work"), uint(row["required_work"], "required_work")
        finished = uint(row["finished_tick"], "finished_tick", MAX_U64)
        last_work = uint(row["last_work_tick"], "last work tick", MAX_U64)
        active_builder = optional_uint(row, "builder_id")
        condition = optional_uint(row, "condition_percent", 100)
        repair_tick = optional_uint(row, "last_repair_tick")
        repairer = optional_uint(row, "last_repairer_id")
        manager = optional_uint(row, "manager_id")
        manager_since = optional_uint(row, "manager_since")
        manager_last_near = optional_uint(row, "manager_last_near")
        manager_assignments = optional_uint(row, "manager_assignments")
        manager_vacancies = optional_uint(row, "manager_vacancies")
        occupied = optional_uint(row, "occupied_beds")
        capacity = optional_uint(row, "bed_capacity")
        key = str(local)
        if (not local or local != started or kind not in KINDS or stage not in ("building", "complete", "abandoned") or
                not required or work > required or last_work < started or last_work > tick or
                condition is not None and condition > 100 or
                (stage == "building" and (finished != 0 or work >= required or not active_builder)) or
                (stage == "complete" and (finished == 0 or work != required or active_builder)) or
                (stage == "abandoned" and (finished == 0 or work >= required or active_builder))):
            raise ValueError("Invalid final building sample")
        if (occupied is None) != (capacity is None) or (capacity is not None and occupied > capacity):
            raise ValueError("Invalid building occupancy sample")
        if ((condition is None) != (repair_tick is None) or
                (repair_tick is not None and repair_tick > tick) or
                (repair_tick and not repairer) or (repairer and not repair_tick)):
            raise ValueError("Invalid building repair sample")
        tracked_hut_state = any(value is not None for value in
                                (condition, repair_tick, repairer, manager, occupied, capacity))
        if tracked_hut_state and (kind != "Shelter" or stage != "complete"):
            raise ValueError("Shelter-only state is attached to a non-completed shelter")
        role_values = (manager_since, manager_last_near, manager_assignments, manager_vacancies)
        if any(value is None for value in role_values) != all(value is None for value in role_values):
            raise ValueError("Incomplete building responsibility sample")
        if manager is None:
            if (manager_since not in (None, 0) or manager_last_near not in (None, 0) or
                    manager_assignments is not None and manager_vacancies is not None and
                    manager_assignments != manager_vacancies):
                raise ValueError("Manager counters lack an assigned manager")
        elif (kind != "Shelter" or stage != "complete" or not finished or
              not manager_since or not manager_last_near or not manager_assignments or
              manager_since < finished or manager_since > manager_last_near or
              manager_last_near > tick or manager_vacancies > manager_assignments or
              manager_assignments - manager_vacancies != 1):
            raise ValueError("Invalid building responsibility history")
        if key in final_rows or any(item["site_slot"] == uint(row["site_slot"], "site slot")
                                    for item in final_rows.values()):
            raise ValueError("Duplicate final building identity or site slot")
        final_rows[key] = {"building_id": f"{world_id}:building:{local}",
            "building_kind": kind, "site_slot": uint(row["site_slot"], "site slot"),
            "tile": tile, "x": x, "y": y,
            "started_tick": str(started), "finished_tick": str(finished) if finished else None,
            "last_work_tick": str(last_work), "stage": stage, "work": {"completed": work, "required": required},
            "active_builder_id": str(active_builder) if active_builder else None,
            "condition_percent": condition, "last_repair_tick": str(repair_tick) if repair_tick is not None else None,
            "last_repairer_id": str(repairer) if repairer else None,
            "manager_id": str(manager) if manager else None,
            "manager_since_tick": str(manager_since) if manager_since else None,
            "manager_last_near_tick": str(manager_last_near) if manager_last_near else None,
            "manager_assignments": manager_assignments,
            "manager_vacancies": manager_vacancies,
            "occupied_beds": occupied, "bed_capacity": capacity,
            "contributor_ids": []}

    counts = {}
    for row in rows(count_path, COUNT_FIELDS):
        at = uint(row["tick"], "building count tick", MAX_U64)
        if at > final_tick or at in counts:
            raise ValueError("Future or duplicate building count boundary")
        counts[at] = uint(row["site_count"], "building count")
    if final_tick not in counts or set(sample_counts) - set(counts):
        raise ValueError("Missing building count boundary")
    if any(counts[at] != sample_counts.get(at, 0) for at in counts):
        raise ValueError("Building count does not reconcile with sample rows")
    # No site is destroyed or reused under this schema. Every started site
    # must appear at every declared snapshot from its start tick onward.
    if any(count != bisect_right(started_ticks, at) for at, count in counts.items()):
        raise ValueError("Historical building count does not cover all started sites")
    if set(final_rows) != set(state):
        raise ValueError("Final building samples do not cover the event history")
    for key, sample in final_rows.items():
        history = state[key]
        if (sample["building_kind"] != history["kind"] or
                sample["site_slot"] != history["slot"] or sample["tile"] != history["tile"] or
                sample["x"] != history["x"] or sample["y"] != history["y"] or
                sample["stage"] != history["stage"] or
                sample["finished_tick"] != (str(history["finished"]) if history["finished"] else None) or
                sample["work"]["required"] != history["required"] or
                (sample["stage"] == "building" and
                 (sample["work"]["completed"] < history["work"] or
                  uint(sample["last_work_tick"], "last work tick", MAX_U64) < history["last_event"])) or
                (sample["stage"] != "building" and sample["work"]["completed"] != history["work"])):
            raise ValueError("Final building sample conflicts with lifecycle events")
        if sample["active_builder_id"] != (str(history["active_builder"]) if history["active_builder"] else None):
            raise ValueError("Final active builder conflicts with lifecycle events")
        if history["last_repair_tick"] is not None:
            if (sample["last_repair_tick"] != str(history["last_repair_tick"]) or
                    sample["last_repairer_id"] != str(history["last_repairer"])):
                raise ValueError("Final repair provenance conflicts with lifecycle events")
        elif sample["last_repair_tick"] not in (None, "0") or sample["last_repairer_id"] is not None:
            raise ValueError("Final repair sample has no matching repair event")
        sample["contributor_ids"] = sorted(history["contributors"], key=int)
    return sorted(final_rows.values(), key=lambda b: int(b["started_tick"])), events