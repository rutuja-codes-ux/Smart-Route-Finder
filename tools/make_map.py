import csv
import heapq
import math
from pathlib import Path


root = Path(__file__).resolve().parents[1]
nodes_path = root / "data" / "nodes.csv"
edges_path = root / "data" / "edges.csv"
output = root / "docs" / "route-map.svg"

nodes = {}
edges = []
with nodes_path.open(newline="", encoding="utf-8") as handle:
    for row in csv.DictReader(handle):
        nodes[int(row["id"])] = {
            "name": row["name"],
            "lat": float(row["latitude"]),
            "lon": float(row["longitude"]),
        }

adjacent = {node_id: [] for node_id in nodes}
with edges_path.open(newline="", encoding="utf-8") as handle:
    for row in csv.DictReader(handle):
        edge = (
            int(row["from"]),
            int(row["to"]),
            float(row["distance_km"]),
            int(row["one_way"]),
        )
        edges.append(edge)
        adjacent[edge[0]].append((edge[1], edge[2]))
        if not edge[3]:
            adjacent[edge[1]].append((edge[0], edge[2]))


def dijkstra(start, finish):
    distances = {node_id: math.inf for node_id in nodes}
    parent = {}
    distances[start] = 0.0
    queue = [(0.0, start)]
    while queue:
        distance, node_id = heapq.heappop(queue)
        if distance != distances[node_id]:
            continue
        if node_id == finish:
            break
        for next_id, edge_distance in adjacent[node_id]:
            candidate = distance + edge_distance
            if candidate < distances[next_id]:
                distances[next_id] = candidate
                parent[next_id] = node_id
                heapq.heappush(queue, (candidate, next_id))
    if finish not in parent and start != finish:
        return []
    route = [finish]
    while route[-1] != start:
        route.append(parent[route[-1]])
    route.reverse()
    return route


start = next(node_id for node_id, node in nodes.items() if node["name"] == "Sangamner")
finish = next(node_id for node_id, node in nodes.items() if node["name"] == "Pune")
route = dijkstra(start, finish)

left, right = 55, 745
top, bottom = 40, 420
latitudes = [node["lat"] for node in nodes.values()]
longitudes = [node["lon"] for node in nodes.values()]
min_lat, max_lat = min(latitudes), max(latitudes)
min_lon, max_lon = min(longitudes), max(longitudes)


def position(node_id):
    node = nodes[node_id]
    x = left + (node["lon"] - min_lon) / (max_lon - min_lon) * (right - left)
    y = bottom - (node["lat"] - min_lat) / (max_lat - min_lat) * (bottom - top)
    return x, y


edge_lines = []
for from_id, to_id, _, _ in edges:
    x1, y1 = position(from_id)
    x2, y2 = position(to_id)
    edge_lines.append(
        f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" '
        'stroke="#8da2b4" stroke-width="2" opacity="0.75"/>'
    )

route_lines = []
for from_id, to_id in zip(route, route[1:]):
    x1, y1 = position(from_id)
    x2, y2 = position(to_id)
    route_lines.append(
        f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" '
        'stroke="#ff7a45" stroke-width="7" stroke-linecap="round"/>'
    )

labels = []
for node_id, node in nodes.items():
    x, y = position(node_id)
    if node_id in route:
        labels.append(
            f'<circle cx="{x:.1f}" cy="{y:.1f}" r="7" fill="#ff7a45" '
            'stroke="#ffffff" stroke-width="2"/>'
        )
    else:
        labels.append(
            f'<circle cx="{x:.1f}" cy="{y:.1f}" r="3.5" fill="#36566f"/>'
        )
    if node_id in route or len(node["name"]) <= 8:
        dx = 7
        dy = -7
        if node_id == finish:
            dx = -5
            dy = 18
        labels.append(
            f'<text x="{x + dx:.1f}" y="{y + dy:.1f}" fill="#dceaf3" '
            'font-family="Segoe UI,Arial,sans-serif" font-size="11">'
            f'{node["name"]}</text>'
        )

route_names = " -> ".join(nodes[node_id]["name"] for node_id in route)
svg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="800" height="500" viewBox="0 0 800 500">
  <rect width="800" height="500" rx="14" fill="#111b27"/>
  <text x="40" y="32" fill="#ffffff" font-family="Segoe UI,Arial,sans-serif" font-size="20" font-weight="700">Real shortest route: Sangamner to Pune</text>
  {''.join(edge_lines)}
  {''.join(route_lines)}
  {''.join(labels)}
  <rect x="40" y="445" width="720" height="38" rx="8" fill="#1b2a38"/>
  <text x="55" y="469" fill="#dceaf3" font-family="Segoe UI,Arial,sans-serif" font-size="13">{route_names}</text>
</svg>
'''
output.write_text(svg, encoding="utf-8")
print(route_names)
