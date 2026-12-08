"""Stream physical store and campfire provenance for food receipts."""
from observatory_evidence import rows, uint
from observatory_building_events import WORLD_WIDTH, WORLD_HEIGHT

MAX_TILE = WORLD_WIDTH * WORLD_HEIGHT - 1
MAX_U64 = (1 << 64) - 1
SITE_FIELDS = ("source_tile", "workplace_tile", "workplace_building_id",
               "reserve_building_id", "reserve_tile")
BUILDING_FIELDS = ("tick", "event_kind", "building_local_id", "building_kind",
                   "tile", "started_tick", "finished_tick", "stage")
KINDS = ("Food store", "Campfire")


def local(source, target):
    return (abs(source % WORLD_WIDTH - target % WORLD_WIDTH) +
            abs(source // WORLD_WIDTH - target // WORLD_WIDTH) <= 1)


class FoodSites:
    """Retain completed physical sites, not lifetime receipt rows.

    The current construction contract never replaces an occupied site.
    Each completed tile therefore has exactly one persistent building ID.
    """
    def __init__(self):
        self.completed = {}
        self.tiles = set()

    def segment(self, folder, prefix, start, end):
        for row in rows(folder / f"{prefix}.buildings.csv", BUILDING_FIELDS):
            if row["event_kind"] != "completed" or row["building_kind"] not in KINDS:
                continue
            tick = uint(row["tick"], "building completion", MAX_U64)
            identity = uint(row["building_local_id"], "building ID", MAX_U64)
            tile = uint(row["tile"], "building tile", MAX_TILE)
            if (not start < tick <= end or not 0 < identity < tick or
                    identity != uint(row["started_tick"], "building start", MAX_U64) or
                    tick != uint(row["finished_tick"], "building finish", MAX_U64) or
                    row["stage"] != "complete" or identity in self.completed or
                    tile in self.tiles):
                raise ValueError("Invalid food building completion")
            self.completed[identity] = (row["building_kind"], tile, tick)
            self.tiles.add(tile)

    def require(self, identity, kind, tile, tick):
        site = self.completed.get(identity)
        if site is None or site[:2] != (kind, tile) or site[2] > tick:
            raise ValueError("Food receipt references a missing or incomplete building")

    def verify(self, row):
        tick = uint(row["tick"], "food receipt tick", MAX_U64)
        source = uint(row["source_tile"], "food source", MAX_TILE)
        workplace = uint(row["workplace_tile"], "food workplace", MAX_TILE)
        reserve = uint(row["reserve_tile"], "food reserve tile", MAX_TILE)
        workplace_id = uint(row["workplace_building_id"], "food workplace ID", MAX_U64)
        reserve_id = uint(row["reserve_building_id"], "food reserve ID", MAX_U64)
        task = row["task"]
        if not local(source, workplace):
            raise ValueError("Remote food workplace")
        self.require(workplace_id, "Food store" if task == "deposit" else "Campfire",
                     workplace, tick)
        if task == "cook":
            if reserve_id or reserve:
                raise ValueError("Cooking has no reserve destination")
            return
        if not local(source, reserve):
            raise ValueError("Remote food reserve destination")
        self.require(reserve_id, "Food store", reserve, tick)
        if task == "deposit" and (workplace_id != reserve_id or workplace != reserve):
            raise ValueError("Deposit destination differs from workplace")
