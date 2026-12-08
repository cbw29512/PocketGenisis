"""Replay actual spatial waste changes and match contaminated drink draws."""
from itertools import groupby
from heapq import merge
import logging

from observatory_evidence import rows, uint

LOG = logging.getLogger(__name__)
U64 = (1 << 64)-1
FIELDS = ("sequence", "event", "tile", "burden_before", "burden_after",
          "actor_id", "water_before", "water_after")
TOTALS = ("manure_lost", "pollution_recovered", "pollution_burden", "polluted_tiles")
DRAW_FIELDS = ("roll_kind", "pixel_id", "water_tile", "organic_burden",
               "water_before", "water_after")


class PollutionReplay:
    """Map-sized state, independent of lifetime population and event counts."""
    def __init__(self, tile_count, version="1"):
        self.tile_count = tile_count
        self.version = version
        self.carried = {}
        self.gathered = self.consumed = 0
        self.burden = {}
        self.deposited = self.recovered = self.drinks = self.draws = 0
        self.last = 0

    def segment(self, folder, prefix, start, end):
        try:
            self._segment(folder, prefix, start, end)
        except (OSError, KeyError, TypeError, ValueError):
            LOG.exception("Spatial pollution replay rejected at segment %s:%s", start, end)
            raise

    def _segment(self, folder, prefix, start, end):
        if start != self.last or end <= start:
            raise ValueError("Discontinuous pollution prefix")

        def stream(name, columns, order):
            prior = start
            for row in rows(folder / f"{prefix}.{name}.csv", ("tick", *columns)):
                tick = uint(row["tick"], "pollution tick", U64)
                if tick < prior or tick > end or (order in (0, 1) and tick == start):
                    raise ValueError("Invalid pollution chronology")
                prior = tick
                if order == 1 and row["roll_kind"] != "pollution_exposure":
                    continue
                if order == 3 and row["event"] not in ("sample", "death"):
                    continue
                yield tick, order, row

        boundary = []
        provenance = self.version == "2"
        totals = TOTALS + (("portable_gathered_water", "portable_consumed_water",
                           "portable_water") if provenance else ())
        sources = [stream("pollution", FIELDS + (("provider_id",) if provenance else ()), 0),
                   stream("disease-rolls", DRAW_FIELDS, 1),
                   stream("services", totals, 2)]
        # Death removes a carried portion from the active custody map. The
        # archived Pixel retains it; compare its actual final fields first.
        if provenance:
            sources.append(stream("pixels", ("event", "pixel_id", "carried_water",
                "carried_water_source_plus_one", "carried_water_source_burden"), 3))
        for tick, group in groupby(merge(*sources, key=lambda r: (r[0], r[1])),
                                   key=lambda r: r[0]):
            seq = 0
            drinks = {}
            samples = set()
            snapshot_stock = None
            for _, order, row in group:
                if order == 0:
                    i, event, tile, before, after, actor, water_before, water_after = (
                        uint(row[k], k, U64) for k in FIELDS)
                    provider = uint(row["provider_id"], "provider", U64) if provenance else 0
                    if (i != seq or tile >= self.tile_count or
                            (event != 5 and before != self.burden.get(tile, 0))):
                        raise ValueError("Pollution mutation lacks matching spatial stock")
                    seq += 1
                    if provenance and event == 4:
                        if (actor < 1 or provider != actor or actor in self.carried or
                                before != after or not 1 <= water_before <= 65535 or water_after != water_before-1):
                            raise ValueError("Invalid carried water collection")
                        self.carried[actor] = (tile, before)
                        self.gathered += 1
                        continue
                    if provenance and event == 5:
                        if (actor < 1 or provider < 1 or before != after or
                                (water_before, water_after) != (1, 0) or
                                self.carried.pop(provider, None) != (tile, before)):
                            raise ValueError("Carried drink lacks actual collection provenance")
                        self.consumed += 1
                        if actor >= 3 and before and tick % 60 == 0:
                            if actor in drinks:
                                raise ValueError("Duplicate polluted drink recipient")
                            drinks[actor] = (tile, before, 1, 0)
                            self.drinks += 1
                        continue
                    if event == 3:
                        if (not before or before != after or actor < 3 or actor in drinks
                                or not water_before or water_before > 65535
                                or water_after != water_before-1 or tick % 60):
                            raise ValueError("Invalid contaminated drink receipt")
                        drinks[actor] = (tile, before, water_before, water_after)
                        self.drinks += 1
                        continue
                    if actor or water_before or water_after or provider:
                        raise ValueError("Invalid waste mutation provenance")
                    if event == 1 and after > before:
                        self.deposited += after-before
                    elif event == 2 and before > after:
                        self.recovered += before-after
                    else:
                        raise ValueError("Invalid waste mutation")
                    if after:
                        self.burden[tile] = after
                    else:
                        self.burden.pop(tile, None)
                elif order == 1:
                    actor = uint(row["pixel_id"], "drink recipient", U64)
                    observed = tuple(uint(row[k], k, U64) for k in DRAW_FIELDS[2:])
                    if drinks.pop(actor, None) != observed:
                        raise ValueError("Disease draw lacks matching actual contaminated drink")
                    self.draws += 1
                elif order == 2:
                    if boundary and tick <= boundary[-1]:
                        raise ValueError("Duplicate pollution snapshot")
                    observed = tuple(uint(row[k], k, U64) for k in TOTALS)
                    expected = (self.deposited, self.recovered,
                                self.deposited-self.recovered, len(self.burden))
                    if observed != expected or sum(self.burden.values()) != expected[2]:
                        raise ValueError("Spatial pollution stock does not reconcile to inventory")
                    if provenance:
                        if (uint(row["portable_gathered_water"], "gathered water", U64) != self.gathered or
                                uint(row["portable_consumed_water"], "consumed water", U64) != self.consumed):
                            raise ValueError("Carried water transactions do not reconcile")
                        snapshot_stock = uint(row["portable_water"], "live water", U64)
                    boundary.append(tick)
                else:
                    actor = uint(row["pixel_id"], "water owner", U64)
                    water = uint(row["carried_water"], "carried water", 1)
                    source = uint(row["carried_water_source_plus_one"], "water source", self.tile_count)
                    burden = uint(row["carried_water_source_burden"], "source burden", U64)
                    actual = (source-1, burden) if water else None
                    if (bool(source) != bool(water) or (not water and burden) or
                            self.carried.get(actor) != actual):
                        raise ValueError("Pixel water provenance differs from custody replay")
                    if row["event"] == "death":
                        self.carried.pop(actor, None)
                    else:
                        samples.add(actor)
            if snapshot_stock is not None and (len(self.carried) != snapshot_stock or
                    not self.carried.keys() <= samples):
                raise ValueError("Carried water boundary differs from live Pixel inventory")
        if not boundary or boundary[0] != start or boundary[-1] != end:
            raise ValueError("Missing spatial pollution boundaries")
        self.last = end
