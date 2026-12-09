"""Independent replay of the qualified parenthood-only personality law v2."""
MASK = (1 << 64) - 1
TAG = 1 << 63
TRAITS = ("curiosity", "diligence", "compassion", "creativity", "sociability", "risk_tolerance")


def splitmix(state):
    """Return updated state and unsigned 64-bit output, matching core/rng.hpp."""
    state = (state + 0x9e3779b97f4a7c15) & MASK
    z = state
    z = ((z ^ (z >> 30)) * 0xbf58476d1ce4e5b9) & MASK
    z = ((z ^ (z >> 27)) * 0x94d049bb133111eb) & MASK
    return state, z ^ (z >> 31)


def event_roll(seed, pixel, event):
    _, root = splitmix(seed ^ 0x5045525345565431)
    _, actor = splitmix(root ^ pixel)
    state, value = splitmix(actor ^ event)
    while value < (1 << 64) % 100:
        state, value = splitmix(state)
    return value % 100


def traits(row, prefix=""):
    values = tuple(int(row[prefix + name]) for name in TRAITS)
    if any(not 0 <= v <= 100 for v in values):
        raise ValueError("trait outside 0–100")
    return values


def resolve(before, die):
    """Parenthood impact personal, significance 50, maximum two points."""
    if not 0 <= die < 100:
        raise ValueError("invalid d100")
    if die < 70:
        return before, 6, 0, 0
    if die < 80:
        trait, start, width, sign = 2, 70, 10, -1
    elif die < 90:
        trait, start, width, sign = 2, 80, 10, 1
    elif die < 95:
        trait, start, width, sign = 1, 90, 5, 1
    else:
        trait, start, width, sign = 1, 95, 5, -1
    delta = sign * (1 + (die - start) * 2 // width)
    after = list(before)
    after[trait] = min(100, max(0, before[trait] + delta))
    return tuple(after), trait, delta, after[trait] - before[trait]


def resolve_disaster(before, die, significance):
    """Independent existing civilization-shattering D100 law."""
    if not 0 <= die < 100 or not 1 <= significance <= 100:
        raise ValueError("invalid disaster personality input")
    if die < 20:
        return before, 6, 0, 0
    if die < 47:
        trait, start, width, sign = 5, 20, 27, -1
    elif die < 74:
        trait, start, width, sign = 5, 47, 27, 1
    elif die < 87:
        trait, start, width, sign = 1, 74, 13, 1
    else:
        trait, start, width, sign = 1, 87, 13, -1
    maximum = 1 + (significance - 1) * 10 // 100
    delta = sign * (1 + (die - start) * maximum // width)
    after = list(before)
    after[trait] = min(100, max(0, before[trait] + delta))
    return tuple(after), trait, delta, after[trait] - before[trait]
