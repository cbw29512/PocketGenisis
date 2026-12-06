"""Command-line entry point for paged, read-only Pixel history."""
import argparse
import json
import logging
from pathlib import Path

from observatory_pixel_segments import query, TABLES, MAX_PAGE

LOG = logging.getLogger(__name__)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("pixel_id", type=int)
    parser.add_argument("--through-tick", required=True, type=int)
    parser.add_argument("--table", choices=TABLES, default="pixels")
    parser.add_argument("--start-tick", type=int, default=0)
    parser.add_argument("--end-tick", type=int)
    parser.add_argument("--offset", type=int, default=0)
    parser.add_argument("--limit", type=int, default=MAX_PAGE)
    args = parser.parse_args()
    try:
        print(json.dumps(query(args.root, args.through_tick, args.pixel_id,
                               args.table, args.start_tick, args.end_tick,
                               args.offset, args.limit), ensure_ascii=True, allow_nan=False))
        return 0
    except (OSError, ValueError, KeyError, TypeError, LookupError):
        LOG.exception("Pixel segmented history rejected")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
