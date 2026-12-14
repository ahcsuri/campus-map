"""Build both map layers from a saved OpenStreetMap API JSON response."""
import json
import math
import sys
from collections import defaultdict
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# OSM way IDs. Order also sets the label priority when the map is zoomed out.
PLACES = {
    30112777: "Memorial Union", 151789329: "Carothers Library",
    142520923: "The Quad", 55244817: "Tyler Hall", 151789344: "Hope Commons",
    40562352: "Chafee Hall", 966637672: "Fascitelli Engineering",
    56660674: "Ryan Center", 30112814: "Green Hall", 30112916: "Ballentine Hall",
    865045251: "Higgins Welcome Center", 142520922: "Roosevelt Hall",
    30343636: "Swan Hall", 30343686: "Quinn Hall", 30112822: "Edwards Hall",
    559546310: "Avedisian Hall", 579051876: "Beaupre Center",
    151789353: "Fascitelli Fitness", 151789836: "Butterfield Dining",
    935067800: "Brookside Hall", 151789337: "Heathman Hall",
    30112879: "Bliss Hall", 30343782: "Lippitt Hall", 30343716: "Ranger Hall",
    30343749: "Davis Hall", 30112845: "East Hall", 30343647: "Washburn Hall",
    40562320: "Woodward Hall", 151789341: "Rodman Hall", 151789343: "White Hall",
    55242919: "Biotech & Life Sciences", 38299871: "Coastal Institute",
    151789324: "Aldrich Hall", 39260880: "Hopkins Hall", 151789335: "Fogarty Hall",
    151789821: "Barlow Hall", 151789822: "Bressler Hall", 151789825: "Garrahy Hall",
    151789829: "Wiley Hall", 231949427: "Hillside Hall", 28866062: "Taft Hall",
    151789325: "Hutchinson Hall", 151789835: "Multicultural Center",
    151789339: "Potter Building", 151789348: "Carlotti Building",
    40553423: "Pastore Lab", 40553424: "Morrill Hall",
}


# Use the OpenStreetMap tags to pick a background layer.
def layer(tags):
    if tags.get("building"):
        return "building"
    if tags.get("natural") == "water":
        return "water"
    if tags.get("natural") in ("wood", "scrub", "shrubbery"):
        return "woods"
    if tags.get("leisure") in ("pitch", "track"):
        return "field"
    if tags.get("landuse") in ("grass", "recreation_ground") or tags.get("leisure") in ("park", "garden"):
        return "lawn"
    if tags.get("amenity") == "parking":
        return "parking"
    if tags.get("highway") == "service":
        return "drive"
    if tags.get("highway") in ("residential", "tertiary", "unclassified", "primary", "busway"):
        return "road"
    if tags.get("highway") == "pedestrian" and tags.get("area") == "yes":
        return "plaza"


# Find the largest group of vertices that can all reach each other.
def largest_component(adj):
    remaining = set(adj)
    best = set()
    while remaining:
        stack = [remaining.pop()]
        found = set(stack)
        while stack:
            for v in adj[stack.pop()]:
                if v in remaining:
                    remaining.remove(v)
                    stack.append(v)
                    found.add(v)
        if len(found) > len(best):
            best = found
    return best


# Split the raw map into a walking graph and shapes for the background.
def convert(elements):
    # Local planar approximation in meters. North is up, as on the screen.
    xy = {e["id"]: ((e["lon"] + 71.54) * 83320, (41.495 - e["lat"]) * 111195)
          for e in elements if e["type"] == "node"}
    ways = {e["id"]: e for e in elements if e["type"] == "way"}
    background = defaultdict(list)
    segments = {}
    adj = defaultdict(set)

    # Only include walkways in the campus area.
    def inside(node):
        x, y = xy[node]
        return 80 < x < 1500 and 300 < y < 1340

    def point(node):
        x, y = xy[node]
        return [round(x, 2), round(y, 2)]

    for way_id, way in ways.items():
        tags = way.get("tags", {})
        nodes = way["nodes"]
        kind = "building" if way_id in (30343636, 935067800) else layer(tags)
        if kind:
            background[kind].append([point(i) for i in nodes])
        road = tags.get("highway")
        if road not in ("footway", "path", "steps", "pedestrian"):
            continue
        if any(tags.get(k) in ("no", "private") for k in ("access", "foot")):
            continue
        for a, b in zip(nodes, nodes[1:]):
            if a == b or not inside(a) or not inside(b):
                continue
            adj[a].add(b)
            adj[b].add(a)
            segments[tuple(sorted((a, b)))] = int(road == "steps")

    keep = largest_component(adj)
    ordered = sorted(keep)
    ids = {node: i for i, node in enumerate(ordered)}
    edges = [[ids[a], ids[b], round(math.dist(xy[a], xy[b]) * 100), steps]
             for (a, b), steps in sorted(segments.items()) if a in keep]
    no_steps = defaultdict(set)
    for (a, b), stairs in segments.items():
        if a in keep and not stairs:
            no_steps[a].add(b)
            no_steps[b].add(a)
    step_free_network = largest_component(no_steps)
    places = []
    for osm_id, name in PLACES.items():
        outline = ways[osm_id]["nodes"]
        xs, ys = zip(*(xy[i] for i in outline))
        center = [(min(xs) + max(xs)) / 2, (min(ys) + max(ys)) / 2]
        # Prefer a path connected to the building outline. Otherwise snap nearby.
        candidates = keep.intersection(outline) if name != "The Quad" else set()
        candidates = candidates.intersection(step_free_network) or candidates
        node = min(candidates or keep, key=lambda i: (math.dist(center, xy[i]), i))
        places.append(dict(name=name, vertex=ids[node], center=list(map(round, center))))
    if len({p["vertex"] for p in places}) != len(places):
        raise ValueError("Two places share a vertex. Review access points.")
    return {"points": [point(i) for i in ordered], "edges": edges, "places": places}, background


if __name__ == "__main__":
    source = json.loads(Path(sys.argv[1]).read_text(encoding="utf-8"))
    campus, layers = convert(source["elements"])
    out = ROOT / "data"
    out.mkdir(exist_ok=True)
    for file, data in [("campus", campus), ("map", layers)]:
        (out / (file + ".json")).write_text(json.dumps(data, separators=(",", ":")) + "\n",
                                            encoding="utf-8")
    print({key: len(items) for key, items in campus.items()})
