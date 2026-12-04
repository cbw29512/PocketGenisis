"""Verify building evidence continuity across process restarts."""
import csv
import pathlib
import sys

def segments(root):
    def chronological_key(path):
        parts = path.stem.split("-")
        if len(parts) != 4 or parts[0] != "segment":
            raise ValueError(f"Invalid committed segment name: {path.name}")
        try:
            return tuple(int(part) for part in parts[1:])
        except ValueError as error:
            raise ValueError(f"Invalid committed segment name: {path.name}") from error
    return sorted((root / "segments").glob("*.segment"), key=chronological_key)

def merged(root, suffix, predicate=None):
    header, rows = None, []
    for segment in segments(root):
        path = segment / ("seed-47" + suffix)
        with path.open(newline="", encoding="utf-8") as stream:
            reader = csv.DictReader(stream)
            if header is None:
                header = reader.fieldnames
            elif header != reader.fieldnames:
                raise AssertionError(f"inconsistent building evidence header: {path}")
            rows.extend(row for row in reader if predicate is None or predicate(row))
    return header, rows

def main():
    try:
        resumed, direct = map(pathlib.Path, sys.argv[1:3])
        samples = lambda row: row["tick"] in ("0", "240")
        if merged(resumed, ".building-samples.csv", samples) != merged(direct, ".building-samples.csv", samples):
            raise SystemExit("building samples differ after process resume")
        counts = merged(resumed, ".building-counts.csv", samples)
        if counts != merged(direct, ".building-counts.csv", samples):
            raise SystemExit("building count snapshots differ after process resume")
        sample_rows = merged(resumed, ".building-samples.csv", samples)[1]
        for row in counts[1]:
            actual = sum(sample["tick"] == row["tick"] for sample in sample_rows)
            if int(row["site_count"]) != actual:
                raise SystemExit("building count does not match the tick-boundary sample")
        header, rows = merged(resumed, ".buildings.csv")
        required = {"tick", "event_kind", "building_local_id", "building_kind",
                    "site_slot", "tile", "started_tick", "builder_id", "repairer_id"}
        if not required <= set(header or []):
            raise SystemExit("building event schema is incomplete")
        if merged(resumed, ".buildings.csv") != merged(direct, ".buildings.csv"):
            raise SystemExit("building lifecycle history differs after process resume")
        for row in rows:
            if row["building_local_id"] != row["started_tick"] or not row["building_local_id"]:
                raise SystemExit("building identity changed or is missing")
            if row["event_kind"] not in ("started", "resumed", "completed", "abandoned", "repaired"):
                raise SystemExit("unknown building lifecycle event")
            if row["event_kind"] == "started" and row["tick"] != row["started_tick"]:
                raise SystemExit("building ID is not derived from its actual start tick")
        print("PASS stable building identities and lifecycle evidence across resume")
    except Exception as error:
        print(f"FAIL building evidence resume audit: {error}", file=sys.stderr)
        raise SystemExit(1)

if __name__ == "__main__":
    main()
