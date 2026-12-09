"""Local static observer HTML: render one validated experimental publication.

No network calls, simulation commands, or inferred state. Read-only inspection
uses the actual Pixel identities and the shared RGB565 status projection.
"""
import argparse
import json
import logging
from html import escape
from pathlib import Path

from observatory_chronology_html import publish_html
from observatory_live_publication import build_live_snapshot

LOG = logging.getLogger(__name__)
# Presentation colors only; surface/biome categories come from engine evidence.
BIOME = ("#598d4c", "#759d44", "#306338", "#b08f4d", "#74726f")
WATER = {"river": "#3986b5", "lake": "#286da8", "ocean": "#15476f"}
BUILDINGS = {"Campfire": "#ffad42", "Shelter": "#ddc49b", "Food store": "#bd984d",
             "Prepared field": "#d6bc57", "Irrigation channel": "#64b3cb",
             "Livestock enclosure": "#b29982"}


def rgb565(value):
    if not isinstance(value, int) or not 0 <= value <= 65535:
        raise ValueError("Invalid RGB565 status")
    return "#%02x%02x%02x" % (((value >> 11) & 31) * 255 // 31,
                             ((value >> 5) & 63) * 255 // 63, (value & 31) * 255 // 31)


def render(snapshot, *, navigation=False):
    manifest, data = snapshot["manifest"], snapshot["map"]
    width, height = (snapshot["map_dimensions"][k] for k in ("width", "height"))
    if manifest["world_kind"] != "experimental" or (width, height) != (100, 60):
        raise ValueError("Only the fixed experimental map is supported")
    if data["terrain"] is None or data["status_colors"] is None:
        raise ValueError("Map geometry or authoritative status unavailable")
    if len(data["terrain"]) != width * height:
        raise ValueError("Incomplete map")
    def text(value):
        return escape(str(value), quote=True)
    parts = ['<!doctype html><html lang="en"><meta charset="utf-8">',
             '<meta name="viewport" content="width=device-width,initial-scale=1">',
             '<title>PocketGenesis local observer</title>',
             '<style>body{font:16px system-ui;background:#152019;color:#f0f4ee;margin:1rem}'
             'svg{width:100%;max-width:800px;height:auto;image-rendering:pixelated;display:block}'
             'table{border-collapse:collapse}td,th{padding:.3rem .7rem;text-align:left}'
             'details{margin:1rem 0}small{color:#c4d0c4}</style>',
             '<h1>PocketGenesis — experimental observer</h1>',
             '<p>Read-only committed snapshot; not a live clock or official world.</p>',
             f'<p>Tick {text(manifest["tick"])} · Published {text(manifest["published_at_utc"])}</p>',
             '<table><tbody>']
    for key, value in snapshot["summary"].items():
        parts.append(f'<tr><th>{text(key.replace("_"," ").title())}</th><td>{text(value)}</td></tr>')
    parts += ['</tbody></table>', '<h2>Current recorded world</h2>',
              '<svg viewBox="0 0 800 480" shape-rendering="crispEdges" role="img" '
              'aria-label="Recorded world terrain and living Pixels">']
    for tile in data["terrain"]:
        color = BIOME[tile["biome"]] if tile["surface"] == "land" else WATER[tile["surface"]]
        parts.append(f'<rect x="{tile["x"]*8}" y="{tile["y"]*8}" width="8" height="8" fill="{color}"/>')
    for site in data["buildings"]:
        x, y = site["x"]*8, site["y"]*8
        color = BUILDINGS[site["kind"]] if site["stage"] != "abandoned" else "#776e66"
        title = text(f'{site["kind"]} / {site["stage"]} / {site["work"]}/{site["required_work"]}')
        parts.append(f'<rect x="{x+1}" y="{y+1}" width="6" height="6" fill="{color}"><title>{title}</title></rect>')
    masks, hidden = {}, 0
    # Existing deterministic ID-mod-64 and linear-probe display contract.
    # This is a projection of already recorded coordinates, not movement.
    for p in sorted(data["pixels"], key=lambda p: int(p["pixel_id"])):
        tile = (p["x"], p["y"])
        mask = masks.get(tile, 0)
        if mask == (1 << 64)-1:
            hidden += 1
            continue
        start = int(p["pixel_id"]) & 63
        slot = next((start+i)&63 for i in range(64) if not mask & (1 << ((start+i)&63)))
        masks[tile] = mask | (1 << slot)
        x, y = tile[0]*8 + (slot & 7), tile[1]*8 + (slot >> 3)
        parts.append(f'<rect x="{x}" y="{y}" width="1" height="1" fill="{rgb565(p["rgb565"])}">'
                     f'<title>{text(p["name"])} — {text(p["status"])}</title></rect>')
    parts += ['</svg>', f'<p>{hidden} living Pixels hidden by 64-per-tile display capacity; census unchanged.</p>',
              '<details><summary>Living Pixel inspection</summary><table><thead><tr>'
              '<th>Pixel</th><th>Tile</th><th>Health</th><th>Status</th></tr></thead><tbody>']
    if navigation:
        parts.append('<tr><td colspan="4"><form action="/pixel" method="get">'
                     '<label>Pixel ID (living or archived) <input name="id" inputmode="numeric" required></label>'
                     f'<input type="hidden" name="through" value="{manifest["tick"]}">'
                     '<button>Inspect recorded history</button></form></td></tr>')
    for p in data["pixels"]:
        name = text(p["name"])
        if navigation:
            name = f'<a href="/pixel?id={int(p["pixel_id"])}&amp;through={manifest["tick"]}">{name}</a>'
        parts.append(f'<tr><td>{name}</td><td>{p["x"]},{p["y"]}</td>'
                     f'<td>{p["health"]}</td><td>{text(p["status"])}</td></tr>')
    parts += ['</tbody></table></details>', '<details><summary>Structure inspection</summary><table><tbody>']
    for site in data["buildings"]:
        parts.append(f'<tr><td>{text(site["kind"])}</td><td>{site["x"]},{site["y"]}</td>'
                     f'<td>{text(site["stage"])}</td><td>{site["work"]}/{site["required_work"]}</td>'
                     f'<td>Condition: {text(site["condition_percent"] if site["condition_percent"] is not None else "Unavailable")}</td></tr>')
    parts += ['</tbody></table></details>', '<p><small>Local map only; historic biographies remain in the paged evidence reader.</small></p>']
    return "\n".join(parts)+"\n"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--world-id", required=True)
    args = parser.parse_args()
    try:
        if args.output.resolve().is_relative_to(args.root.resolve(strict=True)) or args.output.is_symlink():
            raise ValueError("Observer output must be separate from simulation")
        publish_html(render(build_live_snapshot(args.root, args.world_id)), args.output)
        return 0
    except (OSError, ValueError, KeyError, TypeError, LookupError):
        LOG.exception("Local observer rendering rejected")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
