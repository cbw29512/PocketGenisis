"""Command-line entry point for paged, read-only Pixel history."""
import argparse
import json
import logging
from pathlib import Path

from observatory_pixel_segments import query, TABLES, MAX_PAGE
from observatory_live_checkpoint import live_pixel

LOG = logging.getLogger(__name__)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("pixel_id", type=int)
    horizon = parser.add_mutually_exclusive_group(required=True)
    horizon.add_argument("--through-tick", type=int)
    horizon.add_argument("--live", action="store_true",
                         help="pin the current published archive checkpoint")
    parser.add_argument("--checkpoint-digest", action="store_true",
                         help="include the exact live checkpoint digest")
    parser.add_argument("--table", choices=TABLES, default="pixels")
    parser.add_argument("--start-tick", type=int, default=0)
    parser.add_argument("--end-tick", type=int)
    parser.add_argument("--offset", type=int, default=0)
    parser.add_argument("--limit", type=int, default=MAX_PAGE)
    args = parser.parse_args()
    if args.checkpoint_digest and not args.live:
        parser.error("--checkpoint-digest requires --live")
    try:
        result = (live_pixel(args.root, args.pixel_id, args.table, args.start_tick,
                             args.end_tick, args.offset, args.limit,
                             final_digest=args.checkpoint_digest)
                  if args.live else query(args.root, args.through_tick, args.pixel_id,
                                         args.table, args.start_tick, args.end_tick,
                                         args.offset, args.limit))
        print(json.dumps(result, ensure_ascii=True, allow_nan=False))
        return 0
    except (OSError, ValueError, KeyError, TypeError, LookupError):
        LOG.exception("Pixel segmented history rejected")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
