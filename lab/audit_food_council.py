"""Reconcile local council transitions with actual paid farm receipts.

Only the committed prefix is admitted. This checks chronology and real work,
not the completeness of unobserved opportunities or political sovereignty.
"""
from observatory_evidence import rows, uint

FIELDS = ("chair_id", "since", "formed", "ended", "coordinated",
          "last_work_tick", "last_worker_id", "last_work_chair_id",
          "field_index", "task_id", "site_slot")
LAST = FIELDS[5:]
JURISDICTION_FIELDS = ("store_id", "field_mask", "last_work_store_id")
MAX_U64 = (1 << 64) - 1
TASKS = {3: "harvest", 4: "distribute"}


def boundary(folder, prefix, start, end, previous, version="1"):
    scoped = version == "2"
    fields = FIELDS + JURISDICTION_FIELDS if scoped else FIELDS
    last_fields = LAST + ("last_work_store_id",) if scoped else LAST
    work = iter(rows(folder / f"{prefix}.farm-work.csv",
                     ("tick", "actor_id", "site_slot", "task", "role_id")))
    receipt = next(work, None)
    first = True
    last_tick = start
    last_kind = None
    for row in rows(folder / f"{prefix}.food-council.csv", ("tick", "event", *fields)):
        tick = uint(row["tick"], "council tick", MAX_U64)
        state = {key: uint(row[key], key, MAX_U64) for key in fields}
        chair, old = state["chair_id"], previous["chair_id"]
        kind = row["event"]
        if (not start <= tick <= end or state["ended"] > state["formed"] or
                state["formed"]-state["ended"] != bool(chair) or
                chair in (1, 2) or bool(chair) != bool(state["since"]) or
                state["since"] > tick or state["last_work_tick"] > tick):
            raise ValueError("Invalid council state")
        if scoped and (bool(chair) != bool(state["store_id"]) or
                       bool(chair) != bool(state["field_mask"]) or
                       state["store_id"] > state["since"] or
                       state["field_mask"] >= (1 << 4) or
                       bool(state["coordinated"]) != bool(state["last_work_store_id"]) or
                       state["last_work_store_id"] > state["last_work_tick"]):
            raise ValueError("Invalid physical council jurisdiction")
        if first:
            if tick != start or kind != "boundary" or state != previous:
                raise ValueError("Missing council origin")
            first = False
        elif kind == "boundary":
            if state != previous or (tick == last_tick and last_kind == "boundary"):
                raise ValueError("Unrecorded council transition")
        elif kind == "change":
            if tick <= last_tick:
                raise ValueError("Duplicate council change")
            changed = chair != old or (scoped and state["store_id"] != previous["store_id"])
            membership_changed = scoped and state["field_mask"] != previous["field_mask"]
            if (state["formed"]-previous["formed"] != int(changed and bool(chair)) or
                    state["ended"]-previous["ended"] != int(changed and bool(old)) or
                    state["since"] != ((tick if chair else 0) if changed else previous["since"])):
                raise ValueError("Invalid council succession")
            delta = state["coordinated"]-previous["coordinated"]
            if delta == 1:
                actor = state["last_worker_id"]
                task = TASKS.get(state["task_id"])
                if (not old or actor < 3 or actor == old or
                        state["last_work_chair_id"] != old or
                        state["last_work_tick"] != tick or not task):
                    raise ValueError("Invalid coordinated work identity")
                if scoped and (state["last_work_store_id"] != previous["store_id"] or
                               state["field_index"] >= 4 or
                               not previous["field_mask"] & (1 << state["field_index"])):
                    raise ValueError("Council work outside recorded jurisdiction")
                while receipt is not None and int(receipt["tick"]) < tick:
                    receipt = next(work, None)
                matched = 0
                while receipt is not None and int(receipt["tick"]) == tick:
                    matched += int(int(receipt["actor_id"]) == actor and
                                   int(receipt["site_slot"]) == state["site_slot"] and
                                   receipt["task"] == task and
                                   int(receipt["role_id"]) == (4 if task == "harvest" else 5))
                    receipt = next(work, None)
                if matched != 1:
                    raise ValueError("Council work lacks unique paid receipt")
            elif delta != 0 or any(state[k] != previous[k] for k in last_fields) or not (changed or membership_changed):
                raise ValueError("Invalid council work counter")
        else:
            raise ValueError("Unknown council evidence kind")
        if not state["coordinated"] and any(state[k] for k in last_fields):
            raise ValueError("Unearned council work receipt")
        previous, last_tick, last_kind = state, tick, kind
    if first or last_tick != end or last_kind != "boundary":
        raise ValueError("Missing final council boundary")
    return previous
