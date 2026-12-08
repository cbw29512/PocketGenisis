"""Reconcile local council transitions with actual paid farm receipts.

Only the committed prefix is admitted. This checks chronology and real work,
not the completeness of unobserved opportunities or political sovereignty.
"""
from observatory_evidence import rows, uint

FIELDS = ("chair_id", "since", "formed", "ended", "coordinated",
          "last_work_tick", "last_worker_id", "last_work_chair_id",
          "field_index", "task_id", "site_slot")
LAST = FIELDS[5:]
MAX_U64 = (1 << 64) - 1
TASKS = {3: "harvest", 4: "distribute"}


def boundary(folder, prefix, start, end, previous):
    work = iter(rows(folder / f"{prefix}.farm-work.csv",
                     ("tick", "actor_id", "site_slot", "task", "role_id")))
    receipt = next(work, None)
    first = True
    last_tick = start
    last_kind = None
    for row in rows(folder / f"{prefix}.food-council.csv", ("tick", "event", *FIELDS)):
        tick = uint(row["tick"], "council tick", MAX_U64)
        state = {key: uint(row[key], key, MAX_U64) for key in FIELDS}
        chair, old = state["chair_id"], previous["chair_id"]
        kind = row["event"]
        if (not start <= tick <= end or state["ended"] > state["formed"] or
                state["formed"]-state["ended"] != bool(chair) or
                chair in (1, 2) or bool(chair) != bool(state["since"]) or
                state["since"] > tick or state["last_work_tick"] > tick):
            raise ValueError("Invalid council state")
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
            changed = chair != old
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
            elif delta != 0 or any(state[k] != previous[k] for k in LAST) or not changed:
                raise ValueError("Invalid council work counter")
        else:
            raise ValueError("Unknown council evidence kind")
        if not state["coordinated"] and any(state[k] for k in LAST):
            raise ValueError("Unearned council work receipt")
        previous, last_tick, last_kind = state, tick, kind
    if first or last_tick != end or last_kind != "boundary":
        raise ValueError("Missing final council boundary")
    return previous
