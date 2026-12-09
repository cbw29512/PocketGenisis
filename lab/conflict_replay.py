"""Independent integer replay of recorded local conflict proposals, version 1."""
from audit_predator_prefix import MASK, next_word

DOMAIN = 0x4C4F43414C434631
RESPONSE_DOMAIN = 0x434F4E4652455331
BLOCKED, MISSED, NON_ESCALATING, ESCALATION_MISSED, INJURED, FATAL = range(6)
RETREAT, NEGOTIATE, CONFRONT, NO_CHOICE = range(4)
PEACE_FIELDS = ("peace_kind", "peace_mover", "peace_destination_plus_one")
MEAL_FIELDS = ("peace_food_recipient", "peace_food_before", "peace_food_after",
               "peace_hunger_before", "peace_hunger_after")
MAGNITUDE_FIELDS = ("severity_roll", "detail_roll")
WATER_FIELDS = ("peace_water_recipient", "peace_water_before", "peace_water_after",
                "peace_carried_before", "peace_carried_after")
NO_D100, NO_D1000 = 100, 1000
FIELDS = ("tick", "event_id", "actor_id", "other_id", "x", "y", "resource",
          "claimants", "stock", "actor_need", "other_need", "actor_health",
          "health_before", "health_after", "damage", "gate_faces",
          "escalation_faces", "max_damage",
          *(f"{name}_{i}" for name in ("base", "actor_available", "other_available",
                                      "actor_faces", "other_faces") for i in range(3)),
          *(f"{name}_{i}" for name in ("actor_trait", "other_trait") for i in range(6)),
          "actor_admitted", "other_admitted", "gate_roll", "actor_roll",
          "actor_choice", "other_roll", "other_choice", "escalation_roll",
          "damage_roll", "disposition")


def vector(r, name, count):
    return [r[f"{name}_{i}"] for i in range(count)]


