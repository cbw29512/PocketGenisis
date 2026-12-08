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
    def __init__(self, tile_count):
        self.tile_count = tile_count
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
                if tick < prior or tick > end or (order != 2 and tick == start):
                    raise ValueError("Invalid pollution chronology")
                prior = tick
                if order != 1 or row["roll_kind"] == "pollution_exposure":
                    yield tick, order, row

        boundary = []
        sources = (stream("pollution", FIELDS, 0),
                   stream("disease-rolls", DRAW_FIELDS, 1),
                   stream("services", TOTALS, 2))
        for tick, group in groupby(merge(*sources, key=lambda r: (r[0], r[1])),
                                   key=lambda r: r[0]):
            seq = 0
            drinks = {}
            for _, order, row in group:
                if order == 0:
                    i, event, tile, before, after, actor, water_before, water_after = (
                        uint(row[k], k, U64) for k in FIELDS)
                    if i != seq or tile >= self.tile_count or before != self.burden.get(tile, 0):
                        raise ValueError("Pollution mutation lacks matching spatial stock")
                    seq += 1
                    if event == 3:
                        if (not before or before != after or actor < 3 or actor in drinks
                                or not water_before or water_before > 65535
                                or water_after != water_before-1 or tick % 60):
                            raise ValueError("Invalid contaminated drink receipt")
                        drinks[actor] = (tile, before, water_before, water_after)
                        self.drinks += 1
                        continue
                    if actor or water_before or water_after:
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
                else:
                    if boundary and tick <= boundary[-1]:
                        raise ValueError("Duplicate pollution snapshot")
                    observed = tuple(uint(row[k], k, U64) for k in TOTALS)
                    expected = (self.deposited, self.recovered,
                                self.deposited-self.recovered, len(self.burden))
                    if observed != expected or sum(self.burden.values()) != expected[2]:
                        raise ValueError("Spatial pollution stock does not reconcile to inventory")
                    boundary.append(tick)
        if not boundary or boundary[0] != start or boundary[-1] != end:
            raise ValueError("Missing spatial pollution boundaries")
        self.last = end
