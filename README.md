# Smart Route Finder

<div align="center">
  <img src="docs/banner.svg" alt="Smart Route Finder banner" width="800">

  <p><strong>Shortest routes on a road network using graph algorithms</strong></p>

  <p>
    <img src="https://img.shields.io/badge/C%2B%2B-17-1f5a78" alt="C++17">
    <img src="https://img.shields.io/badge/CMake-3.16%2B-064f8c" alt="CMake 3.16 plus">
    <img src="https://img.shields.io/badge/tests-passing-2f9e44" alt="Tests passing">
    <img src="https://img.shields.io/badge/license-MIT-blue" alt="MIT license">
    <img src="https://img.shields.io/badge/platform-Linux%20%7C%20macOS%20%7C%20Windows-5b6472" alt="Linux macOS and Windows">
  </p>
</div>

**[Features](#features) · [Quick Start](#quick-start) · [How It Works](#how-it-works) · [Benchmarks](#benchmarks) · [Project Structure](#project-structure)**

---

## Overview

Smart Route Finder is a C++17 command-line application for finding routes in a sample road network loaded from CSV. It supports shortest-distance and travel-time routes, fewest-road routes, alternative paths, road and place blocking, and multi-stop trips.

The project demonstrates graph algorithms, priority queues, CSV data loading, and dynamic programming with a small, interactive menu.

<div align="center">
  <img src="docs/route-map.svg" alt="Map of the included places and the real Sangamner to Pune shortest route" width="800">
</div>

---

## Features

| Feature | What it does |
|---|---|
| Dijkstra | Finds the lowest-cost route by road distance or estimated travel time. |
| A* | Uses a haversine lower-bound heuristic to guide the Dijkstra-style search. |
| BFS | Finds the route with the fewest road segments. |
| Blocking | Temporarily blocks or unblocks places and roads in memory. |
| Alternative route | Blocks roads from the best route and returns the best different result. |
| Multi-stop trip | Uses shortest-path precomputation and bitmask DP for up to 8 stops. |
| Compare mode | Runs Dijkstra and A* for the same query and reports route, time, and nodes visited. |
| Graph generator | Creates reproducible test graphs with a fixed seed. |
| Benchmark tool | Measures average route time and nodes visited over random queries. |
| Unit tests | Uses plain assertions and CTest across routing, CSV, and blocking cases. |

---

## Quick Start

### Prerequisites

- A C++17 compiler
- CMake 3.16 or newer
- Ninja or Visual Studio, when available

### 1. Clone

```bash
git clone https://github.com/rutuja-codes-ux/Smart-Route-Finder.git
cd Smart-Route-Finder
```

### 2. Configure and build

| OS | Configure | Build |
|---|---|---|
| Linux/macOS | `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release` | `cmake --build build --config Release` |
| Windows Visual Studio | `cmake -S . -B build` | `cmake --build build --config Release` |
| Windows MinGW/Ninja | `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release` | `cmake --build build --config Release` |

### 3. Test

```bash
ctest --test-dir build -C Release --output-on-failure
```

### 4. Run

Run from the project directory because `data/nodes.csv` and `data/edges.csv` are resolved by relative path.

| OS | Command |
|---|---|
| Linux/macOS | `./build/smart_route_finder` |
| Windows Visual Studio | `.\build\Release\smart_route_finder.exe` |
| Windows MinGW/Ninja | `.\build\smart_route_finder.exe` |

To generate and benchmark a graph:

```bash
# Linux/macOS
./build/graph_generator 100000 generated_nodes.csv generated_edges.csv
./build/route_benchmark generated_nodes.csv generated_edges.csv 100

# Windows
.\build\graph_generator.exe 100000 generated_nodes.csv generated_edges.csv
.\build\route_benchmark.exe generated_nodes.csv generated_edges.csv 100
```

The generator uses fixed seed `20261211`.

---

## Sample Session

The image is generated from actual menu output for the Sangamner-to-Pune Dijkstra query.

<div align="center">
  <img src="docs/terminal-session.svg" alt="Captured terminal session for a Sangamner to Pune shortest route" width="800">
</div>

<details>
<summary>View the captured route output</summary>

```text
Loaded 25 places and 37 roads.
Route: Sangamner -> Akole -> Narayangaon -> Manchar -> Rajgurunagar -> Chakan -> Pune
Distance: 171 km
Estimated travel time: 3 h 4 min
Nodes visited: 23
```

</details>

---

## How It Works

| Algorithm | Use | Time complexity | Space |
|---|---|---|---|
| Dijkstra | Minimum distance or travel time | `O((V + E) log V)` | `O(V + E)` |
| A* | Minimum distance or travel time, directed by a heuristic | `O((V + E) log V)` worst case | `O(V + E)` |
| BFS | Fewest road segments | `O(V + E)` | `O(V)` |
| Bitmask dynamic programming | Visiting-order trip plan | `O(n^2 × 2^n)` | `O(n × 2^n)` |

**Dijkstra** maintains the lowest known cost for every place and uses a priority queue to process the next lowest-cost place.

**A*** adds a remaining-cost estimate to the cost-so-far. It uses haversine straight-line distance for distance mode and divides that distance by the graph's maximum speed for time mode.

**BFS** explores the graph in road-count layers, first finding the route with the fewest road segments.

**Multi-stop trip** computes shortest paths between selected places, stores a bitmask state for visited stops, and reconstructs the least-cost order.

```mermaid
flowchart LR
    A[Load nodes.csv and edges.csv] --> B[Build places and adjacency list]
    B --> C[Select menu algorithm]
    C --> D[Dijkstra / A* / BFS / Trip DP]
    D --> E[Print route, cost, and visited data]
```

```mermaid
flowchart LR
    N[nodes.csv] --> NF[id]
    N --> NN[name]
    N --> NL[latitude]
    N --> NO[longitude]
    E[edges.csv] --> EF[from]
    E --> ET[to]
    E --> ED[distance_km]
    E --> ES[speed_limit_kmph]
    E --> EW[one_way]
    NF --> G[Graph place vector]
    NN --> G
    NL --> G
    NO --> G
    EF --> H[Graph edge vector]
    ET --> H
    ED --> H
    ES --> H
    EW --> H
    G --> I[Adjacency list]
    H --> I
```

---

## Benchmarks

The benchmark used a 100,000-place generated graph and 100 random, unique start/destination queries. It verified that Dijkstra and A* return the same distance for every query.

| Graph size | Queries | Algorithm | Average time | Average nodes visited | Result |
|---|---:|---|---:|---:|---|
| 100,000 places, 219,365 roads | 100 | Dijkstra | 81,265.6 µs | 52,556 | baseline |
| 100,000 places, 219,365 roads | 100 | A* | 33,262.3 µs | 14,227.2 | 2.44x lower average time |

A* visited 3.69x fewer nodes on this run.

<div align="center">
  <img src="docs/dijkstra-vs-astar.svg" alt="Bar chart comparing real Dijkstra and A-star benchmark time and nodes visited" width="800">
</div>

**Machine and build**

- Microsoft Windows 11 Home Single Language
- 12th Gen Intel(R) Core(TM) i5-12450HX
- GNU C++ 16.2.0
- CMake with Ninja
- Release build
- Compiler flags: `-O3 -DNDEBUG -Wall -Wextra -Wpedantic`
- Benchmark seed: `20261211`

**Reproduce**

```bash
cmake -S . -B build-validation -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-validation --config Release
./build-validation/graph_generator 100000 generated_nodes.csv generated_edges.csv
./build-validation/route_benchmark generated_nodes.csv generated_edges.csv 100
```

On Windows, add `.exe` to the executable names and run them as shown in Quick Start.

A* is most useful when the destination and graph geometry give the heuristic clear direction. It may help less in graphs with irregular road costs or when the heuristic offers little guidance.

---

## Data

The included sample uses 25 named places and 37 roads. The files contain a small road network for Maharashtra and nearby places; the route labels and coordinates are illustrative rather than a navigation service.

Distances and travel times are approximate. The application does not account for traffic, closures, fuel stops, or changes in road conditions.

### `data/nodes.csv`

| Column | Meaning |
|---|---|
| `id` | Integer place identifier used by the menu and CSV edges. |
| `name` | Place name, matched exactly for route prompts and partially for search. |
| `latitude` | Place latitude in decimal degrees. |
| `longitude` | Place longitude in decimal degrees. |

### `data/edges.csv`

| Column | Meaning |
|---|---|
| `from` | Starting place id. |
| `to` | Destination place id. |
| `distance_km` | Road distance in kilometres. |
| `speed_limit_kmph` | Static speed limit used for travel-time estimates. |
| `one_way` | `1` for one-way; `0` for a bidirectional road. |

---

## Testing

The test executable uses plain C++ assertions and is registered with CTest. The suite covers:

- Known shortest routes and travel-time costs
- Disconnected graphs and one-way roads
- Blocked places and roads
- Alternative-route behavior
- BFS fewest-road routes
- Multi-stop bitmask dynamic programming
- Random Dijkstra/A* distance and time comparisons
- Malformed CSV, duplicate data, invalid values, and name search

```bash
ctest --test-dir build -C Release --output-on-failure
```

Real result: **1/1 CTest test passed**. The `route_tests` executable printed `All route finder tests passed.` in 0.05 seconds for the verification run.

---

## Project Structure

```text
Smart-Route-Finder/
├── CMakeLists.txt                  # C++17 targets, warnings, and CTest registration
├── LICENSE                         # MIT license for Rutuja Jadhav
├── README.md                       # Project overview and usage
├── data/
│   ├── nodes.csv                   # Place ids, names, latitude, and longitude
│   └── edges.csv                   # Road endpoints, distance, speed, and direction
├── docs/
│   ├── banner.svg                  # Project banner
│   ├── route-map.svg               # Real Sangamner-to-Pune route map
│   ├── terminal-session.svg        # Captured console route session
│   └── dijkstra-vs-astar.svg       # Benchmark comparison chart
├── src/
│   ├── main.cpp                    # Menu and console interaction
│   ├── graph.cpp / graph.h         # CSV loading and adjacency-list graph
│   ├── dijkstra.cpp / astar.cpp    # Shortest-route algorithms
│   ├── bfs.cpp                     # Fewest-road route search
│   ├── alternative.cpp             # Alternative-route search
│   ├── tsp.cpp                     # Multi-stop bitmask DP
│   ├── algorithms.h                # Shared route result types
│   └── utils.h                     # Haversine and route formatting helpers
├── tests/
│   └── test_routes.cpp             # Plain-assert routing and CSV tests
└── tools/
    ├── benchmark.cpp                # Dijkstra/A* benchmark executable
    ├── generate_graph.cpp           # Reproducible graph generator
    ├── make_banner.py               # Generates the project banner
    ├── make_map.py                  # Generates the route map from CSV data
    ├── make_benchmark_chart.py      # Generates the benchmark chart
    └── make_terminal.py             # Builds terminal SVG from captured output
```

---

## Design Decisions

- An **adjacency list** fits the sparse road network better than a place-by-place matrix.
- A **priority queue** makes Dijkstra and A* select their next lowest-cost place efficiently.
- The A* heuristic uses the haversine distance and is admissible because straight-line distance cannot exceed road distance.
- The multi-stop planner is capped at 12 destinations in the implementation; the menu accepts 3–8 places for a simpler interactive flow.
- Blocking changes each place or edge's in-memory state, so route searches skip it without modifying the CSV graph.

---

## Limitations and Future Improvements

**Limitations**

- The graph is static and is loaded from local CSV files.
- It has no live traffic or road-condition data.
- Road distances and place coordinates are approximate.
- Travel times use a fixed speed per road and ignore stops.
- The route is available only through a command-line interface.
- CSV names and fields have no quoted-comma support.

**Possible improvements**

- Add verified road measurements and more complete place data.
- Add optional custom CSV paths and validation reports.
- Add live traffic through a clearly marked external data source.
- Add a graphical or web interface.
- Add cross-platform CI and larger randomized test coverage.

---

## Author

Created by **Rutuja Jadhav**.

- GitHub: [rutuja-codes-ux](https://github.com/rutuja-codes-ux)

## License

MIT License. Copyright (c) 2026 Rutuja Jadhav.
