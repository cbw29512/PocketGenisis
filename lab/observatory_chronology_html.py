"""Publish a bounded read-only HTML chronology from qualified lab evidence."""
import argparse
from html import escape
import logging
import os
from pathlib import Path
import tempfile

from observatory_snapshot import build_snapshot

LOG = logging.getLogger(__name__)
MAX_YEARS = 100


def render_page(snapshot, first_year=1, count=MAX_YEARS):
    """Render a page of evaluated years, without adding or changing evidence."""
    if not 1 <= first_year or not 1 <= count <= MAX_YEARS:
        raise ValueError("Choose a positive year and a page of 1 to 100 years")
    manifest = snapshot["manifest"]
    events = snapshot.get("world_events")
    last_year = first_year + count - 1
    parts = [
        '<!doctype html><html lang="en"><head><meta charset="utf-8">',
        '<meta name="viewport" content="width=device-width,initial-scale=1">',
        '<title>PocketGenesis — World chronology</title>',
        '<style>body{font:1rem/1.6 system-ui,sans-serif;max-width:55rem;'
        'margin:2rem auto;padding:0 1rem}article{border-top:1px solid #8885;'
        'padding:1rem 0}h2{margin:.2rem 0}aside{border-left:3px solid #777;'
        'padding:.5rem 1rem}code{overflow-wrap:anywhere}</style></head><body>',
        '<main><h1>World chronology</h1>',
        '<p>Completed experimental run. Read-only historical evidence.</p>',
        f'<p>World: <code>{escape(str(manifest["world_id"]))}</code><br>',
        f'Revision: <code>{escape(str(manifest["rules_revision"]))}</code><br>',
        f'Recorded through tick {int(manifest["tick"]):,}</p>',
        f'<h2>Years {first_year:,}–{last_year:,}</h2>',
    ]
    if events is None:
        parts.append('<p>Annual event evidence unavailable.</p>')
    elif not (selected := [event for event in events
                           if first_year <= event["year"] <= last_year]):
        parts.append('<p>No evaluated annual events in this range.</p>')
    else:
        for event in selected:
            parts.extend([
                '<article>',
                f'<h2>Year {event["year"]:,}: {escape(event["title"])}</h2>',
                f'<p>D1000: {event["face"]} · '
                f'{escape(event["band"] or "legacy")} · '
                f'{escape(event["status"])}</p>',
            ])
            if event["status"] == "reserved_no_effect":
                parts.append('<p>Reserved event; no effect executed.</p>')
            folklore = event.get("folklore")
            if folklore is not None:
                # This field is separate from evidence, never the event headline.
                if (event["band"] != "neutral" or event["status"] != "neutral"
                        or event["duration_years"] != 0
                        or folklore["kind"] != "fictional_folklore"
                        or folklore["mechanical_effect"] is not False):
                    raise ValueError("Invalid fictional folklore presentation")
                parts.extend([
                    '<aside><strong>Fictional folklore — no mechanical effect</strong>',
                    f'<p>{escape(folklore["text"])}</p></aside>',
                ])
            parts.append('</article>')
    parts.append('</main></body></html>')
    return "\n".join(parts) + "\n"


def publish_html(content, output):
    """Replace a page atomically; leave its predecessor intact on failure."""
    if output.suffix.lower() != ".html":
        raise ValueError("Destination must have an .html extension")
    output.parent.mkdir(parents=True, exist_ok=True)
    temp = None
    try:
        with tempfile.NamedTemporaryFile(mode="w", encoding="utf-8",
                                         dir=output.parent, delete=False) as stream:
            temp = Path(stream.name)
            stream.write(content)
            stream.flush()
            os.fsync(stream.fileno())
        os.replace(temp, output)
    finally:
        if temp is not None:
            temp.unlink(missing_ok=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--world-id", required=True)
    parser.add_argument("--revision")
    parser.add_argument("--first-year", type=int, default=1)
    parser.add_argument("--count", type=int, default=MAX_YEARS)
    args = parser.parse_args()
    try:
        # Rebuild from original evidence; do not trust arbitrary snapshot JSON.
        snapshot = build_snapshot(args.run, args.world_id, args.revision)
        publish_html(render_page(snapshot, args.first_year, args.count), args.output)
        LOG.info("Published read-only chronology to %s", args.output)
        return 0
    except (OSError, ValueError, KeyError, TypeError):
        LOG.exception("Chronology export rejected")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
