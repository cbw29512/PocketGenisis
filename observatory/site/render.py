"""Render a Pocket Genesis historical archive as static read-only HTML.

The pages display the supplied document. They do not score missing categories,
fill absent events with zero, or provide a control that can change a world.
"""
import html
import json
import os
import tempfile
from pathlib import Path

CSS = """
:root { color-scheme: light; }
body { margin: 0; font: 16px/1.5 "Iowan Old Style", Palatino, Georgia, serif; color: #1c1915; background: #f7f3ea; }
main { max-width: 52rem; margin: 0 auto; padding: 1rem; }
h1, h2 { line-height: 1.2; overflow-wrap: anywhere; }
h1 { font-size: 1.6rem; }
p, li, .banner, .gap, code { overflow-wrap: anywhere; }
nav { display: flex; flex-wrap: wrap; gap: 0.35rem 0.85rem; }
nav a { margin: 0; }
.banner, .gap { background: #fff7e8; border: 1px solid #c8ad78; padding: 0.8rem 1rem; }
.muted { color: #5c564c; }
table { width: 100%; max-width: 100%; border-collapse: collapse; background: white; }
th, td { border-bottom: 1px solid #e4dccb; text-align: left; padding: 0.4rem 0.5rem; vertical-align: top; }
a { color: #6d3b12; }
@media (max-width: 480px) {
  body { font-size: 15px; }
  main { padding: 0.75rem; }
  h1 { font-size: 1.35rem; }
  table, thead, tbody, tr, th, td { display: block; width: auto; }
  thead { position: absolute; width: 1px; height: 1px; overflow: hidden; clip: rect(0 0 0 0); }
  tr { margin: 0 0 0.8rem; background: white; }
  td { border-bottom: 0; padding: 0.15rem 0.5rem; }
  td::before { content: attr(data-label); display: block; font-variant: small-caps; color: #5c564c; }
}
"""


def _validate(document):
    if document.get("schema_version") != 1 or document.get("schema_id") != "pocketgenesis.history.v1":
        raise ValueError("Unsupported history schema")
    binding = document["binding"]
    if binding.get("world_kind") != "experimental":
        raise ValueError("Official publication is not authorized")
    coverage = document["coverage"]
    hall = document["hall_of_fame"]
    if coverage.get("all_time") is not False or hall.get("all_time") is not False:
        raise ValueError("This archive cannot claim all-time completeness")
    apocalypse = document["apocalypse"]
    if apocalypse.get("status") != "not_emitted_by_engine":
        raise ValueError("Apocalypse status is not an engine emission")
    if any(key in apocalypse for key in ("event_count", "living_mortals", "food_lost")):
        raise ValueError("Apocalypse object contains a statistic")
    if not hall.get("unavailable"):
        raise ValueError("Hall of Fame is missing its unavailable categories")


def _esc(value):
    if value is True:
        value = "yes"
    elif value is False:
        value = "no"
    return html.escape("" if value is None else str(value), quote=True)


def _location(value):
    if value is None:
        return "Unavailable"
    return f"({_esc(value['x'])}, {_esc(value['y'])})"


def _shown(value, unit=""):
    if value is None:
        return "Unavailable"
    if isinstance(value, list):
        text = ", ".join(_esc(item) for item in value)
    else:
        text = _esc(value)
    return text if not unit else f"{text} {unit}"


def _age(ticks, ticks_per_year):
    if ticks is None:
        return "Unavailable"
    elapsed = int(ticks)
    per_year = int(ticks_per_year)
    if per_year <= 0:
        return f"{elapsed} ticks"
    years, remainder = divmod(elapsed, per_year)
    return f"{elapsed} ticks ({years} years and {remainder} ticks)"


def _page(title, body, depth=0):
    style = "../style.css" if depth else "style.css"
    home = "../index.html" if depth else "index.html"
    return f"""<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>{_esc(title)}</title>
<link rel="stylesheet" href="{style}">
</head>
<body>
<main>
<p class="banner">Read-only experimental observatory. These pages display an archive. They cannot change the simulation, a device, or this record. <a href="{home}">World</a></p>
<h1>{_esc(title)}</h1>
{body}
</main>
</body>
</html>
"""


