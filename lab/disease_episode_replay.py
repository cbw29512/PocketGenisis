"""Bounded independent lifecycle replay for the two existing fictional strains.

Active episodes and immunity deadlines are retained, never lifetime history.
The disease phase runs before mortality. A citizen killed by an earlier strain
on a pulse does not advance the later strain on that same pulse.
"""
from collections import Counter
from heapq import merge
from itertools import groupby
import logging

from observatory_evidence import rows, uint
from audit_predator_prefix import next_word

LOG = logging.getLogger(__name__)
U64 = (1 << 64)-1
INTERVAL = 60
# Independent expected contract; not inferred from emitted state.
RULES = ((6, 720), (10, 2160))
FIELDS = tuple(f"disease_{k}_{suffix}" for k in range(len(RULES))
               for suffix in ("illness_pulses", "immunity_pulses", "resistance"))


MAGNITUDE_FIELDS = ("onset_tick", "severity", "health_before", "hunger", "thirst")
DOMAIN = 0x4449534D41473131
BASE_DAMAGE = (8, 12)


def severity_face(seed, actor, strain, onset):
    # Independent replay of the episode-local domain; no mutable stream.
    _, a = next_word(seed ^ DOMAIN)
    _, b = next_word(a ^ actor)
    _, c = next_word(b ^ strain)
    state, value = next_word(c ^ onset)
    while value < (1 << 64) % 10:
        state, value = next_word(state)
    return 1 + value % 10


