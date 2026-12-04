"""Strict, read-only validation of stable building identity and lifecycle evidence."""
from observatory_evidence import rows, uint

MAX_U64 = (1 << 64) - 1
KINDS = {"Campfire", "Shelter", "Food store", "Prepared field",
         "Irrigation channel", "Livestock enclosure"}
EVENT_FIELDS = ("tick", "event_kind", "building_local_id", "building_kind",
                "site_slot", "tile", "x", "y", "started_tick", "finished_tick",
                "builder_id", "work", "required_work", "stage",
                "condition_percent", "repairer_id")
SAMPLE_FIELDS = ("tick", "building_local_id", "building_kind", "site_slot",
                 "tile", "x", "y", "started_tick", "finished_tick",
                 "last_work_tick", "builder_id", "stage", "work",
                 "required_work", "condition_percent", "last_repair_tick",
                 "last_repairer_id", "manager_id", "manager_since",
                 "manager_assignments", "manager_vacancies", "occupied_beds",
                 "bed_capacity")

def optional_uint(row, field, maximum=MAX_U64):
    return uint(row[field], field, maximum) if row[field] else None

def building_history(event_path, sample_path, world_id, final_tick):
    state, events, event_ids = {}, [], set()
    for row in rows(event_path, EVENT_FIELDS):
        tick = uint(row["tick"], "building event tick", MAX_U64)
        local = uint(row["building_local_id"], "building local id", MAX_U64)
        started = uint(row["started_tick"], "building start tick", MAX_U64)
        kind, action, stage = row["building_kind"], row["event_kind"], row["stage"]
        slot, tile = uint(row["site_slot"], "site slot"), uint(row["tile"], "tile")
        x, y = uint(row["x"], "x"), uint(row["y"], "y")
        work, required = uint(row["work"], "work"), uint(row["required_work"], "required_work")
        finished = optional_uint(row, "finished_tick")
        builder, repairer = optional_uint(row, "builder_id"), optional_uint(row, "repairer_id")
        condition = optional_uint(row, "condition_percent", 100)
        key = str(local)
        if (not local or local != started or started > tick or tick > final_tick or
                kind not in KINDS or required == 0 or work > required or
                stage not in ("building", "complete", "abandoned") or
                condition is not None and condition > 100):
            raise ValueError("Invalid building event identity or values")
        if action not in ("started", "resumed", "completed", "abandoned", "repaired"):
            raise ValueError("Unknown building lifecycle event")
        old = state.get(key)
        expected_stage = {"started": "building", "resumed": "building",
                          "completed": "complete", "abandoned": "abandoned",
                          "repaired": "complete"}[action]
        if stage != expected_stage or (builder and repairer):
            raise ValueError("Building event actor or stage is inconsistent")
        if action == "started":
            if old or tick != started or finished or not builder or work >= required:
                raise ValueError("Invalid building start transition")
            old = {"kind": kind, "slot": slot, "tile": tile, "x": x, "y": y,
                   "started": started, "stage": "building", "work": work,
                   "required": required, "finished": None, "last_event": 0,
                   "contributors": set()}
            state[key] = old
        else:
            if not old or (old["kind"], old["tile"], old["x"], old["y"], old["started"]) != (kind, tile, x, y, started):
                raise ValueError("Building event references an unknown or changed identity")
            if tick <= old["last_event"] or work < old["work"] or required != old["required"]:
                raise ValueError("Building event chronology or work regressed")
            allowed = {"resumed": old["stage"] == "abandoned",
                       "completed": old["stage"] == "building" and work == required,
                       "abandoned": old["stage"] == "building" and work < required,
                       "repaired": old["stage"] == "complete" and kind == "Shelter" and condition is not None}
            if not allowed[action]:
                raise ValueError("Impossible building lifecycle transition")
            if action in ("resumed",) and (finished or not builder):
                raise ValueError("Invalid building resume")
            if action in ("completed", "abandoned") and finished != tick:
                raise ValueError("Terminal building event lacks its finish tick")
            if action == "repaired" and (finished != old["finished"] or not repairer):
                raise ValueError("Repair event lacks completed shelter provenance")
            old["stage"], old["work"] = stage, work
            old["finished"] = finished or None
        if action in ("started", "resumed", "completed") and not builder:
            raise ValueError("Construction work lacks a builder")
        if action == "repaired" and (builder or not repairer):
            raise ValueError("Repair attribution is invalid")
        actor = builder or repairer
        if actor:
            old["contributors"].add(str(actor))
        old["last_event"] = tick
        event_id = f"{world_id}:building:{local}:{tick}:{action}"
        if event_id in event_ids:
            raise ValueError("Duplicate building event identity")
        event_ids.add(event_id)
        events.append({"event_id": event_id, "building_id": f"{world_id}:building:{local}",
                       "tick": str(tick), "event_kind": action,
                       "builder_id": str(builder) if builder else None,
                       "repairer_id": str(repairer) if repairer else None,
                       "stage": stage, "work": work, "required_work": required})

    final_rows = {}
    for row in rows(sample_path, SAMPLE_FIELDS):
        tick = uint(row["tick"], "building sample tick", MAX_U64)
        if tick > final_tick:
            raise ValueError("Future building sample")
        if tick != final_tick:
            continue
        local = uint(row["building_local_id"], "building local id", MAX_U64)
        started = uint(row["started_tick"], "building start tick", MAX_U64)
        kind, stage = row["building_kind"], row["stage"]
        work, required = uint(row["work"], "work"), uint(row["required_work"], "required_work")
        finished = optional_uint(row, "finished_tick")
        last_work = uint(row["last_work_tick"], "last work tick", MAX_U64)
        active_builder = optional_uint(row, "builder_id")
        condition = optional_uint(row, "condition_percent", 100)
        repair_tick = optional_uint(row, "last_repair_tick")
        repairer = optional_uint(row, "last_repairer_id")
        manager = optional_uint(row, "manager_id")
        manager_since = optional_uint(row, "manager_since")
        manager_assignments = optional_uint(row, "manager_assignments")
        manager_vacancies = optional_uint(row, "manager_vacancies")
        occupied = optional_uint(row, "occupied_beds")
        capacity = optional_uint(row, "bed_capacity")
        key = str(local)
        if (not local or local != started or kind not in KINDS or stage not in ("building", "complete", "abandoned") or
                not required or work > required or last_work < started or last_work > tick or
                condition is not None and condition > 100 or
                (stage == "building" and (finished or work >= required or not active_builder)) or
                (stage == "complete" and (not finished or work != required or active_builder)) or
                (stage == "abandoned" and (not finished or work >= required or active_builder))):
            raise ValueError("Invalid final building sample")
        if (occupied is None) != (capacity is None) or (capacity is not None and occupied > capacity):
            raise ValueError("Invalid building occupancy sample")
        if (repair_tick is not None and repair_tick > tick) or (repair_tick and not repairer) or (repairer and not repair_tick):
            raise ValueError("Invalid building repair sample")
        if (manager is None) != (manager_since is None) and manager is None:
            if manager_since not in (None, 0):
                raise ValueError("Manager timestamps lack an assigned manager")
        if key in final_rows:
            raise ValueError("Duplicate final building sample")
        final_rows[key] = {"building_id": f"{world_id}:building:{local}",
            "building_kind": kind, "site_slot": uint(row["site_slot"], "site slot"),
            "tile": uint(row["tile"], "tile"), "x": uint(row["x"], "x"), "y": uint(row["y"], "y"),
            "started_tick": str(started), "finished_tick": str(finished) if finished else None,
            "stage": stage, "work": {"completed": work, "required": required},
            "active_builder_id": str(active_builder) if active_builder else None,
            "condition_percent": condition, "last_repair_tick": str(repair_tick) if repair_tick is not None else None,
            "last_repairer_id": str(repairer) if repairer else None,
            "manager_id": str(manager) if manager else None,
            "manager_since_tick": str(manager_since) if manager_since else None,
            "manager_assignments": manager_assignments,
            "manager_vacancies": manager_vacancies,
            "occupied_beds": occupied, "bed_capacity": capacity,
            "contributor_ids": []}

    if set(final_rows) != set(state):
        raise ValueError("Final building samples do not cover the event history")
    for key, sample in final_rows.items():
        history = state[key]
        if (sample["building_kind"] != history["kind"] or sample["tile"] != history["tile"] or
                sample["x"] != history["x"] or sample["y"] != history["y"] or
                sample["stage"] != history["stage"] or
                sample["finished_tick"] != (str(history["finished"]) if history["finished"] else None) or
                sample["work"]["required"] != history["required"] or
                (sample["stage"] != "building" and sample["work"]["completed"] != history["work"])):
            raise ValueError("Final building sample conflicts with lifecycle events")
        sample["contributor_ids"] = sorted(history["contributors"], key=int)
    return sorted(final_rows.values(), key=lambda b: int(b["started_tick"])), events
