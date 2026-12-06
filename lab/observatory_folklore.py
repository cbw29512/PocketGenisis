"""Versioned fictional folklore. Observer-only; no simulation imports or writes."""
from hashlib import sha256
import json

from observatory_folklore_catalog import ANIMALS, LOCATIONS, INCIDENTS

VERSION = 2

def render_sentence(animal, location, incident):
    """Compose one sentence using only the three selected D100 faces."""
    creature = ANIMALS[animal - 1]
    subject = f"{'an' if creature[0] in 'aeiou' else 'a'} {creature}"
    # Location determines sentence order and wording; no fourth draw.
    place = LOCATIONS[location - 1]
    prefix = ("near", "beside", "beyond", "within sight of",
              "not far from")[(location - 1) % 5]
    setting = f"{prefix} the {place}"
    action = INCIDENTS[incident - 1]
    sentence = (f"{setting}, {subject} {action}" if location % 2
                else f"{subject} {action} {setting}")
    return sentence[0].upper() + sentence[1:] + "."


def face(world_id, year, annual_face, domain):
    # Hash the immutable public identity, not the gameplay RNG or clock.
    # Rejection sampling avoids modulo bias; the counter is local only.
    attempt = 0
    while True:
        payload = json.dumps(
            ["pocketgenesis-folklore", VERSION, world_id, year,
             annual_face, domain, attempt],
            ensure_ascii=False, separators=(",", ":")).encode("utf-8")
        value = int.from_bytes(sha256(payload).digest()[:8], "big")
        if value < (1 << 64) - ((1 << 64) % 100):
            return value % 100 + 1
        attempt += 1


def story(world_id, year, annual_face):
    # Fail closed: only evaluated neutral spectrum faces are eligible.
    if not isinstance(world_id, str) or not world_id or year < 1 or not 101 <= annual_face <= 900:
        raise ValueError("folklore requires valid neutral-year identity")
    animal, location, incident = (
        face(world_id, year, annual_face, key)
        for key in ("animal", "location", "incident"))
    return {
        "kind": "fictional_folklore",
        "version": VERSION,
        "mechanical_effect": False,
        "dice": {"animal": animal, "location": location, "incident": incident},
        "text": render_sentence(animal, location, incident),
    }
