"""Validate append-only building lifecycle events from a committed lab run."""
from observatory_evidence import rows, uint

MAX_U64 = (1 << 64) - 1
WORLD_WIDTH, WORLD_HEIGHT = 100, 60
KINDS = {"Campfire", "Shelter", "Food store", "Prepared field",
         "Irrigation channel", "Livestock enclosure"}
EVENT_FIELDS = ("tick", "event_kind", "building_local_id", "building_kind",
                "site_slot", "tile", "x", "y", "started_tick", "finished_tick",
                "builder_id", "work", "required_work", "stage",
                "condition_percent", "repairer_id")
COUNT_FIELDS = ("tick", "site_count")
SAMPLE_FIELDS = ("tick", "building_local_id", "building_kind", "site_slot",
                 "tile", "x", "y", "started_tick", "finished_tick",
                 "last_work_tick", "builder_id", "stage", "work",
                 "required_work", "condition_percent", "last_repair_tick",
                 "last_repairer_id", "manager_id", "manager_since", "manager_last_near",
                 "manager_assignments", "manager_vacancies", "occupied_beds",
                 "bed_capacity")

def optional_uint(row, field, maximum=MAX_U64):
    return uint(row[field], field, maximum) if row[field] else None

def read_building_events(event_path, world_id, final_tick):
    state, events, event_ids = {}, [], set()
    for row in rows(event_path, EVENT_FIELDS):
        tick = uint(row["tick"], "building event tick", MAX_U64)
        local = uint(row["building_local_id"], "building local id", MAX_U64)
        started = uint(row["started_tick"], "building start tick", MAX_U64)
        kind, action, stage = row["building_kind"], row["event_kind"], row["stage"]
        slot, tile = uint(row["site_slot"], "site slot"), uint(row["tile"], "tile")
        x, y = uint(row["x"], "x"), uint(row["y"], "y")
        if (tile >= WORLD_WIDTH * WORLD_HEIGHT or
                x != tile % WORLD_WIDTH or y != tile // WORLD_WIDTH):
            raise ValueError("Building event coordinates do not match tile")
        work, required = uint(row["work"], "work"), uint(row["required_work"], "required_work")
        finished = uint(row["finished_tick"], "finished_tick", MAX_U64)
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
            if (old or any(item["slot"] == slot for item in state.values()) or
                    tick != started or finished != 0 or not builder or work >= required):
                raise ValueError("Invalid building start transition")
            old = {"kind": kind, "slot": slot, "tile": tile, "x": x, "y": y,
                   "started": started, "stage": "building", "work": work,
                   "required": required, "finished": 0, "last_event": 0,
                   "active_builder": builder, "last_repair_tick": None,
                   "last_repairer": None, "contributors": set()}
            state[key] = old
        else:
            if not old or (old["kind"], old["slot"], old["tile"], old["x"], old["y"], old["started"]) != (kind, slot, tile, x, y, started):
                raise ValueError("Building event references an unknown or changed identity")
            # A late death can abandon an admission on its very first tick.
            # This is the only legal same-tick transition on one building.
            late_death = (tick == old["last_event"] and action == "abandoned" and
                          old.get("last_action") in ("started", "resumed") and
                          builder is None and work == old["work"])
            if ((tick <= old["last_event"] and not late_death) or
                    work < old["work"] or required != old["required"]):
                raise ValueError("Building event chronology or work regressed")
            allowed = {"resumed": old["stage"] == "abandoned",
                       "completed": old["stage"] == "building" and work == required,
                       "abandoned": old["stage"] == "building" and work < required,
                       "repaired": old["stage"] == "complete" and kind == "Shelter" and condition is not None}
            if not allowed[action]:
                raise ValueError("Impossible building lifecycle transition")
            if action == "completed" and builder != old["active_builder"]:
                raise ValueError("Completion builder differs from active builder")
            if action == "abandoned" and builder is not None and builder != old["active_builder"]:
                raise ValueError("Abandonment builder differs from active builder")
            if action == "resumed" and (finished != 0 or not builder):
                raise ValueError("Invalid building resume")
            if action in ("completed", "abandoned") and finished != tick:
                raise ValueError("Terminal building event lacks its finish tick")
            if action == "repaired" and (finished != old["finished"] or not repairer):
                raise ValueError("Repair event lacks completed shelter provenance")
            old["stage"], old["work"] = stage, work
            old["finished"] = finished
            if action == "resumed":
                old["active_builder"] = builder
            elif action in ("completed", "abandoned"):
                old["active_builder"] = None
            elif action == "repaired":
                old["last_repair_tick"], old["last_repairer"] = tick, repairer
        if action in ("started", "resumed", "completed") and not builder:
            raise ValueError("Construction work lacks a builder")
        if action == "repaired" and (builder or not repairer):
            raise ValueError("Repair attribution is invalid")
        actor = builder or repairer
        if actor:
            old["contributors"].add(str(actor))
        old["last_event"] = tick
        old["last_action"] = action
        event_id = f"{world_id}:building:{local}:{tick}:{action}"
        if event_id in event_ids:
            raise ValueError("Duplicate building event identity")
        event_ids.add(event_id)
        events.append({"event_id": event_id, "building_id": f"{world_id}:building:{local}",
                       "tick": str(tick), "event_kind": action,
                       "builder_id": str(builder) if builder else None,
                       "repairer_id": str(repairer) if repairer else None,
                       "stage": stage, "work": work, "required_work": required})

    return state, events