def _nav(depth=0):
    root = "../" if depth else ""
    pixels = "index.html" if depth else "pixels/index.html"
    return f"""<nav>
<a href="{root}index.html">World</a>
<a href="{root}timeline.html">Timeline</a>
<a href="{root}technology.html">Technology</a>
<a href="{root}catastrophes.html">Catastrophes</a>
<a href="{root}hall.html">Hall of Fame</a>
<a href="{pixels}">Pixels</a>
</nav>"""


def _coverage_note(document):
    coverage = document["coverage"]
    note = "Recorded in this archive. This is not a world total and it is not an all-time claim."
    if not coverage["continuous_from_founding"]:
        note += " Attachment was after founding, so missing events are unavailable rather than known to be absent."
    if coverage["gaps"]:
        items = "".join(
            f"<li><strong>{_esc(gap['code'])}</strong> at tick {_esc(gap['tick'])}: {_esc(gap['detail'])}</li>"
            for gap in coverage["gaps"])
        return f"<p class=\"gap\">{note}</p><ul>{items}</ul>"
    return f"<p class=\"gap\">{note}</p>"


def _census(document):
    census = document["census"]
    if not census.get("available"):
        return f"<p>Census: Unavailable. {_esc(census.get('reason', ''))}</p>"
    zero = " Zero living mortals is a census fact, not an apocalypse." if census["zero_living_mortals"] else ""
    return (
        "<p>Census at tick "
        f"{_esc(census['tick'])}: {_esc(census['living_mortals'])} living mortals, "
        f"{_esc(census['resident_death_records'])} resident death records, "
        f"{_esc(census['founders_alive'])} founders alive.{zero}</p>"
    )


def _event_rows(events):
    rows = []
    for event in events:
        subject = event["subject_id"]
        link = subject if subject == "0" else f"<a href=\"pixels/{_esc(subject)}.html\">{_esc(subject)}</a>"
        rows.append(
            "<tr>"
            f"<td data-label=\"Ordinal\">{_esc(event['ordinal'])}</td>"
            f"<td data-label=\"Tick\">{_esc(event['tick'])}</td>"
            f"<td data-label=\"Category\">{_esc(event['category'])}</td>"
            f"<td data-label=\"Kind\">{_esc(event['kind'])}</td>"
            f"<td data-label=\"Subject\">{link}</td>"
            f"<td data-label=\"Name\">{_shown(event.get('technology_name') or event.get('building_name'))}</td>"
            "</tr>")
    if not rows:
        return "<p>No events are recorded in this archive.</p>"
    return "<table><thead><tr><th>Ordinal</th><th>Tick</th><th>Category</th><th>Kind</th><th>Subject</th><th>Name</th></tr></thead><tbody>" + "".join(rows) + "</tbody></table>"


def _unsupported(names):
    if not names:
        return ""
    return "<ul>" + "".join(f"<li>{_esc(name)}: Unavailable</li>" for name in names) + "</ul>"


def _index(document):
    binding = document["binding"]
    body = (
        _nav() + _coverage_note(document) + _census(document) +
        f"<p>World <code>{_esc(binding['world_id'])}</code>, seed {_esc(binding['seed'])}, "
        f"rules label {_esc(binding['rules_label'])}, kind {_esc(binding['world_kind'])}.</p>"
        f"<p>Archive events: {_esc(len(document['events']))}. Pixels in this archive: {_esc(len(document['pixels']))}.</p>"
        "<h2>Apocalypse</h2>"
        f"<p>{_esc(document['apocalypse']['status'])}. {_esc(document['apocalypse']['blocker'])}</p>"
        "<h2>Not emitted by the engine</h2>" + _unsupported(document["engine_gaps"]))
    return _page("Pocket Genesis archive", body)


def _timeline(document):
    return _page("Timeline", _nav() + _coverage_note(document) + _event_rows(document["events"]))


def _technology(document):
    rows = []
    for event in document["events"]:
        if event["category"] != "technology":
            continue
        rows.append(
            "<article><h2>"
            f"{_esc(event['kind'])}: {_shown(event['technology_name'])}</h2>"
            f"<p>Tick {_esc(event['tick'])}. Actor <a href=\"pixels/{_esc(event['subject_id'])}.html\">{_esc(event['subject_id'])}</a>. "
            f"Evidence ordinal {_esc(event['ordinal'])}.</p>"
            "<p>Level, costs, effects, contributors, loss, and rediscovery are not on the emitted event.</p>"
            + _unsupported(event["unsupported"]) + "</article>")
    body = _nav() + _coverage_note(document) + ("".join(rows) if rows else "<p>No technology events are recorded in this archive.</p>")
    return _page("Technology history", body)


