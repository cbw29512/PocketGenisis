"""Replay the complete annual outbreak roster at the actual disease phase."""
from observatory_evidence import uint
from audit_predator_prefix import next_word

DOMAIN = 0x444953414E4E5531
YEAR = 43200
INTERVAL = 60
CANDIDATE_FIELDS = ("candidate_illness", "candidate_resistance")
ORIGIN_FIELDS = ("birth_tick", "initial_age_years", "parent1", "parent2")


def rank(seed, year, actor):
    _, a = next_word(seed ^ DOMAIN)
    _, b = next_word(a ^ year)
    return next_word(b ^ actor)[1]


def schedule(seed, start, end):
    from audit_spectrum_prefix import proposal
    due = {}
    for year in range(start//YEAR+1, (end-1)//YEAR+2):
        p = proposal(seed, year, YEAR, "9")
        tick = (p["tick"]+INTERVAL-1)//INTERVAL*INTERVAL
        if p["family"] in (4, 5) and p["severity"] and start < tick <= end:
            due[tick] = p
    return due


class Frame:
    def __init__(self, proposal, tick, origins, eden, seed):
        self.proposal, self.tick = proposal, tick
        self.origins, self.eden, self.seed = dict(origins), eden, seed
        self.candidates, self.draws, self.eligible, self.dead = {}, {}, [], set()
        self.strain = proposal["family"]-4

    def draw(self, row):
        actor = uint(row["pixel_id"], "annual actor")
        if actor in self.draws or uint(row["strain"], "annual strain") != self.strain:
            raise ValueError("Duplicate or foreign annual disease draw")
        self.draws[actor] = uint(row["resistance"], "annual resistance", 100)

    def candidate(self, row, current, resistance, fatal, limits):
        actor = uint(row["pixel_id"], "annual candidate")
        if actor not in self.origins or actor in self.candidates or int(row["strain"]) != self.strain:
            raise ValueError("Duplicate or foreign annual disease candidate")
        x, y = uint(row["x"], "candidate x", 99), uint(row["y"], "candidate y", 59)
        if self.eden is None:
            raise ValueError("Missing founder sanctuary origin")
        ill = uint(row["candidate_illness"], "candidate illness", limits[0])
        immune = uint(row["immunity_pulses"], "candidate immunity", limits[1])
        res = uint(row["candidate_resistance"], "candidate resistance", 100)
        health = uint(row["health"], "candidate health", 100)
        if res != resistance or (ill and immune):
            raise ValueError("Annual disease candidate state mismatch")
        self.candidates[actor] = res
        if not health:
            self.dead.add(actor)
            return
        if fatal:
            raise ValueError("Fatal disease actor in living outbreak cohort")
        remaining = (current[1]-self.tick)//INTERVAL if current else 0
        expected = ((remaining, 0) if current and current[0] == "ill" else (0, remaining))
        if (ill, immune) != expected:
            raise ValueError("Annual disease candidate state mismatch")
        born, initial, p1, p2 = self.origins[actor]
        protected = ((x, y) == self.eden or
                     (p1 == 1 and p2 == 2 and initial+(self.tick-born)//YEAR < 18))
        if not (protected or ill or immune):
            self.eligible.append(actor)

    def finish(self, deaths):
        if set(self.candidates) != set(self.origins) or not self.dead <= deaths:
            raise ValueError("Annual disease candidate roster incomplete")
        selected = self.eligible
        if self.proposal["severity"] == 1 and selected:
            selected = [min(selected, key=lambda a: (rank(self.seed, self.proposal["year"], a), a))]
        expected = {a: self.candidates[a] for a in selected}
        if self.draws != expected:
            raise ValueError("Annual disease exposure cohort differs from eligible selection")
        return len(self.candidates), len(expected)
