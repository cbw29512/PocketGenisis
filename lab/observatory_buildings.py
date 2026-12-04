"""Reconcile final building samples against their append-only event history."""
from bisect import bisect_right
from observatory_evidence import rows, uint
from observatory_building_events import COUNT_FIELDS, MAX_U64, SAMPLE_FIELDS, read_building_events
from observatory_building_samples import validate_building_sample, validate_building_sample_actors

def building_history(event_path, sample_path, count_path, world_id, final_tick, people=None):
    state, events = read_building_events(event_path, world_id, final_tick)
    final_rows, sample_counts = {}, {}
    started_ticks = sorted(item["started"] for item in state.values())
    event_history = {}
    for event in events:
        event_history.setdefault(event["building_id"], []).append(event)
    seen_tick, seen_ids = None, set()
    previous_samples = {}
    for row in rows(sample_path, SAMPLE_FIELDS):
        tick = uint(row["tick"], "building sample tick", MAX_U64)
        if tick > final_tick:
            raise ValueError("Future building sample")
        # All snapshots must identify the same permanent sites as the event log.
        # Reset the bounded identity set only at a new chronological boundary.
        if tick != seen_tick:
            seen_tick, seen_ids = tick, set()
        local = uint(row["building_local_id"], "building local id", MAX_U64)
        key = str(local)
        history = state.get(key)
        prior_events = [event for event in event_history.get(
            f"{world_id}:building:{local}", []) if int(event["tick"]) <= tick]
        previous = previous_samples.get(key)
        sample = validate_building_sample(
            row, history, prior_events, world_id, tick, previous)
        previous_samples[key] = {
            "work": sample["work"]["completed"],
            "last_work_tick": int(sample["last_work_tick"]),
        }
        if people is not None:
            validate_building_sample_actors(sample, people, tick)
        if key in seen_ids:
            raise ValueError("Duplicate building identity at snapshot boundary")
        seen_ids.add(key)
        sample_counts[tick] = sample_counts.get(tick, 0) + 1
        if tick == final_tick:
            if key in final_rows:
                raise ValueError("Duplicate final building identity")
            final_rows[key] = sample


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
        sample["contributor_ids"] = sorted(state[key]["contributors"], key=int)
    return sorted(final_rows.values(), key=lambda b: int(b["started_tick"])), events