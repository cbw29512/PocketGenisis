"""Measure observatory pages in headless Chrome. Skips when Chrome is absent.

The pages are static. This script refuses a horizontal page overflow and writes
screenshots for the widths it is given. It does not start a simulation.
"""
import json
import os
import shutil
import subprocess
import sys
import time
import urllib.request

try:
    import websocket
except ImportError:
    websocket = None


def chrome_path():
    for candidate in ("google-chrome", "google-chrome-stable", "chromium", "chromium-browser"):
        found = shutil.which(candidate)
        if found:
            return found
    return None


def measure(base, widths, out_dir):
    binary = chrome_path()
    if not binary or websocket is None:
        print("SKIP: headless Chrome websocket client is unavailable")
        return 0
    os.makedirs(out_dir, exist_ok=True)
    profile = os.path.join(out_dir, "profile")
    proc = subprocess.Popen(
        [binary, "--headless=new", "--disable-gpu", "--no-sandbox", "--remote-debugging-port=9222",
         f"--user-data-dir={profile}", "about:blank"],
        stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    try:
        version = None
        for _ in range(50):
            try:
                with urllib.request.urlopen("http://127.0.0.1:9222/json/version", timeout=0.2) as response:
                    version = json.load(response)
                    break
            except Exception:
                time.sleep(0.1)
        if not version:
            print("FAIL: Chrome did not open a debugging port")
            return 1
        pages = ("index.html", "timeline.html", "technology.html", "catastrophes.html", "hall.html",
                 "pixels/index.html", "pixels/3.html")
        failures = []
        for width in widths:
            for page in pages:
                target = new_target()
                sock = websocket.create_connection(target["webSocketDebuggerUrl"], timeout=10)
                call = Caller(sock)
                call.send("Page.enable")
                call.send("Network.enable")
                call.send("Network.setCacheDisabled", {"cacheDisabled": True})
                height = 2200
                call.send("Emulation.setDeviceMetricsOverride", {
                    "width": width, "height": height, "deviceScaleFactor": 1, "mobile": width <= 480})
                call.send("Page.navigate", {"url": base + page})
                call.wait("Page.loadEventFired")
                metrics = call.send("Runtime.evaluate", {
                    "returnByValue": True,
                    "expression": """(() => {
                      const root = document.documentElement;
                      const boxes = [];
                      for (const el of document.body.querySelectorAll('*')) {
                        const rect = el.getBoundingClientRect();
                        if (rect.width > 0 && (rect.right > root.clientWidth + 1 || rect.left < -1))
                          boxes.push(el.tagName + (el.className ? '.' + el.className : ''));
                      }
                      return {scroll: root.scrollWidth, client: root.clientWidth, boxes: boxes.slice(0, 8)};
                    })()""",
                })["result"]["value"]
                shot = call.send("Page.captureScreenshot", {"format": "png", "captureBeyondViewport": True})
                name = page.replace("/", "-").replace(".html", "")
                path = os.path.join(out_dir, f"{name}-{width}.png")
                with open(path, "wb") as handle:
                    handle.write(__import__("base64").b64decode(shot["data"]))
                sock.close()
                urllib.request.urlopen(f"http://127.0.0.1:9222/json/close/{target['id']}")
                if metrics["scroll"] > metrics["client"] + 1:
                    failures.append(f"{page} @{width}: {metrics}")
                else:
                    print(f"ok {page} @{width} {metrics['client']}px boxes={len(metrics['boxes'])}")
        if failures:
            print("FAIL")
            print("\n".join(failures))
            return 1
        return 0
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()


def new_target():
    request = urllib.request.Request("http://127.0.0.1:9222/json/new?about:blank", method="PUT")
    with urllib.request.urlopen(request) as response:
        return json.load(response)


class Caller:
    def __init__(self, sock):
        self.sock = sock
        self.seq = 0
        self.events = []

    def send(self, method, params=None):
        self.seq += 1
        number = self.seq
        self.sock.send(json.dumps({"id": number, "method": method, "params": params or {}}))
        while True:
            message = self._read()
            if message.get("id") == number:
                if "error" in message:
                    raise RuntimeError(message["error"])
                return message["result"]
            if "method" in message:
                self.events.append(message)

    def wait(self, method):
        for index, message in enumerate(self.events):
            if message.get("method") == method:
                del self.events[index]
                return message
        while True:
            message = self._read()
            if message.get("method") == method:
                return message
            if "method" in message:
                self.events.append(message)

    def _read(self):
        return json.loads(self.sock.recv())


if __name__ == "__main__":
    sys.exit(measure(sys.argv[1], [int(item) for item in sys.argv[2].split(",")], sys.argv[3]))
