"""Versioned fictional folklore. Observer-only; no simulation imports or writes."""
from hashlib import sha256
import json

VERSION = 1
ANIMALS = tuple("""rabbit|fox|badger|otter|beaver|squirrel|hedgehog|deer|elk|moose
wolf|coyote|bear|lynx|bobcat|raccoon|skunk|weasel|stoat|marten
bison|buffalo|goat|sheep|horse|donkey|mule|cow|pig|boar
camel|llama|alpaca|zebra|giraffe|elephant|rhinoceros|hippopotamus|antelope|gazelle
lion|tiger|leopard|cheetah|jaguar|puma|hyena|meerkat|mongoose|pangolin
owl|eagle|hawk|falcon|raven|crow|magpie|sparrow|robin|woodpecker
duck|goose|swan|heron|crane|stork|pelican|gull|puffin|penguin
parrot|toucan|peacock|turkey|pheasant|quail|ostrich|emu|kiwi|flamingo
frog|toad|turtle|tortoise|lizard|gecko|iguana|chameleon|snake|salamander
crab|lobster|octopus|squid|seal|walrus|dolphin|whale|shark|salmon""".replace("\n", "|").split("|"))

# The places and incidents are imaginary combinations, not tile references.
LOCATIONS = tuple(f"{a} {b}" for a in (
    "moonlit", "misty", "windy", "quiet", "sunlit", "shady", "distant",
    "rocky", "hidden", "rainy") for b in (
    "meadow", "riverbank", "hill", "grove", "valley", "shore",
    "cave", "clearing", "ridge", "pond"))
INCIDENTS = tuple(f"{action}, {reaction}" for action in (
    "held a debate with its own shadow",
    "declared itself keeper of the clouds",
    "challenged a pebble to a staring contest",
    "tried to teach the wind a song",
    "announced that stones could dance",
    "attempted to count every raindrop",
    "insisted that the moon owed it a favor",
    "organized a parade of imaginary friends",
    "claimed to have invented a new color",
    "gave a speech to an audience of leaves") for reaction in (
    "to the amusement of the imaginary audience",
    "with remarkably little success",
    "before forgetting the entire plan",
    "and called it a grand triumph",
    "according to a particularly unreliable storyteller",
    "without offering a shred of proof",
    "then demanded a ceremonial round of applause",
    "and blamed the confusion on the weather",
    "before deciding a nap was wiser",
    "though the ending changes with every telling"))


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
        "text": (f"An imaginary {ANIMALS[animal - 1]} near a "
                 f"{LOCATIONS[location - 1]} {INCIDENTS[incident - 1]}."),
    }
