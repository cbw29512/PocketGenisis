"""Bounded chronological view of existing committed Pixel event evidence.

Source records remain authoritative. Different receipts for one shared event
are evidence facets, not extra life events or inferred causal credit.
"""
import heapq

from audit_food_barter import AUTHORITY, FIELDS, exchange
from audit_material_tools import FIELDS as TOOL_FIELDS, tool_transaction
from audit_polity_membership import MEMBERSHIP, membership_frames
from observatory_evidence import rows, uint, pixel_id
from observatory_teaching import teaching_stream
from observatory_parenthood import family_stream
from observatory_disease_history import disease_stream

# Each entry uses the actual writer's attribution fields. No periodic
# samples, unsuccessful research dice or routine work counters are added.
SOURCES = {
    "pixels": ("pixel_id", "parent1", "parent2"),
    "guardianship": ("child_id", "previous_guardian_id", "guardian_id"),
    "conception-rolls": ("initiator_id", "partner_id"),
    "events": ("pixel_id",),
    "research-rolls": ("teacher_id",),
    "residence": ("pixel_id",),
    "polity-membership": ("pixel_id",),
    "farm-work": ("actor_id", "barter_partner_id", "trade_source_chair", "trade_destination_chair"),
    "career-positions": ("pixel_id",),
    "career-support": ("pixel_id", "storekeeper_id"),
    "buildings": ("builder_id", "repairer_id"),
    "prospecting": ("actor_id",),
    "material-handoffs": ("actor_id", "recipient_id"),
    "material-tools": ("actor_id",),
    "clothing-work": ("actor_id", "recipient_id"),
    "equipment-production": ("actor_id",),
    "military-service-events": ("pixel_id",),
    "war-participants": ("pixel_id",),
    "disease": ("pixel_id",),
    "personality-events": ("pixel_id", "child_id"),
    "recovery": ("pixel_id", "provider_id"),
    "wildlife-encounters": ("pixel_id",),
    "work-accidents": ("actor_id",),
    "conflicts": ("actor_id", "other_id"),
    "disaster": ("pixel_id",),
}


def significant(source, row, target):
    if source == "pixels":
        kind = row["event"]
        return (kind in ("birth", "creation", "death") if row["pixel_id"] == target
                else kind in ("birth", "creation") or
                kind == "death" and row["birth_tick"] == row["tick"])
    if source == "prospecting":
        operation=uint(row.get("operation","0"),"mineral operation",11)
        if operation==0:return uint(row["after"], "survey completion", 3) == 3
        if operation not in (3,4,5,6,7,8,9,10,11):raise ValueError("Unknown mineral work")
        return operation in (4,10)
    if source == "guardianship":
        child, previous, guardian = (int(pixel_id(row[key])) for key in SOURCES[source])
        if child < 3 or guardian == 0 or len({child, previous, guardian}) != 3 or row["care"] not in ("food", "water"):
            raise ValueError("Invalid guardianship evidence")
        return True
    if source == "conception-rolls":
        return uint(row["success"], "conception success", 1) == 1
    if source == "research-rolls":
        # EventKind::taught (5) is emitted only after knowledge transfers.
        # The learner already has the general event receipt. Legacy rows
        # without an explicit event kind cannot establish a teaching event.
        kind = row.get("event_kind")
        return kind is not None and uint(kind, "research event kind", 7) == 5
    if source == "residence":
        tick = uint(row["tick"], "residence tick")
        since = uint(row["since_tick"], "residence start")
        uint(row["site_slot"], "residence site slot")
        event = row["event"]
        if (not 1 <= since <= tick or event not in ("admitted", "absence", "unusable", "death")
                or (event == "admitted" and since != tick)):
            raise ValueError("Invalid residence evidence")
        return event != "death"  # The death receipt is already authoritative.
    if source == "career-support":
        # Record the individual's retirement or return to work and the
        # actual supporting storekeeper, not periodic reserve-window changes.
        return row["event"] in ("retired", "retired-independent", "reentry")
    if source == "recovery":
        # The episode retains provider identity after treatment. Only
        # treatment itself is a new event for the provider.
        kind = uint(row["kind"], "recovery event kind", 4)
        return row["pixel_id"] == target or kind == 4
    if source == "equipment-production":
        # This writer emits only committed manufactured assets.
        return uint(row["asset_id"], "manufactured asset", (1 << 64) - 1) > 0
    if source == "clothing-work":
        # First completed garment for each role, not every routine work action.
        return ((row["actor_id"] == target and
                 uint(row["personal_made"], "garments made", (1 << 64) - 1) == 1) or
                (row["recipient_id"] == target and
                 uint(row["recipient_received"], "garments received", (1 << 64) - 1) == 1))
    if source == "material-tools":
        # Craft and repair change the local stock; daily use is not a milestone.
        return tool_transaction(row)[3] in ("craft", "repair")
    if source == "material-handoffs":
        # Only completed deliveries, not intermediate transport hops.
        return uint(row["destination"], "delivery destination") == uint(row["goal"], "delivery goal")
    if source == "buildings":
        # Project milestones, not routine progress or recurring repairs.
        return row["event_kind"] in ("started", "resumed", "completed", "abandoned")
    if source == "disease":
        # Actual onset, recovery and fatal episodes, not candidate rolls
        # or repetitive damage pulses. Full detail remains in disease query.
        return row["event"] in ("introduction", "transmission", "recovery", "fatal")
    if source == "conflicts":
        # Include actual peaceful movement and negotiated resource transfers
        # from the unified writer, not unsuccessful proposals or dice rolls.
        # Older conflict receipts have no peaceful-movement fields.
        return (uint(row["damage"], "damage") > 0 or
                uint(row.get("peace_kind", "0"), "peace kind", 2) != 0)
    if source in ("wildlife-encounters", "work-accidents"):
        return uint(row["damage"], "damage") > 0
    if source == "disaster":
        return uint(row["protected"], "protected", 1) == 0
    return True


