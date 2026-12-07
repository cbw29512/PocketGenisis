"""Replay parenthood-only histories over a supplied, already verified segment prefix.

Read-only semantic check, not a manifest or checkpoint authenticity verifier.
Working state holds living Pixels only; stream both CSVs in tick order.
"""
import csv
import itertools
from dataclasses import dataclass

from personality_replay import TAG, TRAITS, event_roll, resolve, traits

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
    def __init__(self, seed, genesis=False):
        self.seed = seed
        self.live = {}
        self.next_id = 3
        self.receipts = 0
        self.changed = 0
        self.end = 0
        self.genesis = genesis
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

    def tick(self, tick, rows, receipts, creation_events=()):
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
        for ident, row in deaths.items():
            if ident in fatal:
                continue
            require(ident in self.live, "death without living identity")
            self.check_person(row, self.live.pop(ident))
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
                    and person.last < tick and traits(row, "before_") == person.current
                    and traits(row, "after_") == after, "parenthood replay mismatch")
            person.current, person.last = after, tick
            person.sequence += 1
            self.receipts += 1
            self.changed += applied != 0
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
        for tick, rows, receipts in merge_ticks(groups(prefix.with_suffix(".pixels.csv"), origins),
                                               groups(prefix.with_suffix(".personality-events.csv"), RECEIPT_FIELDS)):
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
            self.tick(tick, rows, receipts, creation_events)
            if self.genesis and tick == 0:
                require(self.generations == 1 and len(self.live) == 20, "missing initial cohort")
            last = tick
        require(pending is None, "unmatched trailing Genesis receipt")
        require(first == start and last == end, "incomplete segment boundaries")
        self.end = end
