"""Reconcile local council transitions with actual paid farm receipts.

Only the committed prefix is admitted. This checks chronology and real work,
not the completeness of unobserved opportunities or political sovereignty.
"""
from itertools import groupby
from observatory_evidence import rows, uint

FIELDS = ("chair_id", "since", "formed", "ended", "coordinated",
          "last_work_tick", "last_worker_id", "last_work_chair_id",
          "field_index", "task_id", "site_slot")
LAST = FIELDS[5:]
JURISDICTION_FIELDS = ("store_id", "field_mask", "last_work_store_id")
MANDATE_FIELDS = ("mandate_since", "mandate_last_decision")
MAX_U64 = (1 << 64) - 1
TASKS = {3: "harvest", 4: "distribute"}


COUNCIL_COUNT = 4  # Existing unified physical store catalog.


def initial(version, mandate=False):
    state = dict.fromkeys(FIELDS + (JURISDICTION_FIELDS if version in ("2", "3") else ()) +
                          (MANDATE_FIELDS if mandate else ()), 0)
    return {i: dict(state) for i in range(COUNCIL_COUNT)} if version == "3" else state


def _local_boundary(folder, prefix, start, end, previous, version, slot=None, mandate=False):
    scoped = version in ("2", "3")
    fields = (FIELDS + JURISDICTION_FIELDS if scoped else FIELDS) + (MANDATE_FIELDS if mandate else ())
    last_fields = LAST + ("last_work_store_id",) if scoped else LAST
    work = iter(rows(folder / f"{prefix}.farm-work.csv",
                     ("tick", "actor_id", "site_slot", "task", "role_id")))
    receipt = next(work, None)
    first = True
    last_tick = start
    last_kind = None
    columns = ("tick", "event", *fields) + (("council_slot",) if slot is not None else ())
    for row in rows(folder / f"{prefix}.food-council.csv", columns):
        if slot is not None and uint(row["council_slot"], "council slot", COUNCIL_COUNT-1) != slot:
            continue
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
        if mandate:
            granted, decision = (state[k] for k in MANDATE_FIELDS)
            if (decision > tick or decision and not state["formed"] or
                    granted and (not chair or granted < state["since"] or granted != decision)):
                raise ValueError("Invalid military mandate state")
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
            mandate_changed = False
            if mandate:
                old_grant, old_decision = (previous[k] for k in MANDATE_FIELDS)
                mandate_changed = (granted, decision) != (old_grant, old_decision)
                if decision != old_decision:
                    if (decision != tick or decision <= old_decision or not chair or
                            granted not in (0, tick) or
                            (not granted and (not old_grant or changed)) or
                            (granted and old_grant and not changed)):
                        raise ValueError("Invalid military mandate decision")
                elif granted != (0 if changed else old_grant):
                    raise ValueError("Military mandate crossed office term")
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
            elif delta != 0 or any(state[k] != previous[k] for k in last_fields) or not (changed or membership_changed or mandate_changed):
                raise ValueError("Invalid council work counter")
        else:
            raise ValueError("Unknown council evidence kind")
        if not state["coordinated"] and any(state[k] for k in last_fields):
            raise ValueError("Unearned council work receipt")
        previous, last_tick, last_kind = state, tick, kind
    if first or last_tick != end or last_kind != "boundary":
        raise ValueError("Missing final council boundary")
    return previous



def boundary(folder, prefix, start, end, previous, version="1", mandate=False):
    """Replay every local council and independently reject overlapping claims.

    Four bounded passes over work evidence allow separate councils to
    coordinate on the same tick without consuming one another's receipts.
    """
    if mandate and version != "3":
        raise ValueError("Military mandate requires local council registry")
    if version != "3":
        return _local_boundary(folder, prefix, start, end, previous, version)
    if set(previous) != set(range(COUNCIL_COUNT)):
        raise ValueError("Incomplete council origin slots")
    result = {i: _local_boundary(folder, prefix, start, end, previous[i], version, i, mandate)
              for i in range(COUNCIL_COUNT)}
    state = {i: dict(previous[i]) for i in previous}
    fields = FIELDS + JURISDICTION_FIELDS + (MANDATE_FIELDS if mandate else ())
    columns = ("tick", "event", *fields, "council_slot")
    last = start
    for tick, group in groupby(rows(folder / f"{prefix}.food-council.csv", columns),
                               key=lambda r: uint(r["tick"], "council tick", MAX_U64)):
        if not start <= tick <= end or tick < last:
            raise ValueError("Nonchronological council registry")
        seen = set()
        for row in group:
            slot = uint(row["council_slot"], "council slot", COUNCIL_COUNT-1)
            key = slot, row["event"]
            if key in seen:
                raise ValueError("Duplicate council slot event")
            seen.add(key)
            state[slot] = {k: uint(row[k], k, MAX_U64) for k in fields}
        # Membership transfers at the same tick are atomic across slots.
        mask, chairs, stores = 0, set(), set()
        for local in state.values():
            # Keep the selected CSV columns separate from the integer bitmask.
            chair, store, field_mask = (local[k] for k in ("chair_id", "store_id", "field_mask"))
            if field_mask & mask or (chair and chair in chairs) or (store and store in stores):
                raise ValueError("Overlapping council jurisdiction")
            mask |= field_mask
            if chair:
                chairs.add(chair)
                stores.add(store)
        last = tick
    if last != end or state != result:
        raise ValueError("Council registry boundary disagreement")
    return result