def committed_barter(row):
    """Recognize the existing trade transaction, not ordinary paid farm work."""
    if not any(field in row for field in (*FIELDS, *AUTHORITY)):
        return False  # Legacy farm writer.
    if not all(field in row for field in FIELDS):
        raise ValueError("Incomplete barter receipt")
    if any(field in row for field in AUTHORITY) and not all(field in row for field in AUTHORITY):
        raise ValueError("Incomplete bilateral trade authority")
    fields = ("food", "water", "stage")
    deltas = (0, 0, 0)
    if uint(row["barter_units"], "barter units"):
        required = ("task", "community_id", "tile", *(k + suffix for k in fields
                                                     for suffix in ("_before", "_after")))
        if not all(key in row for key in required):
            raise ValueError("Missing barter transaction evidence")
        deltas = tuple(uint(row[k+"_after"], k) - uint(row[k+"_before"], k) for k in fields)
    return bool(exchange(row, *deltas))


def stream(path, source, start, end, target, lower, upper, unified=False):
    links = SOURCES[source]
    extra = {
        "pixels": ("event", "birth_tick"),
        "guardianship": ("care",),
        "prospecting": ("before", "after", "tile", "kind"),
        "conception-rolls": ("success",),
        "disease": ("event",),
        "buildings": ("event_kind",),
        "career-support": ("event",),
        "residence": ("event", "since_tick", "site_slot"),
        "recovery": ("kind",),
        "material-handoffs": ("destination", "goal"),
        "material-tools": tuple(k for k in TOOL_FIELDS if k not in ("tick", "actor_id")),
        "clothing-work": ("personal_made", "recipient_received"),
        "equipment-production": ("asset_id",),
        "wildlife-encounters": ("damage",),
        "work-accidents": ("damage",),
        "conflicts": ("damage",),
        "disaster": ("protected",),
    }.get(source, ())
    # Ordinal is the immutable source-row position, not a new causal event ID.
    required = ("actor_id",) if source == "farm-work" else links
    if source == "events" and unified:
        extra += ("event_kind", "technology")
    last_trade = None
    for ordinal, row in enumerate(rows(path, ("tick", *required, *extra)), 1):
        tick = uint(row["tick"], "tick")
        if not start <= tick <= end:
            raise ValueError(f"Timeline evidence outside segment: {source}")
        if source == "farm-work":
            if not committed_barter(row):
                continue
            # The economy replay and authoritative owner allow at most one
            # committed exchange per world tick, never at restart origin.
            # Check before filtering by Pixel or requested page.
            if tick <= start or tick == last_trade:
                raise ValueError("Duplicate or replayed barter event")
            last_trade = tick
        # Unified teaching uses the paired owner receipt, not a second announcement.
        if unified and source == "events" and uint(row["event_kind"], "research event kind", 7) == 5:
            continue
        if not lower <= tick <= upper:
            continue
        matched = [link for link in links if row.get(link) and pixel_id(row[link]) == target]
        if source == "recovery" and row["kind"] != "4":
            matched = [link for link in matched if link != "provider_id"]
        if not matched or not significant(source, row, target):
            continue
        if source == "pixels" and row["pixel_id"] == target:
            matched = ["pixel_id"]
        event = {
            "source_table": source, "source_row": ordinal,
            "segment_start_tick": start, "matched_as": matched, "row": row,
            "receipt_ref": f"{source}:{start}:row:{ordinal}",
        }
        if source == "farm-work":
            # One actual barter owner event, independent of participant,
            # page offset, checkpoint horizon or segment-row locator.
            # Scope is the containing world's identity, not a global ID.
            event["event_ref"] = f"food-barter:{tick}"
        yield tick, source, ordinal, event


