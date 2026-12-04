"""Read-only helpers for committed full-engine evidence (schema 2/3)."""
import csv
import json
import math
import zlib
from collections import defaultdict
from pathlib import Path

YEAR = 43200
CAUSES = ("starvation", "dehydration", "old_age", "childbirth", "disease", "parental_childbirth")
AGES = ("infants", "children", "adolescents", "adults", "elders")
SPECIES = ("deer", "rabbit", "boar", "cattle", "chicken", "wolf", "bear")
TEXT = {"status", "capacity_limit", "world_event_selected", "world_event_outcome", "world_event_category"}


def require(ok, message):
    if not ok:
        raise ValueError(message)


def meta(path):
    result = {}
    for line in path.read_text().splitlines():
        key, value = line.split("=", 1)
        require(key not in result, f"{path}: duplicate {key}")
        result[key] = value
    return result


def rows(path):
    with path.open(newline="", encoding="utf-8") as stream:
        reader = csv.DictReader(stream)
        require(reader.fieldnames and len(set(reader.fieldnames)) == len(reader.fieldnames),
                f"{path}: invalid header")
        for row in reader:
            require(None not in row and None not in row.values(), f"{path}: malformed CSV")
            yield row


def number(row, key):
    n = int(row[key])
    require(n >= 0, f"{key}: negative value {n}")
    return n


def equal(a, b, name):
    require(a == b, f"{name}: {a} != {b}")


def total(row, keys):
    return sum(number(row, k) for k in keys)


def groups(path):
    result = defaultdict(list)
    for row in rows(path):
        result[number(row, "tick")].append(row)
    return result


def verify_manifest(segment, m):
    expected = set()
    for i in range(int(m["file_count"])):
        name = m[f"file_{i}_name"]
        require(Path(name).name == name and name not in expected, "unsafe or duplicate file")
        expected.add(name)
        path = segment / name
        require(path.is_file() and not path.is_symlink(), f"{path}: missing evidence")
        equal(path.stat().st_size, int(m[f"file_{i}_bytes"]), f"{name} size")
        crc = 0
        with path.open("rb") as stream:
            for chunk in iter(lambda: stream.read(65536), b""):
                crc = zlib.crc32(chunk, crc)
        equal(crc, int(m[f"file_{i}_crc32"]), f"{name} CRC")
    equal({p.name for p in segment.iterdir()} - {"segment.meta"}, expected, "manifest files")
    return expected


def year_rows(prefix):
    csv_rows = list(rows(Path(str(prefix) + ".years.csv")))
    js = json.loads(Path(str(prefix) + ".years.json").read_text())
    equal(len(csv_rows), len(js), "annual CSV/JSON row count")
    for row, other in zip(csv_rows, js):
        equal(set(row), set(other), "annual CSV/JSON schema")
        for key, val in row.items():
            expected = other[key]
            actual = val if key in TEXT else bool(number(row, key)) if isinstance(expected, bool) else number(row, key)
            equal(actual, expected, f"CSV/JSON {key}")
        equal(number(row, "living") + number(row, "deaths"), number(row, "births") + 2, "population")
        equal(total(row, CAUSES), number(row, "deaths"), "mortality causes")
        equal(total(row, AGES) + 2, number(row, "living"), "life stages")
        equal(total(row, ("external_archive_count", "resident_archive_count")), number(row, "deaths"), "archive")
        equal(number(row, "archive_count"), number(row, "deaths"), "archive count")
        equal(total(row, ("annual_failures", "annual_advances")), number(row, "annual_attempts"), "annual research")
        require(number(row, "hunt_successes") <= number(row, "hunt_attempts"), "hunt count")
        require(number(row, "living") <= number(row, "peak"), "peak count")
        for key in ("configured_ppm", "effective_ppm"):
            require(number(row, key) <= number(row, "annual_attempts") * 1000000, f"{key} exposure")
    return csv_rows


class Rolls:
    """Compare actual draws with their own configured conditional probabilities."""
    def __init__(self):
        self.n = self.success = self.expected = self.variance = 0

    def add(self, faces, winning, success):
        require(faces > 0 and 0 <= winning <= faces and success in (0, 1), "invalid draw")
        p = winning / faces
        self.n += 1
        self.success += success
        self.expected += p
        self.variance += p * (1 - p)

    def report(self):
        return {"draws": self.n, "successes": self.success,
                "expected_successes": round(self.expected, 4),
                "observed_rate": self.success / self.n if self.n else None,
                "expected_rate": self.expected / self.n if self.n else None,
                "standardized_residual": ((self.success - self.expected) / math.sqrt(self.variance)
                                          if self.variance else None)}


def inventory(path, metrics):
    for row in rows(path):
        for key, value in row.items():
            m = metrics.setdefault(key, {"observations": 0, "blank": 0, "numeric": 0,
                                         "min": None, "max": None})
            m["observations"] += 1
            if not value:
                m["blank"] += 1
                continue
            try:
                n = int(value)
            except ValueError:
                continue
            m["numeric"] += 1
            m["min"] = n if m["min"] is None else min(n, m["min"])
            m["max"] = n if m["max"] is None else max(n, m["max"])
