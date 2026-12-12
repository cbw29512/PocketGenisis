"""Join actual birth outcomes and parenthood personality receipts by child identity."""
from itertools import groupby
from heapq import merge

from observatory_evidence import rows, uint, pixel_id
from personality_replay import TAG, TRAITS

PIXEL_FIELDS = ("tick", "event", "pixel_id", "parent1", "parent2", "birth_tick", "death_cause", "health")
PERSONALITY_FIELDS = ("tick", "pixel_id", "child_id", "event_id", "experience",
                      *(phase + trait for phase in ("before_", "after_") for trait in TRAITS))
U64 = (1 << 64)-1


def family_stream(folder, prefix, start, end, target, lower, upper):
    """Keep one delivery record per child; never infer a conception or a trait change."""
    def source(name, fields):
        for ordinal, row in enumerate(rows(folder / f"{prefix}.{name}.csv", fields), 1):
            tick = uint(row["tick"], "family tick")
            if not start <= tick <= end:
                raise ValueError("Family evidence outside segment")
            yield tick, name, ordinal, row

    def record(name, ordinal, row, matched):
        return {"source_table": name, "source_row": ordinal, "segment_start_tick": start,
                "matched_as": matched, "row": row, "receipt_ref": f"{name}:{start}:row:{ordinal}"}

    streams = (source("pixels", PIXEL_FIELDS), source("personality-events", PERSONALITY_FIELDS))
    for tick, batch in groupby(merge(*streams, key=lambda item: item[:3]), key=lambda item: item[0]):
        deliveries, facets, selected = {}, {}, []
        for _, name, ordinal, row in batch:
            if name == "pixels":
                ident = int(pixel_id(row["pixel_id"]))
                born = uint(row["birth_tick"], "birth tick")
                kind = row["event"]
                if kind == "birth" or kind == "death" and born == tick:
                    parents = tuple(int(pixel_id(row[k])) for k in ("parent1", "parent2"))
                    if (not start < tick <= end or born != tick or not 1 <= parents[0] < parents[1] < ident < TAG
                            or ident in deliveries or
                            (kind == "birth" and (uint(row["death_cause"], "cause") != 0 or
                                                  uint(row["health"], "health", 100) == 0)) or
                            (kind == "death" and (uint(row["death_cause"], "cause") != 4 or
                                                  uint(row["health"], "health", 100) != 0))):
                        raise ValueError("Invalid or duplicate delivery evidence")
                    deliveries[ident] = (ordinal, row, parents)
                    continue
                roles = [key for key in ("pixel_id", "parent1", "parent2") if pixel_id(row[key]) == target]
                if "pixel_id" in roles:
                    roles = ["pixel_id"] if kind in ("creation", "death") else []
                elif kind != "creation":
                    roles = []
            else:
                experience = uint(row["experience"], "experience")
                ident = uint(row["event_id"], "event ID", U64)
                child = uint(row["child_id"], "child ID", U64)
                actor = uint(row["pixel_id"], "parent ID", U64)
                if experience == 6:
                    if (not start < tick <= end or not 3 <= actor < child < TAG
                            or ident != (TAG | child) or (child, actor) in facets):
                        raise ValueError("Invalid or duplicate parenthood receipt")
                    facets[child, actor] = (ordinal, row)
                    continue
                if child:
                    raise ValueError("Non-parenthood receipt names a child")
                roles = ["pixel_id"] if str(actor) == target else []
            if roles and lower <= tick <= upper:
                selected.append((tick, name, ordinal, record(name, ordinal, row, roles)))

        for (child, actor), (ordinal, row) in facets.items():
            if child not in deliveries or deliveries[child][1]["event"] != "birth" or actor not in deliveries[child][2]:
                raise ValueError("Parenthood receipt has no matching live birth and parent")
        for child, (ordinal, row, parents) in deliveries.items():
            roles = [key for key in ("pixel_id", "parent1", "parent2") if pixel_id(row[key]) == target]
            if not roles or not lower <= tick <= upper:
                continue
            event = record("pixels", ordinal, row, roles)
            event["event_ref"] = f"delivery:{child}"
            event["evidence_refs"] = [event["receipt_ref"]]
            event["personality_effects"] = []
            for actor in parents:
                if (child, actor) in facets:
                    receipt_ordinal, receipt = facets[child, actor]
                    ref = f"personality-events:{start}:row:{receipt_ordinal}"
                    event["evidence_refs"].append(ref)
                    # Preserve actual before/after data, including unchanged outcomes.
                    event["personality_effects"].append({"receipt_ref": ref, "row": receipt})
            selected.append((tick, "pixels", ordinal, event))
        yield from sorted(selected, key=lambda item: item[:3])
