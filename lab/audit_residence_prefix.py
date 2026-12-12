"""Replay actual bed claims and releases against independent building snapshots."""
from collections import Counter
from heapq import merge
from itertools import groupby
from observatory_evidence import rows, uint

U64 = (1 << 64)-1
# Unified residence evidence v1: base shelter slot 1 plus the eight
# extra hut slots following the six base construction kinds.
HUT_SLOTS = frozenset((1, *range(6, 14)))
RECEIPT = ("tick", "pixel_id", "site_slot", "since_tick", "event")
LIFECYCLE = ("tick", "event", "pixel_id", "birth_tick")
BUILDINGS = ("tick", "site_slot", "building_kind", "stage", "condition_percent",
             "occupied_beds", "bed_capacity", "polity_bed_1", "polity_bed_2")
COUNTS = ("tick", "site_count")


class ResidenceAudit:
    def __init__(self):
        self.live = {1, 2}
        self.claims = {}
        self.occupied = Counter()
        self.totals = Counter()
        self.through = 0

    def segment(self, folder, prefix, start, end):
        if start != self.through or end <= start:
            raise ValueError("Discontinuous residence prefix")

        def stream(name, fields, order):
            for row in rows(folder / f"{prefix}.{name}.csv", fields):
                yield uint(row["tick"], "residence audit tick"), order, row

        sources = (stream("pixels", LIFECYCLE, 0), stream("residence", RECEIPT, 1),
                   stream("building-samples", BUILDINGS, 2), stream("building-counts", COUNTS, 3))
        boundaries = set()
        for tick, group in groupby(merge(*sources, key=lambda r: r[:2]), key=lambda r: r[0]):
            if not start <= tick <= end:
                raise ValueError("Residence evidence outside segment")
            deaths, samples, sites, actual = set(), set(), set(), {}
            count = None
            for _, source, row in group:
                if source == 0:
                    ident = uint(row["pixel_id"], "Pixel", U64)
                    born = uint(row["birth_tick"], "birth")
                    event = row["event"]
                    if not ident or born > tick:
                        raise ValueError("Invalid residence lifecycle")
                    if event in ("birth", "creation"):
                        if ident <= 2 or ident in self.live or born != tick:
                            raise ValueError("Invalid residence origin")
                        self.live.add(ident)
                    elif event == "death":
                        if ident <= 2 or ident in deaths or (ident not in self.live and born != tick):
                            raise ValueError("Invalid residence death")
                        self.live.discard(ident)
                        deaths.add(ident)
                    elif event == "sample":
                        if ident not in self.live or ident in samples:
                            raise ValueError("Invalid residence census")
                        samples.add(ident)
                    else:
                        raise ValueError("Unknown residence lifecycle")
                elif source == 1:
                    ident, slot, since = (uint(row[k], k, U64) for k in RECEIPT[1:4])
                    event = row["event"]
                    if not start < tick or not 1 <= since <= tick or not ident or slot not in HUT_SLOTS:
                        raise ValueError("Invalid residence receipt chronology or site")
                    if event == "admitted":
                        if (ident not in self.live or ident in self.claims or since != tick
                                or self.occupied[slot] >= 2):
                            raise ValueError("Invalid or duplicate bed claim")
                        self.claims[ident] = (slot, since)
                        self.occupied[slot] += 1
                    elif event in ("absence", "unusable", "death"):
                        if (self.claims.get(ident) != (slot, since)
                                or (ident in deaths) != (event == "death")
                                or (event != "death" and ident not in self.live)):
                            raise ValueError("Invalid bed release or death attribution")
                        del self.claims[ident]
                        self.occupied[slot] -= 1
                    else:
                        raise ValueError("Unknown residence receipt")
                    self.totals[event] += 1
                elif source == 2:
                    slot = uint(row["site_slot"], "site slot")
                    if slot in sites:
                        raise ValueError("Duplicate physical site snapshot")
                    sites.add(slot)
                    ids = [uint(row[k], k, U64) for k in ("polity_bed_1", "polity_bed_2")]
                    hut = row["building_kind"] == "Shelter"
                    occupied = uint(row["occupied_beds"], "occupied beds", 2) if row["occupied_beds"] else 0
                    if (hut != (slot in HUT_SLOTS) or occupied != sum(bool(i) for i in ids)
                            or (occupied and (not hut or row["stage"] != "complete"
                                or uint(row["bed_capacity"], "bed capacity") != 2
                                or not uint(row["condition_percent"], "condition", 100)))):
                        raise ValueError("Invalid physical residence snapshot")
                    for ident in ids:
                        if ident:
                            if ident in actual or ident not in self.live:
                                raise ValueError("Duplicate or dead physical resident")
                            actual[ident] = slot
                else:
                    if count is not None:
                        raise ValueError("Duplicate building census boundary")
                    count = uint(row["site_count"], "site count")
            if any(ident in self.claims for ident in deaths):
                raise ValueError("Missing death release for occupied bed")
            if samples or count is not None or sites:
                if samples != self.live or count != len(sites):
                    raise ValueError("Incomplete residence census snapshot")
                if actual != {ident: value[0] for ident, value in self.claims.items()}:
                    raise ValueError("Residence receipts disagree with physical beds")
                boundaries.add(tick)
        if not {start, end} <= boundaries:
            raise ValueError("Missing residence snapshot boundary")
        self.through = end

    def report(self):
        return {"scope": "physical_bed_claim_and_release_replay",
                "occupied": len(self.claims), "transitions": dict(self.totals)}
