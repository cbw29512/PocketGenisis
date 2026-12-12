"""Actual operator runtime subprocesses: committed create/advance/reopen/view."""
import fcntl
import hashlib
import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path
from uuid import UUID
from observatory_full_fat_history import device_pixel

WORLD = UUID("2c000000-0000-4000-8000-000000000000")


def fingerprint(root):
    # Scratch indexes are nonauthoritative, and live only for each process.
    return {str(p.relative_to(root)): hashlib.sha256(p.read_bytes()).digest()
            for p in root.rglob("*") if p.is_file()}


def main(engine, verifier):
    with tempfile.TemporaryDirectory(prefix="pg-disposable-operator-") as temp:
        root = Path(temp)
        def command(action, target=None, identity=WORLD.hex, seed=47, created=1):
            args = [str(engine), action, str(root), identity, str(created), str(seed), "43200"]
            if target is not None:
                args.append(str(target))
            return args
        def execute(*args, **kwargs):
            result = subprocess.run(command(*args, **kwargs), check=True, capture_output=True, text=True)
            return json.loads(result.stdout.splitlines()[-1])
        def refuse(*args, **kwargs):
            assert subprocess.run(command(*args, **kwargs), capture_output=True).returncode != 0
        initial = execute("create")
        assert (initial["tick"], initial["generation"], initial["journal_count"]) == (0, 1, 0)
        before = fingerprint(root)
        refuse("create")
        refuse("advance", 3, identity="2d000000000040008000000000000000")
        refuse("advance", 3, created=2)
        refuse("advance", 3, seed=48)
        refuse("advance", 43201)
        lock = os.open(root, os.O_RDONLY | os.O_DIRECTORY)
        try:
            fcntl.flock(lock, fcntl.LOCK_EX | fcntl.LOCK_NB)
            refuse("advance", 3)
        finally:
            os.close(lock)
        assert fingerprint(root) == before
        first = execute("advance", 3)
        assert (first["tick"],first["journal_count"]) == (3,1)
        # A real interruption leaves a partial future attempt outside the
        # committed prefix. Invalid requests must not modify it.
        future = root / "segments/segment-3-6-0.attempt"
        future.mkdir()
        (future / "partial.csv").write_text("partial")
        before = fingerprint(root)
        refuse("advance", 3)
        assert fingerprint(root) == before
        second = execute("advance", 6)
        assert (second["tick"],second["journal_count"]) == (6,2)
        assert (future / "abandoned.pgja").is_file()
        page = device_pixel(root, verifier, WORLD, 47, 43200, 3, limit=20)
        assert page["checkpoint_tick"] == 6 and page["origin_event"] == "creation"
        assert page["identity"]["pixel_id"] == "3"
        assert sum(r["row"].get("event") == "creation" for r in page["records"] if r["source_table"]=="pixels") == 1
        before = fingerprint(root)
        refuse("advance", 6)
        assert fingerprint(root) == before
    print("PASS actual operator FAT create, two processes, serialized access, interrupted attempt and verified history")


if __name__ == "__main__":
    main(*map(Path, sys.argv[1:]))
