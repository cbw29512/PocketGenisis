"""Convert completed Elecrow balance snapshots into flat CSV rows."""
import argparse
import csv
import logging
from pathlib import Path

LOG = logging.getLogger(__name__)
GROUPS = {"founders", "mortals", "infant", "child", "adolescent", "adult", "elder"}
PREFIX = "BALANCE_"


def snapshots(lines):
    """Only emit complete frames; keep restarts/duplicate ticks in input order."""
    frame = None
    seen = set()
    for line in lines:
        parts = line.strip().split()
        if not parts or not parts[0].startswith(PREFIX):
            continue
        try:
            tag = parts[0]
            values = {}
            for token in parts[1:]:
                key, value = token.split("=", 1)
                if key in values:
                    raise ValueError("duplicate key")
                values[key] = value
            tick = int(values.pop("tick"))
            if tag == "BALANCE_WORLD_V1":
                if frame is not None:
                    LOG.warning("Discarding incomplete frame at tick %s", frame["tick"])
                frame = {"tick": tick, **{k: int(v) for k, v in values.items()}}
                seen = {"world"}
                continue
            if frame is None or frame["tick"] != tick:
                raise ValueError("missing or mismatched world frame")
            if tag == "BALANCE_END_V1":
                required = {"world", "deaths", "strain_0", "strain_1"} | GROUPS
                if seen != required:
                    raise ValueError("incomplete frame")
                yield frame
                frame = None
                continue
            if tag == "BALANCE_HEALTH_V1":
                key = values.pop("group")
                if key not in GROUPS:
                    raise ValueError("unknown cohort")
            elif tag == "BALANCE_DISEASE_V1":
                key = "strain_" + values.pop("strain")
                if key not in {"strain_0", "strain_1"}:
                    raise ValueError("unknown strain")
            elif tag == "BALANCE_DEATHS_V1":
                key = "deaths"
            else:
                raise ValueError("unknown record type")
            if key in seen:
                raise ValueError("duplicate record")
            numbers = {k: int(v) for k, v in values.items()}
            frame.update({f"{key}_{k}": v for k, v in numbers.items()})
            if key in GROUPS:
                count = numbers["count"]
                for metric in ("health", "hunger", "thirst", "fatigue"):
                    frame[f"{key}_{metric}_mean"] = (
                        numbers[f"{metric}_sum"] / count if count else None
                    )
            seen.add(key)
        except (ValueError, KeyError) as exc:
            LOG.warning("Discarding invalid balance frame: %s", exc)
            frame = None
    if frame is not None:
        LOG.warning("Ignoring unfinished frame at tick %s", frame["tick"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("csv", type=Path)
    args = parser.parse_args()
    logging.basicConfig(level=logging.INFO)
    try:
        with args.log.open(encoding="utf-8-sig", errors="replace") as stream:
            rows = list(snapshots(stream))
        if not rows:
            raise ValueError("No complete balance snapshots")
        fields = list(dict.fromkeys(key for row in rows for key in row))
        # Never overwrite the source serial log or an existing export.
        with args.csv.open("x", newline="", encoding="utf-8") as stream:
            writer = csv.DictWriter(stream, fieldnames=fields)
            writer.writeheader()
            writer.writerows(rows)
        LOG.info("Exported %d completed snapshots", len(rows))
        return 0
    except (OSError, ValueError, csv.Error):
        LOG.exception("Balance export failed")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
