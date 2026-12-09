"""Bounded independent lifecycle replay for the two existing fictional strains.

Active episodes and immunity deadlines are retained, never lifetime history.
The disease phase runs before mortality. A citizen killed by an earlier strain
on a pulse does not advance the later strain on that same pulse.
"""
from collections import defaultdict
from heapq import merge
from itertools import groupby
import logging

from observatory_evidence import rows, uint

LOG = logging.getLogger(__name__)
U64 = (1 << 64)-1
INTERVAL = 60
# Independent expected contract; not inferred from emitted state.
RULES = ((6, 720), (10, 2160))
FIELDS = tuple(f"disease_{k}_{suffix}" for k in range(len(RULES))
               for suffix in ("illness_pulses", "immunity_pulses", "resistance"))


class EpisodeReplay:
    def __init__(self):
        self.active = {}
        self.resistance = {}
        self.last = 0
        self.infections = self.recoveries = self.deaths = 0

    def segment(self, folder, prefix, start, end):
        try:
            self._segment(folder, prefix, start, end)
        except (OSError, KeyError, TypeError, ValueError):
            LOG.exception("Disease episode replay failed at %s:%s", start, end)
            raise

    def _segment(self, folder, prefix, start, end):
        if start != self.last or end <= start:
            raise ValueError("Disease episode prefix discontinuity")

        def stream(name, fields, order):
            for row in rows(folder / f"{prefix}.{name}.csv", ("tick", *fields)):
                at = uint(row["tick"], "episode tick", U64)
                if not start <= at <= end or (order != 2 and at == start):
                    raise ValueError("Disease episode outside segment")
                if order == 0 and row["roll_kind"] != "recovery_immunity":
                    continue
                yield at, order, row

        streams = (
            stream("disease-rolls", ("roll_kind", "strain", "pixel_id", "success", "drawn"), 0),
            stream("disease", ("event", "strain", "pixel_id", "immunity_pulses",
                               "infectious_contacts", "health"), 1),
            stream("pixels", ("event", "pixel_id", "death_cause", *FIELDS), 2),
        )
        boundaries = set()
        for tick, group in groupby(merge(*streams, key=lambda r: (r[0], r[1])),
                                   key=lambda r: r[0]):
            recovery_rolls = {}
            fatal = {}
            sampled = set()
            for _, order, row in group:
                actor = uint(row["pixel_id"], "episode owner", U64)
                if order < 2:
                    k = uint(row["strain"], "strain", len(RULES)-1)
                    if actor < 3 or not tick or tick % INTERVAL:
                        raise ValueError("Invalid disease episode identity")
                    key = (actor, k)
                    duration, immunity = RULES[k]
                    if order == 0:
                        if row["drawn"] != "1" or key in recovery_rolls:
                            raise ValueError("Invalid recovery immunity receipt")
                        recovery_rolls[key] = uint(row["success"], "recovery success", 1)
                        continue
                    kind = row["event"]
                    held = uint(row["immunity_pulses"], "immunity", immunity)
                    contacts = uint(row["infectious_contacts"], "contacts", U64)
                    health = uint(row["health"], "health", 100)
                    current = self.active.get(key)
                    if actor in fatal:
                        raise ValueError("Disease event follows fatal injury")
                    if kind in ("introduction", "transmission"):
                        if current or not health or held or (contacts > 0) != (kind == "transmission"):
                            raise ValueError("Infection without susceptibility")
                        self.active[key] = ("ill", tick+duration*INTERVAL)
                        self.infections += 1
                    elif kind == "recovery":
                        if current != ("ill", tick) or not health or contacts or key not in recovery_rolls:
                            raise ValueError("Recovery without completed illness")
                        expected = immunity if recovery_rolls.pop(key) else 0
                        if held != expected:
                            raise ValueError("Immunity grant differs from actual recovery draw")
                        self.active.pop(key)
                        if held:
                            self.active[key] = ("immune", tick+held*INTERVAL)
                        self.recoveries += 1
                    elif kind == "fatal":
                        if not current or current[0] != "ill" or tick > current[1] or health or held or contacts:
                            raise ValueError("Fatality without active illness")
                        # The fatal pulse does not decrement this illness.
                        fatal[actor] = k
                        self.deaths += 1
                    elif kind == "immunity_expired":
                        if current != ("immune", tick) or not health or held or contacts:
                            raise ValueError("Invalid immunity expiration")
                        self.active.pop(key)
                    else:
                        raise ValueError("Unknown episode event")
                    continue

                event = row["event"]
                if event not in ("sample", "creation", "birth", "death"):
                    raise ValueError("Unexpected Pixel lifecycle row")
                if event == "sample":
                    if actor in sampled:
                        raise ValueError("Duplicate illness boundary sample")
                    sampled.add(actor)
                    boundaries.add(tick)
                dead = event == "death"
                cause = uint(row["death_cause"], "death cause")
                if dead and (cause == 5) != (actor in fatal):
                    raise ValueError("Disease fatality does not match Pixel death")
                for k, (duration, immunity) in enumerate(RULES):
                    key = (actor, k)
                    values = tuple(uint(row[f"disease_{k}_{suffix}"], suffix, cap)
                                   for suffix, cap in zip(
                                       ("illness_pulses", "immunity_pulses", "resistance"),
                                       (duration, immunity, 100)))
                    ill, immune, resistance = values
                    if ill and immune:
                        raise ValueError("Illness and immunity coexist")
                    previous = self.resistance.setdefault(key, resistance)
                    if previous != resistance:
                        raise ValueError("Inherited resistance changed without an owner")
                    current = self.active.get(key)
                    pulse = tick//INTERVAL*INTERVAL
                    # On a disease death, the fatal strain and later strains
                    # retain their pre-pulse counters. All other deaths use
                    # the counters after the ordinary disease phase.
                    if dead and actor in fatal and k >= fatal[actor]:
                        pulse -= INTERVAL
                    remaining = (current[1]-pulse)//INTERVAL if current else 0
                    expected = ((remaining, 0) if current and current[0] == "ill"
                                else (0, remaining))
                    if remaining < 0 or (current and not remaining) or (ill, immune) != expected:
                        raise ValueError("Pixel illness/immunity disagrees with episode replay")
                    if dead:
                        self.active.pop(key, None)
                        self.resistance.pop(key, None)
                if dead:
                    fatal.pop(actor, None)
            if recovery_rolls or fatal:
                raise ValueError("Unmatched disease recovery or fatality")
            if sampled and any(actor not in sampled for actor, _ in self.active):
                raise ValueError("Active disease episode missing from boundary")
        if not {start, end} <= boundaries:
            raise ValueError("Missing disease episode boundaries")
        self.last = end
