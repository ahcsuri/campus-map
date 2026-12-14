"""Local static site and a small bridge to the C++ executable. Python 3.9+."""
import argparse
import json
import os
import subprocess
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
from urllib.parse import parse_qs, urlsplit

ROOT = Path(__file__).resolve().parent
CAMPUS = json.loads((ROOT / "data/campus.json").read_text(encoding="utf-8"))
PLACES = {place["vertex"] for place in CAMPUS["places"]}
FILES = {
    "/": ("web/index.html", "text/html"),
    "/app.js": ("web/app.js", "text/javascript"),
    "/map.js": ("web/map.js", "text/javascript"),
    "/style.css": ("web/style.css", "text/css"),
    "/campus.json": ("data/campus.json", "application/json"),
    "/map.json": ("data/map.json", "application/json"),
}


# Look for the compiled program in either build folder.
def executable(name):
    binary = name + (".exe" if os.name == "nt" else "")
    for folder in ["build", "build/Release"]:
        path = ROOT / folder / binary
        if path.is_file():
            return path
    raise FileNotFoundError("Build the C++ project first. See README.md.")


# Filter the walkways once so both C++ searches get the same graph.
def route(start, goal, avoid_steps=False, closed=()):
    if start not in PLACES or goal not in PLACES:
        raise ValueError("Unknown campus location")
    edges = CAMPUS["edges"]
    if any(i < 0 or i >= len(edges) for i in closed):
        raise ValueError("Unknown walkway")
    rows = [f"{a} {b} {cm}\n" for i, (a, b, cm, steps) in enumerate(edges)
            if i not in closed and not (steps and avoid_steps)]
    header = f"{len(CAMPUS['points'])} {len(rows)} {start} {goal}\n"
    run = subprocess.run([executable("route")], input=header + "".join(rows),
                         capture_output=True, text=True, check=True, timeout=10)
    return json.loads(run.stdout)


class Handler(BaseHTTPRequestHandler):
    def send_data(self, content, mime, status=200):
        self.send_response(status)
        self.send_header("Content-Type", mime + "; charset=utf-8")
        self.send_header("Content-Length", str(len(content)))
        self.send_header("Cache-Control", "no-store")
        self.end_headers()
        self.wfile.write(content)

    # Serve a map file or handle a request for directions.
    def do_GET(self):
        url = urlsplit(self.path)
        if url.path in FILES:
            path, mime = FILES[url.path]
            self.send_data((ROOT / path).read_bytes(), mime)
        elif url.path == "/route":
            try:
                args = parse_qs(url.query, max_num_fields=4)
                result = route(int(args["start"][0]), int(args["goal"][0]),
                               args.get("stairs") == ["avoid"],
                               set(map(int, args["closed"][0].split(","))) if "closed" in args else set())
                self.send_data(json.dumps(result).encode(), "application/json")
            except (KeyError, ValueError):
                self.send_error(400, "Invalid route settings")
            except (OSError, subprocess.SubprocessError) as error:
                self.log_error("%s", error)
                self.send_error(500, "Check the C++ build")
        else:
            self.send_error(404)


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", type=int, default=8123)
    parser.add_argument("--open", action="store_true")
    args = parser.parse_args()
    executable("route")
    with ThreadingHTTPServer(("127.0.0.1", args.port), Handler) as server:
        address = f"http://127.0.0.1:{server.server_port}/"
        print(f"Rhody Routes is running at {address}  (Ctrl+C to stop)", flush=True)
        if args.open:
            import webbrowser
            webbrowser.open(address)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
