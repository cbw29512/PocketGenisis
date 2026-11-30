"""Loopback-only observatory gateway. No USB writes or remote control routes."""
import argparse
import json
import logging
from http.server import BaseHTTPRequestHandler, HTTPServer
from pathlib import Path
from urllib.parse import urlsplit
from uuid import UUID

from website.trial_follower import TrialFollower

LOG = logging.getLogger(__name__)
ROOT = Path(__file__).resolve().parent
ASSETS = {
    "/": ("index.html", "text/html; charset=utf-8"),
    "/index.html": ("index.html", "text/html; charset=utf-8"),
    **{"/" + name: (name, "text/html; charset=utf-8") for name in ("build.html", "support.html", "community.html")},
    "/technical.html": ("technical.html", "text/html; charset=utf-8"),
    "/style.css": ("style.css", "text/css; charset=utf-8"),
    **{"/" + name: (name, "text/javascript; charset=utf-8")
       for name in ("app.mjs", "model.mjs", "cards.mjs", "data.mjs", "follow.mjs", "awards.mjs", "award_cards.mjs", "public_follow.mjs", "lineage.mjs", "tree_view.mjs", "community.mjs")},
}


def handler_for(follower):
    class Handler(BaseHTTPRequestHandler):
        def respond(self, body, mime, code=200):
            self.send_response(code)
            self.send_header("Content-Type", mime)
            self.send_header("Content-Length", str(len(body)))
            self.send_header("Cache-Control", "no-store")
            self.send_header("X-Content-Type-Options", "nosniff")
            self.end_headers()
            self.wfile.write(body)

        def do_GET(self):
            try:
                path = urlsplit(self.path).path
                if path == "/api/trial.json":
                    body = json.dumps(follower.poll()).encode("utf-8")
                    self.respond(body, "application/json")
                elif path in ASSETS:
                    filename, mime = ASSETS[path]
                    self.respond((ROOT / filename).read_bytes(), mime)
                else:
                    self.send_error(404)
            except (BrokenPipeError, ConnectionResetError):
                LOG.info("Browser disconnected")
            except (OSError, ValueError):
                LOG.exception("Observatory read failed")
                self.send_error(503)

    return Handler


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--world-id", required=True, type=UUID)
    parser.add_argument("--port", type=int, default=8080)
    args = parser.parse_args()
    logging.basicConfig(level=logging.INFO)
    try:
        if not args.log.is_file():
            raise ValueError("Serial log does not exist")
        follower = TrialFollower(args.log, args.world_id)
        with HTTPServer(("127.0.0.1", args.port), handler_for(follower)) as server:
            LOG.info("Read-only local observatory: http://127.0.0.1:%s", args.port)
            server.serve_forever()
    except KeyboardInterrupt:
        LOG.info("Observatory stopped; simulation untouched")
    except (OSError, ValueError):
        LOG.exception("Gateway failed")
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
