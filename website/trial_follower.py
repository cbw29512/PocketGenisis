"""Read-only, bounded serial-log follower for a single disposable test boot."""
import logging
import os
import time
from pathlib import Path

from website.trial_export import latest

LOG = logging.getLogger(__name__)
MAX_FRAME_BYTES = 128 * 1024
READ_BYTES = 64 * 1024
STALE_SECONDS = 180


class TrialFollower:
    """Never opens a device or writes to the input log.

    One explicitly supplied world UUID is valid for one boot. A new boot,
    replacement, truncation or inconsistent history requires a new session.
    """

    def __init__(self, path, world_id, clock=time.monotonic):
        self.path = Path(path)
        self.world_id = world_id
        self.clock = clock
        self.offset = 0
        self.identity = None
        self.pending = b""
        self.frame = []
        self.frame_bytes = 0
        self.boot_seen = False
        self.snapshot = None
        self.last_advance = None
        self.blocked = False
        self.caught_up = False
        self.reason = "waiting for complete frame"

    def block(self, reason):
        self.blocked = True
        self.reason = reason
        self.frame.clear()
        LOG.warning("Trial follower stopped: %s", reason)

    def consume(self, line):
        if "TRIAL_AUTO_START" in line:
            if self.boot_seen or self.snapshot is not None:
                self.block("new boot; restart gateway with a new test world UUID")
            self.boot_seen = True
            self.frame.clear()
            return
        if line.startswith(("PIXEL_FRAME_UNAVAILABLE_V1", "PIXEL_FRAME_ERROR", "TRIAL_STOP")):
            self.frame.clear()
            self.reason = "device report unavailable or stopped"
            return
        if line.startswith("PIXEL_FRAME_V1,"):
            self.frame = [line]
            self.frame_bytes = len(line)
            self.reason = "receiving frame"
            return
        if not self.frame or not line.startswith("PIXEL_"):
            return
        self.frame_bytes += len(line)
        if self.frame_bytes > MAX_FRAME_BYTES:
            self.frame.clear()
            self.reason = "oversized frame rejected"
            return
        self.frame.append(line)
        if not line.startswith("PIXEL_FRAME_END_V1,"):
            return
        try:
            candidate = latest(self.frame, self.world_id)
            if self.snapshot is not None:
                old = self.snapshot
                if int(candidate["tick"]) < int(old["tick"]):
                    self.block("world clock regressed")
                    return
                current = {p["citizen_id"]: p for p in candidate["people"]}
                for p in old["people"]:
                    q = current.get(p["citizen_id"])
                    if (not q or any(p[k] != q[k] for k in ("name", "birth_tick", "parents"))
                            or (not p["alive"] and p != q)):
                        self.block("identity or memorial history changed")
                        return
                events = {e["event_id"]: e for e in candidate["events"]}
                if any(events.get(e["event_id"]) != e for e in old["events"]):
                    self.block("recorded event history changed")
                    return
                if candidate["tick"] == old["tick"]:
                    if candidate != old:
                        self.block("conflicting data at the same tick")
                    else:
                        self.reason = "duplicate snapshot; clock not advancing"
                    return
            self.snapshot = candidate
            # Historical backlog is not proof that the device is still running.
            if self.caught_up:
                self.last_advance = self.clock()
            self.reason = "complete frame received"
            LOG.info("Observed test-world tick %s", candidate["tick"])
        except (ValueError, KeyError, TypeError):
            self.reason = "invalid frame rejected"
            LOG.exception("Trial follower rejected frame")
        finally:
            self.frame.clear()

    def poll(self):
        if self.blocked:
            return self.status()
        try:
            with self.path.open("rb") as stream:
                stat = os.fstat(stream.fileno())
                identity = (stat.st_dev, stat.st_ino)
                if self.identity is not None and (identity != self.identity or stat.st_size < self.offset):
                    self.block("log replaced or truncated")
                    return self.status()
                self.identity = identity
                stream.seek(self.offset)
                chunk = stream.read(READ_BYTES)
                self.offset += len(chunk)
            lines = (self.pending + chunk).split(b"\n")
            self.pending = lines.pop()
            if len(self.pending) > MAX_FRAME_BYTES:
                self.block("oversized serial line")
                return self.status()
            for raw in lines:
                self.consume(raw.decode("utf-8", errors="replace").strip())
                if self.blocked:
                    break
            if self.offset < stat.st_size and not self.blocked:
                self.reason = "catching up with serial log"
            elif not self.blocked:
                self.caught_up = True
        except OSError:
            self.reason = "serial log unavailable"
            LOG.exception("Cannot read trial log")
        return self.status()

    def status(self):
        age = None if self.last_advance is None else max(0, int(self.clock() - self.last_advance))
        fresh = (not self.blocked and self.snapshot is not None and
                 age is not None and age < STALE_SECONDS and
                 self.reason in ("complete frame received", "duplicate snapshot; clock not advancing"))
        return {"status": "observed" if fresh else "stale" if self.snapshot else "waiting",
                "reason": self.reason, "age_seconds": age, "snapshot": self.snapshot}
