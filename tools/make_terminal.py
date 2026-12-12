import re
import sys
from pathlib import Path


root = Path(__file__).resolve().parents[1]
session_path = Path(sys.argv[1]) if len(sys.argv) > 1 else root / "terminal-session.txt"
text = session_path.read_text(encoding="utf-8")

loaded = re.search(r"Loaded \d+ places and \d+ roads\.", text)
route = re.search(r"Route: ([^\r\n]+)", text)
distance = re.search(r"Distance: ([^\r\n]+)", text)
travel = re.search(r"Estimated travel time: ([^\r\n]+)", text)
visited = re.search(r"Nodes visited: ([^\r\n]+)", text)
if not all((loaded, route, distance, travel, visited)):
    raise SystemExit("The captured session does not contain a complete route result.")

lines = [
    "$ smart_route_finder",
    "Loaded 25 places and 37 roads.",
    "",
    "Choice: 3",
    "Start place name or id: Sangamner",
    "Destination place name or id: Pune",
    "Optimize distance (1) or travel time (2): 1",
    "Route: " + route.group(1),
    "Distance: " + distance.group(1),
    "Estimated travel time: " + travel.group(1),
    "Nodes visited: " + visited.group(1),
]

height = 80 + len(lines) * 25
text_lines = []
for index, line in enumerate(lines):
    escaped = line.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
    text_lines.append(
        f'<text x="28" y="{70 + index * 25}" fill="#d7e2ea" '
        'font-family="Consolas,monospace" font-size="16">'
        f'{escaped}</text>'
    )

svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="800" height="{height}" viewBox="0 0 800 {height}">
  <rect width="800" height="{height}" rx="12" fill="#0d1620"/>
  <circle cx="24" cy="24" r="7" fill="#ff6258"/><circle cx="46" cy="24" r="7" fill="#ffbd2e"/><circle cx="68" cy="24" r="7" fill="#28c840"/>
  {''.join(text_lines)}
</svg>
'''
output = root / "docs" / "terminal-session.svg"
output.write_text(svg, encoding="utf-8")
print(output)
