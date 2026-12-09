"""Validate one building sample against the lifecycle evidence available at its tick."""
from observatory_evidence import uint
from observatory_building_events import KINDS, MAX_U64, WORLD_HEIGHT, WORLD_WIDTH, optional_uint


def validate_building_sample(row, history, prior_events, world_id, tick, previous=None):
    """Return a normalized sample, rejecting impossible historical states."""
    local = uint(row["building_local_id"], "building local id", MAX_U64)
    started = uint(row["started_tick"], "building start tick", MAX_U64)
    tile, x, y = (uint(row["tile"], "tile"), uint(row["x"], "x"),
                  uint(row["y"], "y"))
    slot = uint(row["site_slot"], "site slot")
    kind, stage = row["building_kind"], row["stage"]
    if (tile >= WORLD_WIDTH * WORLD_HEIGHT or
            x != tile % WORLD_WIDTH or y != tile // WORLD_WIDTH):
        raise ValueError("Building sample coordinates do not match tile")
    if (not local or local != started or started > tick or not history or
            (kind, slot, tile, x, y, started) !=
            (history["kind"], history["slot"], history["tile"],
             history["x"], history["y"], history["started"])):
        raise ValueError("Historical building sample conflicts with permanent identity")
    if not prior_events:
        raise ValueError("Building sample predates its first lifecycle event")

    work = uint(row["work"], "work")
    required = uint(row["required_work"], "required_work")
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

    if (kind not in KINDS or stage not in ("building", "complete", "abandoned") or
            not required or work > required or last_work < started or last_work > tick or
            condition is not None and condition > 100):
        raise ValueError("Invalid historical building sample values")

    if previous is not None:
        if work < previous["work"] or last_work < previous["last_work_tick"]:
            raise ValueError("Historical building work regressed between snapshots")
        if work > previous["work"] and last_work <= previous["last_work_tick"]:
            raise ValueError("Building work advanced without a newer work tick")

    latest = prior_events[-1]
    if (stage != latest["stage"] or required != latest["required_work"] or
            work < latest["work"]):
        raise ValueError("Historical building stage or work conflicts with lifecycle events")

    if stage == "building":
        expected_builder = latest["builder_id"]
        if (latest["event_kind"] not in ("started", "resumed") or
                not expected_builder or active_builder != int(expected_builder) or
                finished != 0 or work >= required or last_work < int(latest["tick"])):
            raise ValueError("Invalid historical active construction state")
    else:
        terminal_kind = "completed" if stage == "complete" else "abandoned"
        terminal = next((event for event in reversed(prior_events)
                         if event["event_kind"] == terminal_kind), None)
        if (not terminal or finished != int(terminal["tick"]) or
                active_builder is not None or work != latest["work"]):
            raise ValueError("Historical terminal building state conflicts with lifecycle events")
        if stage == "complete" and work != required:
            raise ValueError("Completed building lacks required work")
        if stage == "abandoned" and work >= required:
            raise ValueError("Abandoned building has completed work")
        if last_work > finished:
            raise ValueError("Building work occurs after its terminal tick")

    last_repair = next((event for event in reversed(prior_events)
                        if event["event_kind"] == "repaired"), None)
    if last_repair:
        if (repair_tick != int(last_repair["tick"]) or
                repairer != int(last_repair["repairer_id"])):
            raise ValueError("Historical repair provenance conflicts with lifecycle events")
    elif repair_tick not in (None, 0) or repairer is not None:
        raise ValueError("Historical repair sample has no matching repair event")

    if ((condition is None) != (repair_tick is None) or
            (repair_tick is not None and repair_tick > tick) or
            (repair_tick and not repairer) or (repairer and not repair_tick)):
        raise ValueError("Invalid historical repair sample")
    tracked_hut_state = any(value is not None for value in
                            (condition, repair_tick, repairer, occupied, capacity))
    if tracked_hut_state and (kind != "Shelter" or stage != "complete"):
        raise ValueError("Shelter-only state is attached to a non-completed shelter")
    if ((occupied is None) != (capacity is None) or
            (capacity is not None and occupied > capacity)):
        raise ValueError("Invalid historical building occupancy")

    role_values = (manager_since, manager_last_near,
                   manager_assignments, manager_vacancies)
    if any(value is None for value in role_values) and not all(
            value is None for value in role_values):
        raise ValueError("Incomplete building responsibility sample")
    if manager is None:
        if (manager_since not in (None, 0) or manager_last_near not in (None, 0) or
                manager_assignments is not None and manager_vacancies is not None and
                manager_assignments != manager_vacancies):
            raise ValueError("Manager counters lack an assigned manager")
    elif (kind not in ("Shelter", "Prepared field", "Food store", "Livestock enclosure") or stage != "complete" or not finished or
          not manager_since or not manager_last_near or not manager_assignments or
          manager_vacancies > manager_assignments or
          manager_assignments - manager_vacancies != 1 or
          manager_since < finished or manager_since > manager_last_near or
          manager_last_near > tick):
        raise ValueError("Invalid building responsibility history")

    return {
        "building_id": f"{world_id}:building:{local}",
        "building_kind": kind, "site_slot": slot, "tile": tile, "x": x, "y": y,
        "started_tick": str(started),
        "finished_tick": str(finished) if finished else None,
        "last_work_tick": str(last_work), "stage": stage,
        "work": {"completed": work, "required": required},
        "active_builder_id": str(active_builder) if active_builder else None,
        "condition_percent": condition,
        "last_repair_tick": str(repair_tick) if repair_tick is not None else None,
        "last_repairer_id": str(repairer) if repairer else None,
        "manager_id": str(manager) if manager else None,
        "manager_since_tick": str(manager_since) if manager_since else None,
        "manager_last_near_tick": str(manager_last_near) if manager_last_near else None,
        "manager_assignments": manager_assignments,
        "manager_vacancies": manager_vacancies,
        "occupied_beds": occupied, "bed_capacity": capacity,
        "contributor_ids": [],
    }


def validate_building_sample_actors(sample, people, tick):
    """Require active builders and assigned managers to be alive at this boundary."""
    for field in ("active_builder_id", "manager_id"):
        actor_id = sample[field]
        if actor_id is None:
            continue
        person = people.get(actor_id)
        if person is None:
            raise ValueError(f"Building sample references unknown Pixel: {field}")
        if person["birth_tick"] > tick:
            raise ValueError(f"Building sample references Pixel before birth: {field}")
        death_tick = person["death_tick"]
        if death_tick is not None and death_tick <= tick:
            raise ValueError(f"Building sample references deceased Pixel: {field}")
