import re
import sys
from pathlib import Path


root = Path(__file__).resolve().parents[1]
benchmark_output = Path(sys.argv[1]) if len(sys.argv) > 1 else root / "benchmark-output.txt"
text = benchmark_output.read_text(encoding="utf-8")

nodes = int(re.search(r"Nodes:\s*(\d+)", text).group(1))
roads = int(re.search(r"Roads:\s*(\d+)", text).group(1))
queries = int(re.search(r"Queries:\s*(\d+)", text).group(1))
d_time = float(re.search(r"Dijkstra average:\s*([\d.]+)", text).group(1))
a_time = float(re.search(r"A\* average:\s*([\d.]+)", text).group(1))
d_nodes = float(re.search(r"Dijkstra average:\s*[\d.]+\s+microseconds,\s*([\d.]+)", text).group(1))
a_nodes = float(re.search(r"A\* average:\s*[\d.]+\s+microseconds,\s*([\d.]+)", text).group(1))

def fmt(value):
    return f"{value:.1f}" if value < 1000 else f"{value:,.0f}"

svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="800" height="430" viewBox="0 0 800 430">
  <rect width="800" height="430" rx="14" fill="#111b27"/>
  <text x="40" y="38" fill="#ffffff" font-family="Segoe UI,Arial,sans-serif" font-size="20" font-weight="700">Dijkstra vs A* on {nodes:,} places and {roads:,} roads</text>
  <text x="40" y="64" fill="#9fb3c3" font-family="Segoe UI,Arial,sans-serif" font-size="13">{queries} benchmark queries</text>
  <g font-family="Segoe UI,Arial,sans-serif" font-size="14">
    <text x="40" y="105" fill="#dceaf3">Average time (microseconds)</text>
    <rect x="250" y="88" width="{d_time / 200:.1f}" height="26" rx="5" fill="#66a3d2"/>
    <text x="{250 + d_time / 200 + 8:.1f}" y="107" fill="#ffffff">{fmt(d_time)}</text>
    <rect x="250" y="128" width="{a_time / 200:.1f}" height="26" rx="5" fill="#35bfa6"/>
    <text x="{250 + a_time / 200 + 8:.1f}" y="147" fill="#ffffff">{fmt(a_time)}</text>
    <text x="40" y="107" fill="#dceaf3">Dijkstra</text>
    <text x="40" y="147" fill="#dceaf3">A*</text>
    <text x="40" y="210" fill="#dceaf3">Average nodes visited</text>
    <rect x="250" y="193" width="{d_nodes / 160:.1f}" height="26" rx="5" fill="#66a3d2"/>
    <text x="{250 + d_nodes / 160 + 8:.1f}" y="212" fill="#ffffff">{fmt(d_nodes)}</text>
    <rect x="250" y="233" width="{a_nodes / 160:.1f}" height="26" rx="5" fill="#35bfa6"/>
    <text x="{250 + a_nodes / 160 + 8:.1f}" y="252" fill="#ffffff">{fmt(a_nodes)}</text>
    <text x="40" y="212" fill="#dceaf3">Dijkstra</text>
    <text x="40" y="252" fill="#dceaf3">A*</text>
  </g>
  <rect x="40" y="310" width="720" height="82" rx="8" fill="#1b2a38"/>
  <text x="55" y="340" fill="#dceaf3" font-family="Segoe UI,Arial,sans-serif" font-size="14">A* visited {d_nodes/a_nodes:.1f}x fewer nodes and averaged {d_time/a_time:.1f}x less time in this run.</text>
  <text x="55" y="366" fill="#9fb3c3" font-family="Segoe UI,Arial,sans-serif" font-size="12">Release build; fixed seed 20261211; Windows 11; GNU 16.2.0</text>
</svg>
'''
output = root / "docs" / "dijkstra-vs-astar.svg"
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text(svg, encoding="utf-8")
print(output)
