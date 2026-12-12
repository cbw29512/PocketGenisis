"""Controlled actual engine fixture integration, called by host qualification."""
import hashlib
import json
import subprocess
import sys
import tempfile
from pathlib import Path
from uuid import UUID

from observatory_full_fat_history import device_pixel
from observatory_live_history_html import render_history
from observatory_authenticated_history import capture_native, verify_page

WORLD = UUID("2a000000-0000-4000-8000-000000000000")
SEED, CADENCE = 47, 43200


def refuse(action):
    try:
        action()
    except ValueError:
        return
    raise AssertionError("Invalid native history was accepted")


def fingerprint(root):
    return {str(p.relative_to(root)): (p.stat().st_mtime_ns, hashlib.sha256(p.read_bytes()).digest())
            for p in root.rglob("*") if p.is_file()}


def main():
    if len(sys.argv) != 3:
        raise ValueError("usage: check_full_fat_observatory FIXTURE VERIFIER")
    fixture, verifier = (Path(p).resolve(strict=True) for p in sys.argv[1:])
    with tempfile.TemporaryDirectory(prefix="pg-observer-copy-") as directory:
        root = Path(directory)
        subprocess.run([str(fixture), str(root)], check=True)
        before = fingerprint(root)
        query = lambda **kwargs: device_pixel(root, verifier, WORLD, SEED, CADENCE, 3, **kwargs)
        result = query(limit=20)
        assert result["identity"]["pixel_id"] == "3"
        assert result["checkpoint_tick"] == 6
        assert result["checkpoint_envelope"]["journal_count"] == "2"
        assert result["origin_event"] == "creation"
        assert result["retired_death_verified"] and result["death_tick"] > 0
        assert "Pixel" in render_history(result)
        assert result["records"] and json.dumps(result)
        living = device_pixel(root, verifier, WORLD, SEED, CADENCE, 4, limit=10)
        assert living["identity"]["pixel_id"] == "4" and living["death_tick"] is None
        assert living["last_observed_tick"] == 6
        # Reuse the actual verified native sender, not a synthetic signed page.
        key = bytes(range(32))
        digest = int(result["checkpoint_envelope"]["digest"])
        envelope = capture_native(root, verifier, WORLD, SEED, CADENCE, 3, 0, 20, key)
        verified = verify_page(envelope, key, WORLD, 3, 6, digest, 0, 20, native=True)
        assert verified["retired_death_verified"] and verified["records"] == result["records"]
        refuse(lambda: verify_page(envelope, key, WORLD, 3, 6, digest, 0, 20))
        refuse(lambda: verify_page(envelope, bytes(32), WORLD, 3, 6, digest, 0, 20, native=True))
        refuse(lambda: verify_page(envelope, key, WORLD, 3, 6, digest ^ 1, 0, 20, native=True))
        refuse(lambda: verify_page(envelope, key, WORLD, 4, 6, digest, 0, 20, native=True))
        refuse(lambda: verify_page(envelope, key, WORLD, 3, 6, digest, 1, 20, native=True))
        assert "Pixel" in render_history(verified)
        # Exercise the operator's actual capture/view entry points with
        # a private temporary key outside the offline copy.
        with tempfile.TemporaryDirectory(prefix="pg-native-key-") as keydir:
            keyfile = Path(keydir) / "capture.key"
            keyfile.write_bytes(key)
            keyfile.chmod(0o600)
            cli = [sys.executable, str(Path(__file__).with_name("observatory_authenticated_history.py"))]
            common = ["--world-id", str(WORLD), "--pixel-id", "3", "--key-file",
                      str(keyfile), "--limit", "20"]
            captured = subprocess.run(cli + ["capture-native", str(root), "--verifier", str(verifier),
                "--seed", str(SEED), "--cadence", str(CADENCE)] + common,
                capture_output=True, check=True).stdout
            viewer = cli + ["view", "--through", "6", "--checkpoint-digest", str(digest)] + common
            assert subprocess.run(viewer, input=captured, capture_output=True).returncode != 0
            html = subprocess.run(viewer + ["--native"], input=captured,
                                  capture_output=True, check=True).stdout
            assert b"Recorded Pixel history" in html
        assert fingerprint(root) == before
        assert not (root / "segments/segment-6-9-0.attempt/abandoned.pgja").exists()
        refuse(lambda: device_pixel(root, verifier, UUID("2b000000-0000-4000-8000-000000000000"),
                                    SEED, CADENCE, 3))
        refuse(lambda: device_pixel(root, verifier, WORLD, SEED+1, CADENCE, 3))
        refuse(lambda: device_pixel(root, verifier, WORLD, SEED, CADENCE, 999999))
        # Change actual source and regenerate its CRC in the otherwise valid
        # manifest. Only the checkpoint-bound prefix can catch this.
        segment = root / "segments/segment-0-3-0.attempt"
        source = segment / "seed-47.pixels.csv"
        original = source.read_bytes()
        changed = b"X" + original[1:]
        source.write_bytes(changed)
        manifest = segment / "segment.meta"
        saved = manifest.read_text()
        import zlib
        fields = dict(line.split("=", 1) for line in saved.splitlines())
        for i in range(int(fields["file_count"])):
            if fields[f"file_{i}_name"] == source.name:
                fields[f"file_{i}_crc32"] = str(zlib.crc32(changed))
                break
        manifest.write_text("".join(f"{k}={v}\n" for k, v in fields.items()))
        refuse(query)
        source.write_bytes(original)
        manifest.write_text(saved)
        assert query()["identity"]["pixel_id"] == "3"
        # One real death retirement makes the latest generation four (B).
        assert result["checkpoint_envelope"]["checkpoint_generation"] == "4"
        slot = root / "full-world-b.pgfd"
        data = slot.read_bytes()
        slot.write_bytes(data[:-1])
        refuse(query)
        slot.write_bytes(data)
        assert query()["checkpoint_tick"] == 6
    print("PASS native device journal to existing Pixel history viewer, identity, readonly and tamper refusal")


if __name__ == "__main__":
    main()
