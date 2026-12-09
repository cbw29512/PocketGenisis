"""Validate abstract protective assembly receipts independently of tool counts."""
from observatory_evidence import rows, uint

U64 = (1 << 64) - 1
FIELDS = ("tick", "actor_id", "community_id", "tile", "organization", "asset",
          "faces", "roll", "loss_roll", "paid_before", "paid_after", "condition",
          "planned_a", "planned_b", "before_a", "before_b", "after_a", "after_b",
          "tool_before", "tool_after", "loss_table")


COUNTERS = ("protective_attempts", "protective_assemblies", "protective_hide",
            "protective_binding", "protective_hide_scrap", "protective_binding_scrap")


def delta(row):
    # Failed attempts may have zero scrap but still spend one paid action.
    success = bool(row["asset"])
    a, b = (row["before_a"]-row["after_a"], row["before_b"]-row["after_b"])
    return dict(zip(COUNTERS, (1, int(success), a if success else 0,
                              b if success else 0, 0 if success else a, 0 if success else b)))


def receipts(folder, prefix, required=False):
    path = folder / f"{prefix}.protective-work.csv"
    if not path.exists():
        if required:
            raise ValueError("Missing required protective work evidence")
        return
    previous = 0
    for row in rows(path, FIELDS):
        n = {key: uint(row[key], key, U64) for key in FIELDS[:-1]}
        loss = [uint(value, "loss face", 10) for value in row["loss_table"].split(":")]
        success = n["roll"] < n["faces"]
        if (not n["tick"] or n["tick"] < previous or n["actor_id"] < 3
                or not n["community_id"] or not 0 < n["organization"] <= n["tick"]
                or n["tile"] >= 6000 or not 1 <= n["faces"] < 1000 or n["roll"] >= 1000
                or bool(n["asset"]) != success or (n["loss_roll"] != 0 if success
                   else not 1 <= n["loss_roll"] <= 10)
                or len(loss) != 10 or loss[0] != 0 or loss[-1] != 10 or loss != sorted(loss)
                or n["paid_after"] != n["paid_before"] + 1
                or not 1 <= n["condition"] <= 65535
                or not 1 <= n["tool_before"] <= 8 or n["tool_after"] != n["tool_before"] - 1):
            raise ValueError("Invalid protective production receipt")
        fraction = 10 if success else loss[n["loss_roll"]-1]
        for part in ("a", "b"):
            planned, before, after = (n[f"{key}_{part}"] for key in ("planned", "before", "after"))
            if not 1 <= planned <= before <= 65535 or after != before-planned*fraction//10:
                raise ValueError("Protective production material conservation failure")
        previous = n["tick"]
        yield n


