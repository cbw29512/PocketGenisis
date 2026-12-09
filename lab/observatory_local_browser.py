"""Loopback-only local experimental browser; no official/public exposure.

Only GET of two explicit routes is supported. One request at a time,
no raw-file serving, no writes to the simulator, no command endpoint.
"""
import argparse
import logging
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit
from uuid import UUID

from observatory_evidence import uint
from observatory_live_checkpoint import committed_checkpoint
from observatory_live_publication import build_live_snapshot
from observatory_live_html import render
from observatory_live_history_html import render_history
from observatory_pixel_segments import query, TABLES

LOG = logging.getLogger(__name__)
MAX_U64 = (1 << 64) - 1
MAX_PAGE = 100


def parameters(search):
    values = parse_qs(search, keep_blank_values=True, strict_parsing=True, max_num_fields=5)
    if set(values) - {"id", "through", "table", "offset", "limit"} or any(len(v) != 1 for v in values.values()):
        raise ValueError("Unknown or duplicate parameter")
    return {key: value[0] for key, value in values.items()}


def route(root, world_id, target):
    if len(target) > 2048:
        raise ValueError("Request too long")
    location = urlsplit(target)
    if location.scheme or location.netloc or location.fragment:
        raise ValueError("Only relative request targets are supported")
    if location.path == "/" and not location.query:
        return render(build_live_snapshot(root, world_id), navigation=True)
    if location.path != "/pixel":
        raise LookupError("Unknown route")
    args = parameters(location.query)
    ident = uint(args.get("id", ""), "Pixel ID", MAX_U64)
    checkpoint = committed_checkpoint(root)
    through = uint(args.get("through", str(checkpoint["tick"])), "through", MAX_U64)
    if not 0 < through <= checkpoint["tick"] or not 0 < ident < int(checkpoint["next_pixel_id"]):
        raise ValueError("Uncommitted horizon or invalid Pixel ID")
    table = args.get("table", "pixels")
    offset = uint(args.get("offset", "0"), "offset", MAX_U64)
    limit = uint(args.get("limit", str(MAX_PAGE)), "limit", MAX_PAGE)
    if table not in TABLES or not limit:
        raise ValueError("Invalid table or page")
    result = query(root, through, ident, table, offset=offset, limit=limit)
    if any(result[k] != checkpoint[k] for k in ("accepted_seed", "profile_identity", "source_revision")):
        raise ValueError("History identity changed")
    return render_history(result, navigation={"offset": offset, "limit": limit})


def handler(root, world_id):
    class Browser(BaseHTTPRequestHandler):
        def do_GET(self):
            # The listener is loopback-only; refuse foreign Host headers
            # to avoid exposing local history through DNS rebinding.
            host = self.headers.get("Host", "")
            if host not in ("127.0.0.1", f"127.0.0.1:{self.server.server_port}",
                            "localhost", f"localhost:{self.server.server_port}"):
                self.send_error(403, "Local host required")
                return
            try:
                body = route(root, world_id, self.path).encode("utf-8")
                self.send_response(200)
                self.send_header("Content-Type", "text/html; charset=utf-8")
                self.send_header("Content-Length", str(len(body)))
                self.send_header("Cache-Control", "no-store")
                self.send_header("X-Content-Type-Options", "nosniff")
                self.send_header("Referrer-Policy", "no-referrer")
                self.send_header("Content-Security-Policy", "default-src 'none'; style-src 'unsafe-inline'; form-action 'self'; frame-ancestors 'none'; base-uri 'none'")
                self.end_headers()
                self.wfile.write(body)
            except LookupError:
                self.send_error(404, "Recorded identity or route unavailable")
            except (ValueError, OSError, KeyError, TypeError):
                LOG.exception("Observer query refused")
                self.send_error(400, "Invalid or unavailable committed evidence")

        def do_POST(self):
            self.send_error(405, "Read-only observer")

    return Browser


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("root", type=Path)
    parser.add_argument("--world-id", required=True, type=UUID)
    parser.add_argument("--port", type=int, default=8765)
    args = parser.parse_args()
    try:
        # Never bind to an externally reachable address.
        with HTTPServer(("127.0.0.1", args.port),
                        handler(args.root.resolve(strict=True), str(args.world_id))) as server:
            LOG.info("Experimental observer listening on loopback port %s", server.server_port)
            server.serve_forever()
        return 0
    except KeyboardInterrupt:
        return 0
    except (OSError, ValueError):
        LOG.exception("Local observer failed")
        return 1


if __name__ == "__main__":
    logging.basicConfig(level=logging.INFO)
    raise SystemExit(main())
