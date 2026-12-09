"""Independent institutional collapse replay over actual council changes.

The prior council audit owns succession and paid work. Here the seeded
calendar independently requires absence of authority throughout the
affected interval, including an event with no reported council changes.
"""
from heapq import merge
from itertools import groupby
import logging
from observatory_evidence import rows, uint

LOG = logging.getLogger(__name__)


def blocked(windows, tick, tile, width):
    for first, last, center, level in windows:
        if first <= tick < last and (level == 10 or
                abs(tile % width-center % width)+abs(tile//width-center//width) <= 2*level):
            return True
    return False


def validate_frame(windows, tick, stores, councils, width):
    for chair, store in councils.values():
        if not chair:
            continue
        if store not in stores:
            raise ValueError("Collapse audit lacks actual completed store")
        if blocked(windows, tick, stores[store], width):
            raise ValueError("Active council inside civilization collapse footprint")


def validate_trade(windows, tick, stores, source, destination, width):
    for store in (source, destination):
        if store not in stores:
            raise ValueError("Collapse trade lacks completed store")
        if blocked(windows, tick, stores[store], width):
            raise ValueError("Trade during civilization collapse")


def segment(folder, prefix, start, end, seed, width, height, ticks, stores, councils):
    try:
        from audit_spectrum_prefix import proposal, bounded
        windows = []
        for year in range(max(1, start//ticks), (end-1)//ticks+2):
            p = proposal(seed, year, ticks, "8")
            if p["family"] == 10 and p["severity"] and p["tick"] <= end and p["tick"]+ticks > start:
                center = bounded(seed, 0x53504543494d5043, year, width*height)
                windows.append((p["tick"], p["tick"]+ticks, center, p["severity"]))

        def building_events():
            for row in rows(folder / f"{prefix}.buildings.csv",
                            ("tick", "event_kind", "building_kind", "building_local_id", "tile")):
                if row["event_kind"] == "completed" and row["building_kind"] == "Food store":
                    yield uint(row["tick"], "store tick"), 0, row

        def council_events():
            for row in rows(folder / f"{prefix}.food-council.csv",
                            ("tick", "event", "council_slot", "chair_id", "store_id",
                             "last_work_tick", "last_work_store_id")):
                yield uint(row["tick"], "council tick"), 1, row

        def trade_events():
            # No extra pass on ordinary years. Existing farm work receipts
            # are authoritative; no hypothetical trade is counted.
            if windows:
                for row in rows(folder / f"{prefix}.farm-work.csv",
                                ("tick", "barter_units", "trade_source_polity", "trade_destination_polity")):
                    if uint(row["barter_units"], "barter units") and uint(row["trade_source_polity"], "source"):
                        yield uint(row["tick"], "trade tick"), 2, row

        checkpoints = {start, end}
        for first, last, _, _ in windows:
            checkpoints.update(t for t in (first, last) if start <= t <= end)
        markers = ((t, 3, None) for t in sorted(checkpoints))
        checks = 0
        for tick, group in groupby(merge(building_events(), council_events(), trade_events(), markers,
                              key=lambda item: (item[0], item[1])), key=lambda item: item[0]):
            if not start <= tick <= end:
                raise ValueError("Collapse audit outside segment")
            for _, kind, row in group:
                if kind == 0:
                    store = uint(row["building_local_id"], "store identity")
                    tile = uint(row["tile"], "store tile", width*height-1)
                    if not store or store in stores:
                        raise ValueError("Duplicate store completion")
                    stores[store] = tile
                elif kind == 1:
                    slot = uint(row["council_slot"], "council slot", 3)
                    councils[slot] = (uint(row["chair_id"], "chair"),
                                      uint(row["store_id"], "store"))
                    if windows and uint(row["last_work_tick"], "coordinated tick") == tick and tick:
                        store = uint(row["last_work_store_id"], "coordinated store")
                        if store not in stores or blocked(windows, tick, stores[store], width):
                            raise ValueError("Coordinated work during civilization collapse")
                elif kind == 2:
                    validate_trade(windows, tick, stores, uint(row["trade_source_polity"], "source"),
                                   uint(row["trade_destination_polity"], "destination"), width)
            if set(councils) != set(range(4)):
                raise ValueError("Incomplete council registry in collapse audit")
            validate_frame(windows, tick, stores, councils, width)
            if any(first <= tick < last for first, last, _, _ in windows):
                checks += 1
        return checks
    except (OSError, KeyError, TypeError, ValueError):
        LOG.exception("Civilization collapse replay failed")
        raise
