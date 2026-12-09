"""Independent physical enclosure ownership and conserved local stock boundaries."""
from collections import Counter
from itertools import groupby
from observatory_evidence import rows, uint

U64 = (1 << 64)-1
FIELDS = ("tick", "pen_index", "building_id", "tile", "cattle", "chickens",
          "captured", "births", "deaths", "harvested", "meat", "fodder",
          "deposited", "released", "feed", "manure", "produced")
COUNTERS = ("captured", "births", "deaths", "harvested", "meat", "deposited", "released", "feed", "produced")


class EnclosureStocks:
    def __init__(self, count):
        if not 1 <= count <= 8:
            raise ValueError("Invalid enclosure catalog")
        self.count = count
        self.sites = {}
        self.prior = [dict.fromkeys(FIELDS[2:], 0) for _ in range(count)]

    def segment(self, folder, prefix, start, end):
        for row in rows(folder / f"{prefix}.buildings.csv",
                        ("tick", "event_kind", "building_local_id", "building_kind", "tile")):
            if row["event_kind"] != "completed" or row["building_kind"] != "Livestock enclosure":
                continue
            tick, ident, tile = (uint(row[k], k, U64) for k in ("tick", "building_local_id", "tile"))
            if not start < tick <= end or not 0 < ident < tick or tile >= 6000 or ident in self.sites:
                raise ValueError("Invalid enclosure completion")
            self.sites[ident] = (tile, tick)
        work = iter(rows(folder / f"{prefix}.livestock-work.csv",
                         ("tick", "source_tile", "pen_tile", "task", "meat_before", "meat_after",
                          "fodder_before", "fodder_after")))
        next_work = next(work, None)
        service = iter(rows(folder / f"{prefix}.services.csv",
                            ("tick", "managed_animals", "livestock_meat", "fodder_balance",
                             "manure_feed", "manure_stored", "manure_produced")))
        last = None
        for key, group in groupby(rows(folder / f"{prefix}.enclosure-stocks.csv", FIELDS),
                                  key=lambda row: row["tick"]):
            tick = uint(key, "enclosure stock tick")
            if not start <= tick <= end or (last is None and tick != start) or (last is not None and tick <= last):
                raise ValueError("Invalid enclosure stock chronology")
            receipts = Counter()
            while next_work is not None and int(next_work["tick"]) <= tick:
                t, source, dest = (uint(next_work[k], k, U64) for k in ("tick", "source_tile", "pen_tile"))
                task = next_work["task"]
                distance = abs(source%100-dest%100)+abs(source//100-dest//100)
                if not start < t <= end or max(source, dest) >= 6000 or distance != (0 if task == "harvest" else 1) or not any(
                        tile == dest and done <= t for tile, done in self.sites.values()):
                    raise ValueError("Livestock work lacks physical enclosure")
                receipts[dest, "captured"] += int(task == "capture")
                receipts[dest, "harvested"] += int(task == "harvest")
                receipts[dest, "meat"] += int(next_work["meat_after"])-int(next_work["meat_before"])
                receipts[dest, "deposited"] += int(next_work["fodder_after"])-int(next_work["fodder_before"])
                next_work = next(work, None)
            observed, seen = [], set()
            for row in group:
                i = uint(row["pen_index"], "enclosure index", self.count-1)
                if i != len(observed):
                    raise ValueError("Duplicate or missing enclosure slot")
                s = {k: uint(row[k], k, U64) for k in FIELDS[2:]}
                old = self.prior[i]
                ident, tile = s["building_id"], s["tile"]
                if ident:
                    if ident in seen or ident not in self.sites or self.sites[ident][0] != tile or self.sites[ident][1] > tick:
                        raise ValueError("Invalid physical enclosure identity")
                    seen.add(ident)
                elif any(s.values()):
                    raise ValueError("Unfinished enclosure owns stock")
                if old["building_id"] and (ident, tile) != (old["building_id"], old["tile"]):
                    raise ValueError("Enclosure identity changed")
                if (max(s["cattle"], s["chickens"]) > 8 or s["fodder"] > 192 or
                        s["manure"] > min(64, s["produced"]) or s["produced"] != s["feed"]//2 or
                        s["captured"]+s["births"] != s["cattle"]+s["chickens"]+s["deaths"]+s["harvested"] or
                        s["deposited"] != s["released"]+s["fodder"]):
                    raise ValueError("Invalid local enclosure conservation")
                if last is None:
                    if s != old:
                        raise ValueError("Discontinuous enclosure origin")
                elif any(s[k] < old[k] for k in COUNTERS):
                    raise ValueError("Enclosure lifetime counter regressed")
                elif ident and any(s[k]-old[k] != receipts.pop((tile, k), 0)
                                   for k in ("captured", "harvested", "meat", "deposited")):
                    raise ValueError("Livestock work credited to wrong enclosure")
                observed.append(s)
            expected = {ident for ident, (_, done) in self.sites.items() if done <= tick}
            if len(observed) != self.count or seen != expected or any(receipts.values()):
                raise ValueError("Incomplete enclosure stock boundary")
            sr = next(service, None)
            totals = {"managed_animals": sum(s["cattle"]+s["chickens"] for s in observed),
                      **{k: sum(s[v] for s in observed) for k, v in (
                          ("livestock_meat", "meat"), ("fodder_balance", "fodder"),
                          ("manure_feed", "feed"), ("manure_stored", "manure"),
                          ("manure_produced", "produced"))}}
            if sr is None or uint(sr["tick"], "service tick") != tick or any(
                    uint(sr[k], k, U64) != v for k, v in totals.items()):
                raise ValueError("Enclosure stock totals disagree with services")
            self.prior, last = observed, tick
        if last != end or next_work is not None or next(service, None) is not None:
            raise ValueError("Incomplete enclosure stock segment")
