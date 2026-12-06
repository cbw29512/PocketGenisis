"""Inventory every CSV evidence field in a runner-verified segment prefix.

Coverage is not semantic certification. Samples are observations, not
continuous lifetime histories; repeated segment-boundary samples count twice.
The caller must first verify the checkpoint and committed manifest prefix.
"""
import csv
import re

INTEGER = re.compile(r"-?[0-9]+", re.ASCII)
WORLD_REQUIRED = {"tick", "year", "living", "births", "deaths", "status"}
PIXEL_REQUIRED = {"tick", "event", "pixel_id", "birth_tick", "parent1", "parent2",
                  "health", "hunger", "thirst", "death_cause", "name_v1",
                  "curiosity", "diligence", "compassion", "creativity",
                  "sociability", "risk_tolerance"}


def new_column():
    return {"observed": 0, "empty": 0, "integer": 0, "text": 0,
            "minimum_integer": None, "maximum_integer": None}


def observe(column, value):
    if value == "":
        column["empty"] += 1
        return
    column["observed"] += 1
    if INTEGER.fullmatch(value):
        number = int(value)
        column["integer"] += 1
        low, high = column["minimum_integer"], column["maximum_integer"]
        column["minimum_integer"] = number if low is None else min(low, number)
        column["maximum_integer"] = number if high is None else max(high, number)
    else:
        column["text"] += 1


def scan_csv(path, previous=None, required=()):
    """Stream observations; memory depends on columns, not row count."""
    with path.open(encoding="utf-8", newline="") as stream:
        reader = csv.reader(stream, strict=True)
        header = next(reader, [])
        if (not header or any(not name for name in header)
                or len(set(header)) != len(header) or not set(required) <= set(header)):
            raise ValueError(f"Invalid audit header: {path.name}")
        if previous is None:
            previous = {"header": header, "rows": 0, "segments_present": 0,
                        "fields": {name: new_column() for name in header}}
        elif previous["header"] != header:
            raise ValueError(f"Audit schema changed within one run: {path.name}")
        previous["segments_present"] += 1
        columns = [previous["fields"][name] for name in header]
        for row in reader:
            if len(row) != len(header):
                raise ValueError(f"Invalid audit row width: {path.name}")
            for column, value in zip(columns, row):
                observe(column, value)
            previous["rows"] += 1
        return previous


def coverage(segments, prefix):
    """Audit raw field coverage, preserving explicit missing vs zero."""
    tables = {}
    count = 0
    for start, end, folder in segments:
        if start >= end:
            raise ValueError("Invalid audit segment range")
        count += 1
        required = {f"{prefix}.years.csv": WORLD_REQUIRED,
                    f"{prefix}.pixels.csv": PIXEL_REQUIRED}
        files = {path.name: path for path in folder.glob("*.csv")}
        if not required.keys() <= files.keys():
            raise ValueError("Missing annual or individual audit evidence")
        for name, path in sorted(files.items()):
            tables[name] = scan_csv(path, tables.get(name), required.get(name, ()))
    if not count:
        raise ValueError("No committed evidence to audit")
    for table in tables.values():
        table["segments_missing"] = count - table["segments_present"]
        for column in table["fields"].values():
            if column["text"]:
                # Mixed text/integer columns are not numeric measurements.
                column["minimum_integer"] = column["maximum_integer"] = None
            column["coverage"] = ("no_rows" if not table["rows"] else
                                  "unavailable" if not column["observed"] else
                                  "partial" if column["empty"] else "observed")
    return {"schema": 1, "scope": "raw_csv_observation_coverage_not_semantic_certification",
            "segments": count, "tables": tables,
            "limitations": ["unexported_state_not_measured",
                            "individual_samples_not_continuous_life_history",
                            "segment_boundary_samples_may_repeat",
                            "integer_ranges_are_observations_not_causal_attribution"]}
