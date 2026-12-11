"""Replay parenthood-only histories over a supplied, already verified segment prefix.

Read-only semantic check, not a manifest or checkpoint authenticity verifier.
Working state holds living Pixels only; stream both CSVs in tick order.
"""
import csv
import itertools
from dataclasses import dataclass

from personality_replay import TAG, TRAITS, event_roll, resolve, resolve_disaster, traits
from audit_disaster import FIELDS as DISASTER_FIELDS, draw as disaster_draw
from war_personality_replay import WAR_FIELDS, PARTICIPANT_FIELDS, replay as replay_war

DISASTER_TAG = 1 << 62
DISASTER_SIGNIFICANCE = 990 // 10

PERSON_FIELDS = {"tick", "pixel_id", "event", "health", "death_cause", "birth_tick",
                 "parent1", "parent2", "personality_sequence", "personality_tick"} | set(TRAITS) | {"birth_" + t for t in TRAITS}
GENESIS_FIELDS = {"tick", "generation_id", "generation_number", "created", "reason"}
ORIGIN_FIELDS = {"genesis_generation_id", "initial_age_years"}
RECEIPT_FIELDS = {"tick", "pixel_id", "child_id", "event_id", "sequence", "law_version",
                  "experience", "impact", "significance", "roll_zero_based", "trait",
                  "requested_delta", "applied_delta"} | {p + t for p in ("before_", "after_") for t in TRAITS}


@dataclass
class Person:
    natal: tuple
    current: tuple
    birth: int
    parents: tuple
    sequence: int = 0
    last: int = 0
    generation: int = 0
    initial_age: int = 0


def require(condition, message):
    if not condition:
        raise ValueError(message)


def groups(path, required):
    with path.open(newline="", encoding="utf-8") as stream:
        previous = -1
        reader = csv.DictReader(stream)
        header = reader.fieldnames or []
        require(required <= set(header) and len(header) == len(set(header)), "invalid evidence header")
        for tick, group in itertools.groupby(reader, key=lambda r: int(r["tick"])):
            require(tick > previous, "unordered tick history")
            previous = tick
            rows = list(group)
            require(all(None not in r and None not in r.values() for r in rows), "malformed CSV")
            yield tick, rows


def merge_ticks(people, events):
    p, e = iter(people), iter(events)
    a, b = next(p, None), next(e, None)
    while a is not None or b is not None:
        tick = min(x[0] for x in (a, b) if x is not None)
        rows, receipts = [], []
        if a is not None and a[0] == tick:
            rows, a = a[1], next(p, None)
        if b is not None and b[0] == tick:
            receipts, b = b[1], next(e, None)
        yield tick, rows, receipts