def allocation(base, available, traits):
    """Reserve one face per eligible positive weight; stable largest remainder."""
    factors = (150-traits[5], 50+(traits[2]+traits[4])//2, 100)
    weights = [b*f if a else 0 for b, f, a in zip(base, factors, available)]
    active = sum(w > 0 for w in weights)
    if not active:
        return [0, 0, 0]
    total = sum(weights)
    qr = [divmod((100-active)*w, total) for w in weights]
    result = [1+q if w else 0 for (q, _), w in zip(qr, weights)]
    order = sorted(range(3), key=lambda i: (-qr[i][1], i))
    for i in order[:100-sum(result)]:
        result[i] += 1
    return result


def bounded(state, faces):
    state, value = next_word(state)
    while value < (1 << 64) % faces:
        state, value = next_word(state)
    return state, value % faces


def decision(state, counts):
    active = [i for i, value in enumerate(counts) if value]
    if len(active) == 1:
        return state, NO_D100, active[0]
    state, roll = bounded(state, 100)
    left = roll
    for i, value in enumerate(counts):
        if left < value:
            return state, roll, i
        left -= value
    raise ValueError("Invalid conflict choice distribution")


def replay(r, seed, version="1", width=100, height=60):
    if not 0 <= seed <= MASK or any(type(r[k]) is not int or not 0 <= r[k] <= MASK
                                    for k in FIELDS):
        raise ValueError("Invalid conflict evidence integer")
    base = vector(r, "base", 3)
    if (not 1 <= r["gate_faces"] < 1000 or not 1 <= r["escalation_faces"] < 1000
            or not 1 <= r["max_damage"] <= 100 or not any(base) or max(base) > 100
            or r["resource"] > 1 or r["stock"] != 1 or r["claimants"] < 2
            or min(r["actor_id"], r["other_id"]) < 3 or r["actor_id"] == r["other_id"]
            or not r["tick"] or not 12 <= r["actor_need"] <= 100
            or not 12 <= r["other_need"] <= 100 or not 1 <= r["actor_health"] <= 100
            or not 1 <= r["health_before"] <= 100):
        raise ValueError("Invalid conflict exposure or policy")
    expected = dict(gate_roll=NO_D1000, actor_roll=NO_D100, actor_choice=NO_CHOICE,
                    other_roll=NO_D100, other_choice=NO_CHOICE,
                    escalation_roll=NO_D1000, damage_roll=NO_D1000,
                    damage=0, health_after=r["health_before"], disposition=BLOCKED)
    if version in ("4", "5"):
        expected.update(severity_roll=0, detail_roll=0)
    distributions = []
    for party in ("actor", "other"):
        avail = vector(r, party+"_available", 3)
        traits = vector(r, party+"_trait", 6)
        if max(avail) > 1 or max(traits) > 100:
            raise ValueError("Invalid conflict availability or trait")
        counts = allocation(base, avail, traits)
        distributions.append(counts)
        expected[party+"_admitted"] = int(any(counts))
        expected.update({f"{party}_faces_{i}": n for i, n in enumerate(counts)})
    if all(any(d) for d in distributions):
        _, a = next_word(seed ^ DOMAIN)
        _, b = next_word(a ^ r["actor_id"])
        _, c = next_word(b ^ r["other_id"])
        _, d = next_word(c ^ r["tick"])
        initial = d ^ r["resource"]
        state, gate = bounded(initial, 1000)
        expected.update(gate_roll=gate, disposition=MISSED)
        if gate < r["gate_faces"]:
            _, roll, choice = decision(state, distributions[0])
            expected.update(actor_roll=roll, actor_choice=choice, disposition=NON_ESCALATING)
            if choice == CONFRONT or (version in ("2", "3", "4", "5") and choice == NEGOTIATE):
                first_choice = choice
                _, word = next_word(initial)
                state, roll, choice = decision(word ^ RESPONSE_DOMAIN, distributions[1])
                expected.update(other_roll=roll, other_choice=choice)
                if first_choice == CONFRONT and choice == CONFRONT:
                    state, escalation = bounded(state, 1000)
                    expected.update(escalation_roll=escalation, disposition=ESCALATION_MISSED)
                    if escalation < r["escalation_faces"]:
                        if version in ("4", "5"):
                            state, tier = bounded(state, 10)
                            _, detail = bounded(state, 100)
                            draw = tier*100+detail
                            expected.update(severity_roll=tier+1, detail_roll=detail+1)
                        else:
                            _, draw = bounded(state, 1000)
                        damage = min(r["health_before"], 1+draw*r["max_damage"]//1000)
                        remaining = r["health_before"]-damage
                        expected.update(damage_roll=draw, damage=damage, health_after=remaining,
                                        disposition=INJURED if remaining else FATAL)
    if any(r[k] != v for k, v in expected.items()):
        raise ValueError("Conflict replay mismatch")
    if version in ("2", "3", "4", "5"):
        kind, mover, to = (r[k] for k in PEACE_FIELDS)
        if kind not in (0, 1, 2) or any(type(r[k]) is not int or not 0 <= r[k] <= MASK for k in PEACE_FIELDS):
            raise ValueError("Invalid peaceful consequence")
        actor, other = expected["actor_choice"], expected["other_choice"]
        planned = (1, r["actor_id"]) if actor == RETREAT else (
            (1, r["other_id"]) if other == RETREAT else (
                (2, r["actor_id"] if r["actor_need"] <= r["other_need"] else r["other_id"])
                if actor == NEGOTIATE and other == NEGOTIATE else (0, 0)))
        if (kind, mover) != planned:
            raise ValueError("Peaceful choice lacks matching physical move")
        if kind:
            if not 1 <= to <= width*height or abs((to-1)%width-r["x"])+abs((to-1)//width-r["y"]) != 1:
                raise ValueError("Nonlocal peaceful movement")
        elif to:
            raise ValueError("Unearned peaceful movement")
    if version in ("3", "4", "5"):
        meal = tuple(r[k] for k in MEAL_FIELDS)
        if r["peace_kind"] == 2 and r["resource"] == 0:
            actor_yields = r["peace_mover"] == r["actor_id"]
            recipient = r["other_id"] if actor_yields else r["actor_id"]
            hunger = r["other_need"] if actor_yields else r["actor_need"]
            planned_meal = (recipient, 1, 0, hunger, hunger-12)
        else:
            planned_meal = (0, 0, 0, 0, 0)
        if meal != planned_meal:
            raise ValueError("Negotiated food debit does not reconcile")
    if version == "5":
        if any(type(r[k]) is not int or not 0 <= r[k] <= MASK for k in WATER_FIELDS):
            raise ValueError("Invalid negotiated water receipt")
        expected_water = (0, 0, 0, 0, 0)
        if r["peace_kind"] == 2 and r["resource"] == 1:
            recipient = r["other_id"] if r["peace_mover"] == r["actor_id"] else r["actor_id"]
            expected_water = (recipient, 1, 0, 0, 1)
        if tuple(r[k] for k in WATER_FIELDS) != expected_water:
            raise ValueError("Negotiated water custody does not reconcile")
    return expected
