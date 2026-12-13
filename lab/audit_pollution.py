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
    def __init__(self, tile_count, version="1", prevention_per_level=10, map_width=None):
        self.tile_count = tile_count
        self.version = version
        if version == "5" and (not map_width or tile_count % map_width):
            raise ValueError("Waste replay requires actual map geometry")
        self.map_width = map_width
        if prevention_per_level not in (10, 100):
            raise ValueError("Unsupported treatment modifier")
        self.prevention_per_level = prevention_per_level
        self.carried = {}
        self.pending = {}
        self.prevention = {}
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
                if tick < prior or tick > end or (order in (0, 0.5, 1) and tick == start):
                    raise ValueError("Invalid pollution chronology")
                prior = tick
                if order == 1 and row["roll_kind"] != "pollution_exposure":
                    continue
                if order == 3 and row["event"] not in ("sample", "death"):
                    continue
                yield tick, order, row

        boundary = []
        provenance = self.version in ("2", "3", "4", "5")
        continuous = self.version in ("3", "4", "5")
        totals = TOTALS + (("portable_gathered_water", "portable_consumed_water",
                           "portable_water") if provenance else ())
        sources = [stream("pollution", FIELDS + (("provider_id",) if provenance else ()) +
                          (("exposure_selected",) if continuous else ()) +
                          (("water_finder_level",) if self.version in ("4", "5") else ()) +
                          (("destination_plus_one", "waste_handler_level", "destination_before",
                            "destination_after") if self.version == "5" else ()), 0),
                   stream("disease-rolls", DRAW_FIELDS +
                          (("water_source_tick", "prevention_faces") if continuous else ()), 1),
                   stream("services", totals, 2)]
        if continuous:
            sources.append(stream("water-treatment", ("recipient_id", "level"), 0.5))
        # Death removes a carried portion from the active custody map. The
        # archived Pixel retains it; compare its actual final fields first.
        if provenance:
            sources.append(stream("pixels", ("event", "pixel_id", "carried_water",
                "carried_water_source_plus_one", "carried_water_source_burden") +
                (("pending_water_tick", "pending_water_burden", "pending_water_tile_plus_one",
                  "pending_water_before", "pending_water_prevention") if continuous else ()), 3))
        def select(actor, tick, tile, burden, before, after):
            if actor < 3 or not burden or actor in self.pending:
                raise ValueError("Duplicate or invalid pending contaminated drink")
            self.pending[actor] = (tile, burden, before, after, tick)
            self.drinks += 1

        # All pending records are from the same window. Clear in O(1)
        # when it closes; no population scan on each evidence row.
        window = (start+59)//60
        for tick, group in groupby(merge(*sources, key=lambda r: (r[0], r[1])),
                                   key=lambda r: r[0]):
            next_window = (tick+59)//60
            if continuous and next_window != window:
                self.pending.clear()
                self.prevention.clear()
                window = next_window
            seq = 0
            drinks = {}
            samples = set()
            snapshot_stock = None
            for _, order, row in group:
                # Draws precede physical samples/death archive. A pulse
                # discards every undrawn exposure (immune, contact, etc.).
                if continuous and tick % 60 == 0 and order >= 2:
                    self.pending.clear()
                    self.prevention.clear()
                if order == 0:
                    i, event, tile, before, after, actor, water_before, water_after = (
                        uint(row[k], k, U64) for k in FIELDS)
                    provider = uint(row["provider_id"], "provider", U64) if provenance else 0
                    if (i != seq or tile >= self.tile_count or
                            (event != 5 and before != self.burden.get(tile, 0))):
                        raise ValueError("Pollution mutation lacks matching spatial stock")
                    seq += 1
                    selected = uint(row["exposure_selected"], "selected", 1) if continuous else 0
                    if continuous and selected and event not in (3, 5):
                        raise ValueError("Non-drink selected for exposure")
                    level = uint(row["water_finder_level"], "water finder level", 5) if self.version in ("4", "5") else 0
                    if level and (event != 4 or min(actor, provider) < 3 or actor == provider or water_after < 12):
                        raise ValueError("Invalid paid source collection")
                    if self.version == "5":
                        destination, waste_level, old, new = (uint(row[k], k, U64) for k in
                            ("destination_plus_one", "waste_handler_level", "destination_before", "destination_after"))
                        if event == 6:
                            target = destination-1
                            if (actor < 3 or provider or water_before or water_after or level or
                                    not 1 <= waste_level <= 5 or not 0 <= target < self.tile_count or
                                    abs(tile % self.map_width - target % self.map_width) +
                                    abs(tile // self.map_width - target // self.map_width) != 1 or
                                    not before or after != before-1 or old != self.burden.get(target, 0) or
                                    old >= 32 or new != old+1):
                                raise ValueError("Waste transfer fails conserved spatial replay")
                            if after:
                                self.burden[tile] = after
                            else:
                                self.burden.pop(tile, None)
                            self.burden[target] = new
                            continue
                        if any((destination, waste_level, old, new)):
                            raise ValueError("Non-waste receipt asserts disposal stock")
                    if provenance and event == 4:
                        if (actor < 1 or (provider != actor and not level) or actor in self.carried or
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
                        if continuous:
                            if selected:
                                select(actor, tick, tile, before, 1, 0)
                        elif actor >= 3 and before and tick % 60 == 0:
                            if actor in drinks:
                                raise ValueError("Duplicate polluted drink recipient")
                            drinks[actor] = (tile, before, 1, 0)
                            self.drinks += 1
                        continue
                    if event == 3:
                        if (not before or before != after or actor < 3 or actor in drinks
                                or not water_before or water_before > 65535
                                or water_after != water_before-1 or (not continuous and tick % 60)):
                            raise ValueError("Invalid contaminated drink receipt")
                        if continuous:
                            if not selected:
                                raise ValueError("Unselected direct exposure receipt")
                            select(actor, tick, tile, before, water_before, water_after)
                        else:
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
                elif order == 0.5:
                    recipient = uint(row["recipient_id"], "treated recipient", U64)
                    level = uint(row["level"], "treatment level", 5)
                    if recipient in self.pending and self.pending[recipient][-1] == tick:
                        if recipient in self.prevention or not level:
                            raise ValueError("Invalid duplicate exposure treatment")
                        self.prevention[recipient] = self.prevention_per_level*level
                elif order == 1:
                    actor = uint(row["pixel_id"], "drink recipient", U64)
                    observed = tuple(uint(row[k], k, U64) for k in DRAW_FIELDS[2:])
                    if continuous:
                        source = uint(row["water_source_tick"], "source tick", U64)
                        if (self.pending.pop(actor, None) != (*observed, source) or tick % 60 or
                                not 0 <= tick-source < 60 or
                                self.prevention.pop(actor, 0) != uint(row["prevention_faces"], "prevention", 5*self.prevention_per_level)):
                            raise ValueError("Disease draw lacks matching actual contaminated drink or treatment")
                    elif drinks.pop(actor, None) != observed:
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
                    if continuous:
                        stored = tuple(uint(row[k], k, U64) for k in
                            ("pending_water_tick", "pending_water_burden", "pending_water_tile_plus_one",
                             "pending_water_before", "pending_water_prevention"))
                        pending = self.pending.get(actor)
                        expected_pending = ((pending[4], pending[1], pending[0]+1, pending[2],
                                             self.prevention.get(actor, 0)) if pending else (0, 0, 0, 0, 0))
                        if stored != expected_pending:
                            raise ValueError("Persisted pending water exposure disagrees with replay")
                    if row["event"] == "death":
                        self.carried.pop(actor, None)
                        self.pending.pop(actor, None)
                        self.prevention.pop(actor, None)
                    else:
                        samples.add(actor)
            if continuous and tick % 60 == 0:
                self.pending.clear()
                self.prevention.clear()
            if snapshot_stock is not None and (len(self.carried) != snapshot_stock or
                    not self.carried.keys() <= samples or not self.pending.keys() <= samples):
                raise ValueError("Carried water boundary differs from live Pixel inventory")
        if not boundary or boundary[0] != start or boundary[-1] != end:
            raise ValueError("Missing spatial pollution boundaries")
        self.last = end