def _catastrophes(document):
    rows = []
    for event in document["events"]:
        if event["category"] != "catastrophe":
            continue
        rows.append(
            "<article><h2>"
            f"{_esc(event['kind'])} at tick {_esc(event['tick'])}</h2>"
            f"<p>Tile {_shown(event['tile'])}, coordinates ({_shown(event['x'])}, {_shown(event['y'])}). "
            f"Meteoritic iron delivered: {_shown(event['meteoritic_iron_delivered'], 'units')}.</p>"
            f"<p>Food lost: {_shown(event['food_lost'], 'units')}. Wood lost: {_shown(event['wood_lost'], 'units')}. "
            "These quantities are the engine event, including a recorded zero.</p>"
            + _unsupported(event["unsupported"]) + "</article>")
    recorded = "".join(rows) if rows else "<p>No catastrophe events are recorded in this archive.</p>"
    body = (_nav() + _coverage_note(document) + "<h2>Apocalypse</h2><p>"
            f"{_esc(document['apocalypse']['blocker'])}</p>" + recorded)
    return _page("Catastrophes", body)


def _hall(document):
    hall = document["hall_of_fame"]
    per_year = document["coverage"]["ticks_per_year"]
    if not hall["available"]:
        rows = f"<p>Hall of Fame: Unavailable. {_esc(hall.get('error', ''))}</p>"
    elif not hall["entries"]:
        rows = "<p>No qualifying Hall of Fame rows are in this archive.</p>"
    else:
        body_rows = []
        for entry in hall["entries"]:
            body_rows.append(
                "<tr>"
                f"<td data-label=\"Category\">{_esc(entry['category'])}</td>"
                f"<td data-label=\"Pixel\"><a href=\"pixels/{_esc(entry['pixel_id'])}.html\">{_shown(entry['display_name'])}</a></td>"
                f"<td data-label=\"Tick\">{_esc(entry['event_tick'])}</td>"
                f"<td data-label=\"Age\">{_age(entry['age_ticks'], per_year)}</td>"
                f"<td data-label=\"Achievement\">{_esc(entry['achievement'])}</td>"
                f"<td data-label=\"Evidence\">{_shown(entry['evidence_ordinal'])} {_esc(entry['evidence_source'])}</td>"
                "</tr>")
        rows = "<table><thead><tr><th>Category</th><th>Pixel</th><th>Tick</th><th>Age</th><th>Achievement</th><th>Evidence</th></tr></thead><tbody>" + "".join(body_rows) + "</tbody></table>"
    missing = "".join(
        f"<li>{_esc(item['category'])}: {_esc(item['reason'])}</li>" for item in hall["unavailable"])
    body = _nav() + _coverage_note(document) + rows + "<h2>Unavailable</h2><ul>" + missing + "</ul>"
    return _page("Hall of Fame", body)


def _pixel_index(document):
    rows = []
    for pixel in document["pixels"]:
        name = pixel["display_name"] if pixel["name_status"] == "name_v1" else None
        rows.append(
            "<tr>"
            f"<td data-label=\"ID\"><a href=\"{_esc(pixel['pixel_id'])}.html\">{_esc(pixel['pixel_id'])}</a></td>"
            f"<td data-label=\"Name\">{_shown(name)}</td>"
            f"<td data-label=\"Survival\">{_esc(pixel['survival'])}</td>"
            f"<td data-label=\"Birth tick\">{_esc(pixel['birth_tick'])}</td>"
            f"<td data-label=\"Death tick\">{_shown(pixel['death_tick'])}</td>"
            "</tr>")
    table = "<table><thead><tr><th>ID</th><th>Name</th><th>Survival</th><th>Birth tick</th><th>Death tick</th></tr></thead><tbody>" + "".join(rows) + "</tbody></table>"
    return _page("Pixels", _nav(1) + _coverage_note(document) + table, depth=1)


