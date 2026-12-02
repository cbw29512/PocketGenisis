"""Conservative CI selection: only Markdown documentation may bypass heavy checks."""
import logging
import os
import re
import subprocess
import sys
from pathlib import PurePosixPath

LOG = logging.getLogger(__name__)


def classify(event: str, draft: str, changed: list[bytes]) -> str:
    # Manual runs always execute the full requested qualification.
    if event != "pull_request":
        return "full"
    if draft == "true":
        return "draft"
    if draft != "false":
        raise ValueError("Missing or invalid PR draft state")
    # Empty or unknown diffs must not silently bypass qualification.
    if changed and all(is_documentation(path) for path in changed):
        return "docs-only"
    return "full"


def is_documentation(raw_path: bytes) -> bool:
    path = PurePosixPath(raw_path.decode("utf-8", errors="strict"))
    # Allow only root README and Markdown under docs; all other paths,
    # including workflows, scripts, configuration and new directories, run full CI.
    return path == PurePosixPath("README.md") or (
        path.parts[:1] == ("docs",)
        and path.suffix == ".md"
        and ".." not in path.parts
    )


def main() -> int:
    logging.basicConfig(level=logging.INFO)
    try:
        event = os.environ["EVENT"]
        draft = os.environ.get("DRAFT", "")
        changed = []
        if event == "pull_request" and draft != "true":
            base = os.environ["BASE_SHA"]
            if not re.fullmatch(r"[0-9a-f]{40}", base):
                raise ValueError("Invalid base revision")
            # Compare the actual checked-out candidate against its base.
            # Disable rename detection so moving code into docs cannot hide it.
            diff = subprocess.check_output(
                ["git", "diff", "--name-only", "--no-renames", "-z", base, "HEAD", "--"]
            )
            changed = [p for p in diff.split(b"\x00") if p]
        mode = classify(event, draft, changed)
        LOG.info("Qualification mode=%s, changed paths=%d", mode, len(changed))
        with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as output:
            output.write(f"mode={mode}\n")
        return 0
    except (OSError, ValueError, KeyError, subprocess.SubprocessError):
        LOG.exception("Cannot establish qualification scope; refusing to skip checks")
        return 1


if __name__ == "__main__":
    sys.exit(main())
