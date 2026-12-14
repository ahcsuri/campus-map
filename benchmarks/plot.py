"""Run the C++ benchmark, save the CSV and draw a linear chart without dependencies."""
import csv
import math
import os
import subprocess
from pathlib import Path

out = Path(__file__).resolve().parent
binary = "benchmark.exe" if os.name == "nt" else "benchmark"
exe = out.parent / "build" / binary
if (exe.parent / "Release" / binary).exists():
    exe = exe.parent / "Release" / binary
raw = subprocess.check_output([exe], text=True)
print(raw, end="")
(out / "timing.csv").write_text(raw, encoding="utf-8")
rows = list(csv.DictReader(raw.splitlines()))
limit = math.ceil(max(float(row[key]) for row in rows for key in ["scan_us", "heap_us"]) / 5000) * 5
svg = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 600 375" role="img" aria-label="Median search time on square grids">',
       '<rect width="600" height="375" fill="white"/>',
       '<g font-family="Segoe UI, sans-serif" font-size="16" fill="#40526a">',
       '<text x="16" y="28" font-weight="bold">Median time (ms)</text>',
       '<text x="320" y="364" text-anchor="middle">Vertices in grid</text>']
for i in range(6):
    y = 300 - i * 49
    svg += [f'<path d="M56 {y}H566" stroke="#dde5ed"/>',
            f'<text x="42" y="{y+5}" text-anchor="end">{limit*i//5}</text>']
for i in range(5):
    svg.append(f'<text x="{56+i*127.5}" y="328" text-anchor="middle">{i*1024}</text>')
for key, color, name, left in [("scan_us", "#cf531c", "Scan", 305), ("heap_us", "#155dcc", "Heap", 439)]:
    pts = [(56 + int(row["vertices"]) * 510 / 4096, 300 - 245 * float(row[key]) / (1000 * limit))
           for row in rows]
    coords = " ".join(f"{x:.1f},{y:.1f}" for x, y in pts)
    svg += [f'<path d="M{left} 22h30" stroke="{color}" stroke-width="4"/>',
            f'<text x="{left+40}" y="28">{name}</text>',
            f'<polyline points="{coords}" fill="none" stroke="{color}" stroke-width="3"/>']
    for x, y in pts:
        svg.append(f'<circle fill="{color}" cx="{x:.1f}" cy="{y:.1f}" r="4"/>')
svg.append("</g></svg>")
(out / "timing.svg").write_text("\n".join(svg), encoding="utf-8")