def polity_stream(folder, prefix, start, end, target, lower, upper, life, carry):
    """Report actual affiliation changes only between consecutive frames."""
    source = "polity-membership"
    ident = int(target)
    born = int(life["identity"]["birth_tick"])
    died = life["death_tick"]
    value = carry[0] if carry else None
    for ordinal, (tick, kind, frame) in enumerate(
            membership_frames(folder, prefix, start, end, ident), 1):
        next_value = frame.get(ident)
        if ordinal == 1:
            if carry and value != next_value:
                raise ValueError("Polity history restart discontinuity")
        elif kind == "boundary" and value != next_value:
            raise ValueError("Unrecorded polity membership change")
        elif (kind == "change" and value != next_value and born <= tick
              and (died is None or tick < died) and lower <= tick <= upper):
            row = {"tick": str(tick), "event": "affiliation-change", "pixel_id": target}
            for phase, membership in (("before", value), ("after", next_value)):
                row.update({f"{field}_{phase}": str(v) for field, v in
                            zip(MEMBERSHIP, membership or (0, 0, 0))})
            yield tick, source, ordinal, {
                "source_table": source, "source_frame": ordinal,
                "segment_start_tick": start, "matched_as": ["pixel_id"], "row": row,
                "receipt_ref": f"{source}:{start}:frame:{ordinal}",
            }
        value = next_value
    carry[:] = [value]


def timeline_page(segments, prefix, target, start_tick, end_tick, offset, limit, life, unified=False, parenthood=False,
                  disease_version=None, accepted_seed=None):
    """Merge sorted streams per segment; memory O(number of sources + page)."""
    coverage = {source: 0 for source in SOURCES}
    total, records = 0, []
    present_segments = 0
    polity_carry = []
    disease_state = dict(active={}, fatal=False)
    if disease_version not in (None, "1", "2", "3"):
        raise ValueError("Unsupported disease episode policy")
    for start, end, folder in segments:
        streams = []
        for source in SOURCES:
            path = folder / f"{prefix}.{source}.csv"
            if not path.exists():
                if source == "polity-membership":
                    polity_carry.clear()
                continue
            coverage[source] += 1
            if parenthood and source == "pixels":
                streams.append(family_stream(folder, prefix, start, end, target, start_tick, end_tick))
            elif parenthood and source == "personality-events":
                continue  # Included and joined by the family stream.
            elif source == "polity-membership":
                streams.append(polity_stream(folder, prefix, start, end, target,
                                            start_tick, end_tick, life, polity_carry))
            elif source == "disease" and disease_version in ("2", "3"):
                streams.append(disease_stream(path, start, end, target, start_tick, end_tick,
                    life, disease_state, accepted_seed, disease_version))
            elif source == "research-rolls" and unified:
                streams.append(teaching_stream(folder, prefix, start, end, target, start_tick, end_tick))
            else:
                streams.append(stream(path, source, start, end, target, start_tick, end_tick, unified))
        if streams:
            present_segments += 1
        # Ties use source name and row position for stable pagination, not
        # a claim about within-tick causality. Segment order is preserved.
        for _, _, _, record in heapq.merge(*streams, key=lambda item: item[:3]):
            if offset <= total < offset + limit:
                records.append(record)
            total += 1
    counts = {source: {"segments_present": count,
                       "segments_missing": len(segments)-count}
              for source, count in coverage.items()}
    return dict(table="timeline", segments_present=present_segments,
                segments_missing=len(segments)-present_segments,
                matched_rows=total, records=records,
                next_offset=offset+limit if offset+limit < total else None,
                coverage="recorded" if all(n == len(segments) for n in coverage.values()) else "partial",
                source_coverage=counts,
                timeline_scope="selected_significant_source_receipts_not_unique_event_count",
                same_tick_order="segment_then_source_then_row_not_causal")