def pulse_damage(strain, severity, hunger, thirst):
    base = max(1, (BASE_DAMAGE[strain]*(2*severity-1)+5)//10)
    return base + base*max(0, max(hunger, thirst)-60)//40


class EpisodeReplay:
    def __init__(self, version="1", seed=None):
        if version not in ("1", "2", "3") or (version in ("2", "3") and
                (type(seed) is not int or not 0 <= seed <= U64)):
            raise ValueError("Invalid disease severity policy")
        self.version, self.seed = version, seed
        self.magnitude = {}
        self.severity_counts = Counter()
        self.damage_pulses = self.health_lost = 0
        self.active = {}
        self.origins, self.eden = {}, None
        self.annual_candidates = self.annual_selected = self.annual_frames = 0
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
                if order == 0 and row["roll_kind"] != "recovery_immunity" and not (
                        self.version == "3" and row["roll_kind"] == "annual_exposure"):
                    continue
                yield at, order, row

        cohort_enabled = self.version == "3"
        if cohort_enabled:
            from annual_disease_cohort import Frame, schedule, CANDIDATE_FIELDS, ORIGIN_FIELDS
            due = schedule(self.seed, start, end)
        else:
            due = {}
        streams = (
            stream("disease-rolls", ("roll_kind", "strain", "pixel_id", "success", "drawn") +
                   (("resistance",) if cohort_enabled else ()), 0),
            stream("disease", ("event", "strain", "pixel_id", "immunity_pulses",
                               "infectious_contacts", "health") +
                   (MAGNITUDE_FIELDS if self.version in ("2", "3") else ()) +
                   (CANDIDATE_FIELDS + ("x", "y") if cohort_enabled else ()), 1),
            stream("pixels", ("event", "pixel_id", "death_cause", *FIELDS) +
                   (ORIGIN_FIELDS + ("x", "y") if cohort_enabled else ()), 2),
            ((tick, 3, {}) for tick in sorted(due)),
        )
        boundaries = set()
        for tick, group in groupby(merge(*streams, key=lambda r: (r[0], r[1])),
                                   key=lambda r: r[0]):
            recovery_rolls = {}
            fatal = {}
            sampled = set()
            terminal = {}
            frame = Frame(due[tick], tick, self.origins, self.eden, self.seed) if tick in due else None
            deaths_at_tick = set()
            for _, order, row in group:
                if order == 3:
                    continue
                actor = uint(row["pixel_id"], "episode owner", U64)
                if order < 2:
                    k = uint(row["strain"], "strain", len(RULES)-1)
                    if actor < 3 or not tick or tick % INTERVAL:
                        raise ValueError("Invalid disease episode identity")
                    key = (actor, k)
                    duration, immunity = RULES[k]
                    if order == 0:
                        if row["roll_kind"] == "annual_exposure":
                            if frame is None:
                                raise ValueError("Unscheduled annual disease draw")
                            frame.draw(row)
                            continue
                        if row["drawn"] != "1" or key in recovery_rolls:
                            raise ValueError("Invalid recovery immunity receipt")
                        recovery_rolls[key] = uint(row["success"], "recovery success", 1)
                        continue
                    kind = row["event"]
                    held = uint(row["immunity_pulses"], "immunity", immunity)
                    contacts = uint(row["infectious_contacts"], "contacts", U64)
                    health = uint(row["health"], "health", 100)
                    current = self.active.get(key)
                    if cohort_enabled:
                        if kind == "annual_candidate":
                            if frame is None or any(uint(row[k], k) for k in MAGNITUDE_FIELDS) or contacts:
                                raise ValueError("Unscheduled annual disease candidate")
                            frame.candidate(row, current, self.resistance.get(key), actor in fatal, RULES[k])
                            continue
                        if any(uint(row[k], k) for k in CANDIDATE_FIELDS):
                            raise ValueError("Foreign annual disease candidate fields")
                    if actor in fatal:
                        raise ValueError("Disease event follows fatal injury")
                    if self.version in ("2", "3"):
                        onset, level, before, hunger, thirst = (
                            uint(row[k], k, limit) for k, limit in
                            zip(MAGNITUDE_FIELDS, (U64, 10, 100, 100, 100)))
                        if kind == "damage":
                            prior = self.magnitude.get(key)
                            if (not current or current[0] != "ill" or prior is None or
                                    (onset, level, tick) != (prior[0], prior[1], prior[2]+INTERVAL)
                                    or tick > current[1] or not before or held or contacts
                                    or health != max(0, before-pulse_damage(k, level, hunger, thirst))):
                                raise ValueError("Disease damage pulse mismatch")
                            self.magnitude[key] = (onset, level, tick)
                            self.damage_pulses += 1
                            self.health_lost += before-health
                            if not health or tick == current[1]:
                                terminal[key] = ("fatal" if not health else "recovery", health)
                            continue
                        if kind in ("introduction", "transmission"):
                            if (onset != tick or level != severity_face(self.seed, actor, k, tick)
                                    or before or hunger or thirst):
                                raise ValueError("Disease infection severity mismatch")
                        elif any((onset, level, before, hunger, thirst)):
                            raise ValueError("Unexpected disease magnitude fields")
                        if kind in ("fatal", "recovery"):
                            if terminal.pop(key, None) != (kind, health):
                                raise ValueError("Disease terminal event lacks damage pulse")
                    if kind in ("introduction", "transmission"):
                        if current or not health or held or (contacts > 0) != (kind == "transmission"):
                            raise ValueError("Infection without susceptibility")
                        self.active[key] = ("ill", tick+duration*INTERVAL)
                        if self.version in ("2", "3"):
                            self.magnitude[key] = (tick, level, tick)
                            self.severity_counts[level] += 1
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
                        self.magnitude.pop(key, None)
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
                if cohort_enabled:
                    if actor >= 3:
                        if dead:
                            if actor not in self.origins:
                                raise ValueError("Foreign death in annual disease roster")
                            self.origins.pop(actor)
                            deaths_at_tick.add(actor)
                        else:
                            origin = tuple(uint(row[k], k) for k in ORIGIN_FIELDS)
                            if event in ("birth", "creation") or (event == "sample" and tick == 0):
                                self.origins.setdefault(actor, origin)
                            if self.origins.get(actor) != origin:
                                raise ValueError("Invalid annual disease roster identity")
                    elif event == "sample":
                        tile = (uint(row["x"], "founder x", 99), uint(row["y"], "founder y", 59))
                        if self.eden is None:
                            self.eden = tile
                        elif self.eden != tile:
                            raise ValueError("Founder sanctuary location changed")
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
                    if self.version in ("2", "3") and current and current[0] == "ill":
                        prior = self.magnitude.get(key)
                        # A non-disease death can occur before this tick's
                        # disease phase. The previous complete pulse must
                        # still be present. Live boundary samples are exact.
                        through = ((tick-1)//INTERVAL*INTERVAL if dead else
                                   tick//INTERVAL*INTERVAL)
                        if prior is None or prior[2] < min(through, current[1]):
                            raise ValueError("Missing disease damage pulse")
                    if dead:
                        self.magnitude.pop(key, None)
                        self.active.pop(key, None)
                        self.resistance.pop(key, None)
                if dead:
                    fatal.pop(actor, None)
            if frame is not None:
                candidates, selected = frame.finish(deaths_at_tick)
                self.annual_candidates += candidates
                self.annual_selected += selected
                self.annual_frames += 1
            if recovery_rolls or fatal or terminal:
                raise ValueError("Unmatched disease recovery or fatality")
            if sampled and any(actor not in sampled for actor, _ in self.active):
                raise ValueError("Active disease episode missing from boundary")
        if not {start, end} <= boundaries:
            raise ValueError("Missing disease episode boundaries")
        self.last = end