class Audit:
    def __init__(self, seed, genesis=False, disaster=False, spectrum_policy="2", war=False):
        self.seed = seed
        self.live = {}
        self.next_id = 3
        self.receipts = 0
        self.changed = 0
        self.end = 0
        self.genesis = genesis
        self.disaster = disaster
        self.war = war
        self.spectrum_policy = spectrum_policy
        self.generations = 0

    def check_person(self, row, person):
        require(traits(row, "birth_") == person.natal and traits(row) == person.current
                and int(row["birth_tick"]) == person.birth
                and (int(row["parent1"]), int(row["parent2"])) == person.parents
                and int(row["personality_sequence"]) == person.sequence
                and int(row["personality_tick"]) == person.last, "Pixel state disagrees with history")

        if self.genesis:
            require(int(row["genesis_generation_id"]) == person.generation
                    and int(row["initial_age_years"]) == person.initial_age, "origin changed")

    def tick(self, tick, rows, receipts, creation_events=(), disaster_rows=(),
             war_summaries=(), war_participants=()):
        births, deaths, samples, creations = {}, {}, {}, {}
        previously_live = set(self.live)
        for row in rows:
            ident = int(row["pixel_id"])
            kind = row["event"]
            tables = {"birth": births, "death": deaths, "sample": samples}
            if self.genesis:
                tables["creation"] = creations
            require(kind in tables and ident >= 1, "invalid Pixel event")
            table = tables[kind]
            require(ident not in table, "duplicate Pixel row")
            table[ident] = row
        # Disaster survival occurs before delivery and later hazards. A
        # directly exposed survivor can later die or become a parent on
        # this tick; replay that experience before either boundary.
        survivor_ids = set()
        if disaster_rows:
            from audit_spectrum_prefix import proposal
            year = (tick - 1) // 43200 + 1
            p = proposal(self.seed, year, 43200, self.spectrum_policy)
            require(p["tick"] == tick and p["family"] == 1 and p["severity"] == (10 if self.spectrum_policy in ("4", "5", "6", "7", "8", "9") else 3),
                    "unscheduled disaster personality exposure")
            previous = 2
            for row in disaster_rows:
                actor = int(row["pixel_id"])
                protected = int(row["protected"])
                roll, before, after = (int(row[k]) for k in ("roll", "health_before", "health_after"))
                require(actor > previous and actor in previously_live and protected in (0, 1)
                        and 1 <= before <= 100
                        and roll == (1000 if protected else disaster_draw(self.seed, year, actor))
                        and after == (0 if not protected and roll < 990 else before),
                        "invalid disaster personality source")
                previous = actor
                if protected or not after:
                    continue
                survivor_ids.add(actor)
            expected = sorted(survivor_ids)
            require(len(receipts) >= len(expected), "missing disaster survivor personality receipt")
            for row, actor in zip(receipts, expected):
                person = self.live[actor]
                event = DISASTER_TAG | year
                die = event_roll(self.seed, actor, event)
                after, trait, delta, applied = resolve_disaster(person.current, die, DISASTER_SIGNIFICANCE)
                fields = {"pixel_id": actor, "child_id": 0, "event_id": event,
                          "sequence": person.sequence + 1, "law_version": 2, "experience": 9,
                          "impact": 2, "significance": DISASTER_SIGNIFICANCE, "roll_zero_based": die,
                          "trait": trait, "requested_delta": delta, "applied_delta": applied}
                require(all(int(row[k]) == v for k, v in fields.items())
                        and person.last < tick and traits(row, "before_") == person.current
                        and traits(row, "after_") == after, "disaster personality replay mismatch")
                person.current, person.last = after, tick
                person.sequence += 1
                self.receipts += 1
                self.changed += applied != 0
            receipts = receipts[len(expected):]
        # Fatal deliveries appear only in the death stream.
        fatal = {i: r for i, r in deaths.items() if int(r["birth_tick"]) == tick
                 and i not in previously_live}
        if self.genesis:
            require(all(int(r["genesis_generation_id"]) == 0 for r in (*births.values(), *fatal.values())),
                    "creation mislabeled as biological birth")
        require(not births.keys() & deaths.keys(), "birth/death overlap")
        for ident in sorted(births.keys() | fatal.keys()):
            require(ident == self.next_id, "missing or duplicate birth identity")
            self.next_id += 1
            row = births.get(ident, fatal.get(ident))
            natal = traits(row, "birth_")
            person = Person(natal, natal, tick, (int(row["parent1"]), int(row["parent2"])))
            require(1 <= person.parents[0] < person.parents[1] < ident, "invalid genealogy")
            require(all(p in previously_live or p in (1, 2) for p in person.parents),
                    "birth parents not previously alive")
            self.check_person(row, person)
            if ident in births:
                require(int(row["health"]) > 0, "nonliving birth")
                self.live[ident] = person
            else:
                require(int(row["death_cause"]) == 4 and int(row["health"]) == 0, "invalid fatal delivery")
        # In the unified profile, actual occupational and conflict
        # deaths follow delivery. Keep those parents through parenthood
        # replay; parental childbirth and earlier hazards remain excluded.
        late = {}
        for ident, row in deaths.items():
            if ident in fatal:
                continue
            require(ident in self.live, "death without living identity")
            if ((self.disaster and int(row["death_cause"]) in (8, 9))
                    or (self.war and int(row["death_cause"]) == 10)):
                late[ident] = row
            else:
                self.check_person(row, self.live.pop(ident))
        expected = [(parent, child) for child in sorted(births)
                    for parent in self.live[child].parents if parent in self.live and parent >= 3]
        require(len(receipts) == len(expected), "missing or extra parenthood receipt")
        for row, (parent, child) in zip(receipts, expected):
            person = self.live[parent]
            event = TAG | child
            die = event_roll(self.seed, parent, event)
            after, trait, delta, applied = resolve(person.current, die)
            fields = {"pixel_id": parent, "child_id": child, "event_id": event,
                      "sequence": person.sequence + 1, "law_version": 2, "experience": 6,
                      "impact": 0, "significance": 50, "roll_zero_based": die,
                      "trait": trait, "requested_delta": delta, "applied_delta": applied}
            require(all(int(row[k]) == v for k, v in fields.items())
                    and (person.last < tick or parent in survivor_ids)
                    and traits(row, "before_") == person.current
                    and traits(row, "after_") == after, "parenthood replay mismatch")
            survivor_ids.discard(parent)
            person.current, person.last = after, tick
            person.sequence += 1
            self.receipts += 1
            self.changed += applied != 0
        if self.war:
            count, changed = replay_war(self.seed, tick, war_summaries, war_participants,
                                        self.live, late)
            self.receipts += count
            self.changed += changed
        elif war_summaries or war_participants:
            raise ValueError("war evidence outside enabled policy")
        for ident, row in late.items():
            self.check_person(row, self.live.pop(ident))
        # Genesis creation is after all hazards, so validate its empty
        # roster only after the deferred late-death archive checks below.
        if self.genesis:
            require(len(creation_events) == bool(creations), "missing or extra Genesis receipt")
            if creations:
                require(not self.live and len(creations) == 20 and not creations.keys() & deaths.keys(),
                        "Genesis without extinction or incomplete cohort")
                event = creation_events[0]
                first = self.next_id
                require(int(event["generation_id"]) == first and int(event["generation_number"]) == self.generations + 1
                        and int(event["created"]) == 20 and (self.generations == 0) == (tick == 0)
                        and event["reason"] == ("initial_genesis" if tick == 0 else "extinction_recovery"),
                        "invalid Genesis receipt")
                require(set(creations) == set(range(first, first+20)), "noncontiguous creation cohort")
                for ident, row in sorted(creations.items()):
                    natal = traits(row, "birth_")
                    person = Person(natal, natal, tick, (1, 2), generation=first, initial_age=18)
                    self.check_person(row, person)
                    require(int(row["health"]) == 100, "invalid created health")
                    self.live[ident] = person
                self.next_id += 20
                self.generations += 1
        if samples:
            require({i for i in samples if i >= 3} == set(self.live)
                    and {1, 2} <= samples.keys(), "incomplete living sample")
            for ident, row in samples.items():
                if ident >= 3:
                    self.check_person(row, self.live[ident])
                else:
                    require(int(row["personality_sequence"]) == int(row["personality_tick"]) == 0,
                            "founder experience")

    def segment(self, prefix, start, end):
        require(start == self.end and end > start, "discontinuous segment prefix")
        first = last = None
        origins = PERSON_FIELDS | ORIGIN_FIELDS if self.genesis else PERSON_FIELDS
        event_groups = iter(groups(prefix.with_suffix(".genesis-events.csv"), GENESIS_FIELDS)) if self.genesis else iter(())
        pending = next(event_groups, None)
        people = merge_ticks(groups(prefix.with_suffix(".pixels.csv"), origins),
                             groups(prefix.with_suffix(".personality-events.csv"), RECEIPT_FIELDS))
        disasters = groups(prefix.with_suffix(".disaster.csv"), set(DISASTER_FIELDS)) if self.disaster else ()
        # Merge a sparse third stream without retaining lifetime history.
        stream = iter(people)
        damage = iter(disasters)
        wars = iter(merge_ticks(groups(prefix.with_suffix(".wars.csv"), WAR_FIELDS),
                                groups(prefix.with_suffix(".war-participants.csv"), PARTICIPANT_FIELDS))) if self.war else iter(())
        a, b, c = next(stream, None), next(damage, None), next(wars, None)
        while a is not None or b is not None or c is not None:
            tick = min(x[0] for x in (a, b, c) if x is not None)
            rows, receipts, disaster_rows, summaries, participants = [], [], [], [], []
            if a is not None and a[0] == tick:
                _, rows, receipts = a
                a = next(stream, None)
            if b is not None and b[0] == tick:
                _, disaster_rows = b
                b = next(damage, None)
            if c is not None and c[0] == tick:
                _, summaries, participants = c
                c = next(wars, None)
            require(start <= tick <= end, "row outside segment")
            if first is None:
                first = tick
                require(tick == start and rows and not receipts
                        and all(r["event"] == "sample" or (self.genesis and start == 0 and r["event"] == "creation")
                                for r in rows), "missing origin sample")
            if tick == end:
                require(any(r["event"] == "sample" for r in rows), "missing end sample")
            creation_events = []
            if pending is not None:
                require(pending[0] >= tick, "unmatched Genesis receipt")
                if pending[0] == tick:
                    creation_events = pending[1]
                    pending = next(event_groups, None)
            self.tick(tick, rows, receipts, creation_events, disaster_rows, summaries, participants)
            if self.genesis and tick == 0:
                require(self.generations == 1 and len(self.live) == 20, "missing initial cohort")
            last = tick
        require(pending is None, "unmatched trailing Genesis receipt")
        require(first == start and last == end, "incomplete segment boundaries")
        self.end = end
