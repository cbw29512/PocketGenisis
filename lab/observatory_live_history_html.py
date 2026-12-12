"""Read-only local browser pages backed by the existing paged history reader."""
import argparse
import logging
from html import escape
from pathlib import Path
from urllib.parse import urlencode

from observatory_chronology_html import publish_html
from observatory_live_checkpoint import live_pixel
from observatory_pixel_segments import TABLES

LOG = logging.getLogger(__name__)


def render_history(result, *, navigation=None):
    def text(value):
        return escape(str(value), quote=True)
    identity = result["identity"]
    end = result["checkpoint_tick"]
    rows = result["records"]
    parts = ['<!doctype html><html lang="en"><meta charset="utf-8">',
             '<title>Recorded Pixel history</title>',
             f'<h1>{text(identity["name_v1"])}</h1>',
             f'<p>Experimental history through committed tick {text(end)}.</p>',
             '<dl>']
    for key in ("pixel_id", "parent1", "parent2", "birth_tick"):
        parts.append(f'<dt>{text(key)}</dt><dd>{text(identity[key])}</dd>')
    for key in ("origin_event", "death_tick", "death_cause", "last_observed_tick",
                "coverage", "matched_rows"):
        value = result[key]
        parts.append(f'<dt>{text(key)}</dt><dd>{text("Unavailable / not recorded" if value is None else value)}</dd>')
    for key in ("death_event_id", "death_event_kind"):
        value = result.get(key)
        parts.append(f'<dt>{text(key)}</dt><dd>{text("Unavailable / not recorded" if value is None else value)}</dd>')
    parts += ['</dl>']
    if result.get("retired_death_verified"):
        parts.append('<p>Death record verified against the committed disk archive.</p>')
    if navigation is not None:
        # Every link keeps the same publication horizon. A checkpoint
        # advance must not silently change the history being inspected.
        base = {"id": identity["pixel_id"], "through": end}
        def link(label, **params):
            return '<a href="/pixel?' + text(urlencode({**base, **params})) + '">' + text(label) + '</a>'
        parts.append('<p><a href="/">Latest world</a></p>')
        parents = [link("Parent " + identity[k], id=identity[k])
                   for k in ("parent1", "parent2") if identity[k] != "0"]
        if parents:
            parts.append('<p>' + ' · '.join(parents) + '</p>')
        parts.append('<nav>' + ' · '.join(link(table, table=table) for table in TABLES) + '</nav>')
        offset, limit = navigation["offset"], navigation["limit"]
        if offset:
            parts.append('<p>' + link("Previous page", table=result["table"],
                                      offset=max(0, offset-limit), limit=limit) + '</p>')
        if result["next_offset"] is not None:
            parts.append('<p>' + link("Next page", table=result["table"],
                                      offset=result["next_offset"], limit=limit) + '</p>')
        if result["table"] == "family":
            children = sorted({record["row"]["pixel_id"] for record in rows}, key=int)
            parts.append('<p>Recorded children on this page: ' +
                         (' · '.join(link(child, id=child) for child in children) or 'None recorded') + '</p>')
    parts += [f'<h2>{text(result["table"])}</h2>',
              '<p>Recorded evidence, not continuous biography or inferred causal credit.</p>']
    if result["table"] == "timeline":
        parts.append('<p>Selected significant source receipts; multiple receipts may describe one event. Same-tick order is not causal.</p><dl>')
        for source, coverage in result["source_coverage"].items():
            parts.append(f'<dt>{text(source)}</dt><dd>{text(coverage["segments_present"])} segments present; {text(coverage["segments_missing"])} missing</dd>')
        parts.append('</dl>')
    for record in rows:
        source = text(record.get("source_table", result["table"]))
        parts.append('<details><summary>' + text(record["row"]["tick"]) + " · " + source + " · " +
                     text(", ".join(record["matched_as"])) + '</summary><dl>')
        for key in ("event_ref", "episode_ref", "receipt_ref", "evidence_refs"):
            if key in record:
                parts.append(f'<dt>{text(key)}</dt><dd>{text(record[key])}</dd>')
        for key, value in record["row"].items():
            parts.append(f'<dt>{text(key)}</dt><dd>{text(value)}</dd>')
        for effect in record.get("personality_effects", []):
            parts.append(f'<dt>Parenthood personality receipt</dt><dd>{text(effect["receipt_ref"])}</dd>')
            for key, value in effect["row"].items():
                parts.append(f'<dt>{text(key)}</dt><dd>{text(value)}</dd>')
        parts.append('</dl></details>')
    if result["next_offset"] is not None:
        parts.append(f'<p>Next evidence offset: {text(result["next_offset"])}.</p>')
    return "\n".join(parts) + "\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("pixel_id", type=int)
    parser.add_argument("--table", choices=TABLES, default="pixels")
    parser.add_argument("--offset", type=int, default=0)
    parser.add_argument("--limit", type=int, default=100)
    args = parser.parse_args()
    try:
        if args.output.resolve().is_relative_to(args.root.resolve(strict=True)) or args.output.is_symlink():
            raise ValueError("History output must be separate from simulation")
        result = live_pixel(args.root, args.pixel_id, args.table,
                            offset=args.offset, limit=args.limit)
        publish_html(render_history(result), args.output)
        return 0
    except (OSError, ValueError, KeyError, TypeError, LookupError):
        LOG.exception("History page rejected")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