def _pixel_page(document, pixel):
    per_year = document["coverage"]["ticks_per_year"]
    parents = []
    for parent in pixel["parent_ids"]:
        parents.append("none" if parent == "0" else f"<a href=\"{_esc(parent)}.html\">{_esc(parent)}</a>")
    children = [other["pixel_id"] for other in document["pixels"] if pixel["pixel_id"] in other["parent_ids"]]
    child_links = ", ".join(f"<a href=\"{_esc(child)}.html\">{_esc(child)}</a>" for child in children) or "None recorded in this archive"
    name = pixel["display_name"] if pixel["name_status"] == "name_v1" else None
    death = "Deceased" if pixel["survival"] == "deceased" else "Alive at last observation"
    if pixel["founder"]:
        age_line = f"Founders have no mortal lifespan. Observed through tick {_esc(pixel['snapshot_tick'])}."
    else:
        age_end = pixel["death_tick"] if pixel["death_tick"] is not None else pixel["snapshot_tick"]
        age = str(int(age_end) - int(pixel["birth_tick"]))
        age_line = f"Age at death or last observation: {_age(age, per_year)}."
    body = (
        f"<p><a href=\"index.html\">All Pixels</a></p>"
        f"<p>{death}. Name: {_shown(name)}. Status: {_esc(pixel['name_status'])}.</p>"
        f"<p>Parents: {' and '.join(parents)}. Children recorded in this archive: {child_links}.</p>"
        f"<p>Birth tick {_esc(pixel['birth_tick'])}. Birth event: {_shown(pixel['birth_event'])}. "
        f"Death tick: {_shown(pixel['death_tick'])}. Death cause: {_shown(pixel['death_cause'])}. "
        f"Death event: {_shown(pixel['death_event'])}.</p>"
        f"<p>{age_line}</p>"
        f"<p>History incomplete: {_esc(pixel['history_incomplete'])}. Fatal at birth: {_esc(pixel['fatal_at_birth'])}.</p>"
        f"<p>Location at last observation: {_location(pixel['location_at_last_observation'])}.</p>"
        "<h2>Observations, not a change log</h2>"
        f"<p>Purpose at last observation: {_shown(pixel['purpose_at_last_observation'])}.</p>"
        f"<p>Personality at first capture, tick {_shown(pixel['personality_first_tick'])}: {_shown(pixel['personality_at_first_capture'])}.</p>"
        f"<p>Personality at last observation, tick {_shown(pixel['personality_last_tick'])}: {_shown(pixel['personality_at_last_observation'])}.</p>"
        + _unsupported(pixel["unsupported"]))
    title = name or f"Pixel {pixel['pixel_id']}"
    return _page(title, body, depth=1)


def render(document, destination):
    """Write a self-contained static site. Existing files in the destination may be replaced."""
    _validate(document)
    destination = Path(destination)
    destination.mkdir(parents=True, exist_ok=True)
    pixels = destination / "pixels"
    pixels.mkdir(exist_ok=True)
    (destination / "style.css").write_text(CSS, encoding="utf-8")
    pages = {
        "index.html": _index(document),
        "timeline.html": _timeline(document),
        "technology.html": _technology(document),
        "catastrophes.html": _catastrophes(document),
        "hall.html": _hall(document),
        "pixels/index.html": _pixel_index(document),
    }
    for name, contents in pages.items():
        (destination / name).write_text(contents, encoding="utf-8")
    for pixel in document["pixels"]:
        ident = pixel["pixel_id"]
        if not isinstance(ident, str) or not ident.isdecimal():
            raise ValueError("Pixel ID is not a stable decimal identity")
        (pixels / f"{ident}.html").write_text(_pixel_page(document, pixel), encoding="utf-8")
    return destination


def publish(document, output):
    """Atomically publish archive JSON. A failed write leaves the previous file in place."""
    _validate(document)
    output = Path(output)
    if output.suffix != ".json":
        raise ValueError("Destination must be a JSON file")
    if output.exists():
        previous = json.loads(output.read_text(encoding="utf-8"))
        if previous["binding"]["world_id"] != document["binding"]["world_id"]:
            raise ValueError("Refusing to replace a different world")
        if int(previous["coverage"]["through_tick"]) > int(document["coverage"]["through_tick"]):
            raise ValueError("Refusing to roll the archive backward")
    output.parent.mkdir(parents=True, exist_ok=True)
    temporary = None
    try:
        handle = tempfile.NamedTemporaryFile("w", encoding="utf-8", dir=output.parent, delete=False)
        temporary = Path(handle.name)
        with handle:
            json.dump(document, handle, ensure_ascii=True, allow_nan=False, separators=(",", ":"))
            handle.write("\n")
            handle.flush()
            os.fsync(handle.fileno())
        os.replace(temporary, output)
        temporary = None
    finally:
        if temporary is not None:
            temporary.unlink(missing_ok=True)
