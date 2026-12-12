# Smart Route Finder

Smart Route Finder loads a small road network from CSV files and finds routes between places.
It offers distance, estimated-time, fewest-road, alternative-route, and multi-stop searches.
Roads and places can be temporarily blocked while the program is running.
The project also includes a graph generator, a benchmark tool, and unit tests.

## Build and run

Install a C++17 compiler and CMake, then run these commands from the project directory:

```text
cmake -S . -B build
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

Run the program from the project directory so its relative `data/` paths resolve:

```text
Linux/macOS: ./build/smart_route_finder
Windows (Visual Studio): .\build\Release\smart_route_finder.exe
Windows (MinGW or Ninja): .\build\smart_route_finder.exe
```

The menu starts by loading `data/nodes.csv` and `data/edges.csv`. Place names are matched
case-insensitively; a place id can also be entered. To generate a test graph and compare
the route algorithms, run:

```text
build/graph_generator 100000 generated_nodes.csv generated_edges.csv
build/route_benchmark generated_nodes.csv generated_edges.csv 100
```

On Windows, use `.\build\graph_generator.exe` and `.\build\route_benchmark.exe`.
The generator uses a fixed seed, so the same node count produces the same graph.

## UI/UX design

The UI/UX for this project is the experience of using its command-line interface:
there is no graphical interface. The menu is designed to make the available
actions easy to scan, the prompts guide each task one step at a time, and the
results keep the important route details together.

| UI/UX principle | How it works in the application |
| --- | --- |
| **Easy to scan** | Numbered menu options use short, task-focused labels; `0` always exits. |
| **Flexible input** | Route prompts accept an exact place name or its id. Place search accepts partial names without case sensitivity. |
| **Guided interaction** | A route query asks for the start, destination, and optimization preference in order. |
| **Useful results** | Route output puts the named path, distance, estimated travel time, and relevant search details together. |
| **Recoverable actions** | The menu returns after each task. Roads and places can be unblocked again without restarting. |
| **Clear feedback** | Invalid menu choices, unknown places, and unavailable routes produce explanatory messages. |

### Typical route-search flow

1. Choose **Shortest route with Dijkstra** or **Shortest route with A***.
2. Enter a start and destination by name or id.
3. Choose whether to optimize distance or estimated travel time.
4. Review the route and its distance and time estimate, then return to the menu.

### Screenshots

The screenshots show real runs of the console application and make its interaction
flow easier to understand at a glance.

#### Menu and place search

The numbered menu keeps the main features visible. The search option can list
places or find matches from a partial name.

![Smart Route Finder menu and initial place search](docs/screenshots/menu-and-place-search.png)

#### Place directory

The directory shows the sample places with ids, which can be entered directly
when choosing route endpoints.

![Smart Route Finder place directory](docs/screenshots/place-directory.png)

#### Shortest route

This travel-time query finds a route from Sangamner (id 8) to Rahuri (id 17).
The result shows the chosen path, distance, estimated travel time, and number
of nodes visited.

![Dijkstra route from Sangamner to Rahuri](docs/screenshots/dijkstra-route.png)

#### Alternative route

The alternative-route result demonstrates how a different route is presented
after the program temporarily blocks roads on the best path and compares
alternatives.

![Alternative route from Sangamner to Rahuri](docs/screenshots/alternative-route.png)

## Sample session

Excerpt from an actual run using the included sample data (menu prompts omitted):

```text
Loaded 25 places and 37 roads.
Route: Pune -> Chakan -> Rajgurunagar -> Manchar -> Narayangaon -> Akole -> Sangamner -> Nashik
Distance: 249 km
Estimated travel time: 4 h 22 min
Nodes visited: 21
```

All distances are approximate and should be checked against Google Maps before use.
Estimated travel time divides each road's distance by its listed speed limit; it does not
account for traffic, stops, or changing conditions.

## Algorithms

| Algorithm | Purpose | Time complexity |
| --- | --- | --- |
| Dijkstra | Shortest route by distance or estimated travel time | `O((V + E) log V)` |
| A* | Shortest route using a haversine lower-bound heuristic | `O((V + E) log V)` worst case |
| BFS | Route using the fewest roads | `O(V + E)` |
| Bitmask dynamic programming | Best order for up to 12 destinations | `O(n^2 * 2^n)` for the DP |

`V` is the number of places, `E` the number of roads, and `n` the number of destinations.
The trip planner first calculates shortest paths between its selected places, then applies
the bitmask DP to choose their visiting order. The A* time heuristic divides straight-line
distance by the fastest speed limit in the loaded graph.

## Benchmark

Measured on this machine with a Release build: Windows 11 Home Single Language,
12th Gen Intel Core i5-12450HX. The generator and the benchmark both used seed `20261211`.
The generated graph had 100,000 places and 219,365 roads; results average 100 random
start/destination queries. Each query also verified that Dijkstra and A* returned the
same distance.

| Algorithm | Average time | Average nodes visited |
| --- | ---: | ---: |
| Dijkstra | 24,656.5 microseconds | 52,556 |
| A* | 10,017.1 microseconds | 14,227.2 |

These are measurements from this machine and build, not performance guarantees.

## Project structure

```text
data/          Sample places and roads in CSV format
src/           Menu, graph loading, and route algorithms
tests/         Plain-assert unit tests run by CTest
tools/         Reproducible graph generator and benchmark executable
CMakeLists.txt C++17 build and test configuration
NOTES.md       Algorithm explanations and interview practice
```

## Limitations

- Road distances are approximate; check them against Google Maps.
- Travel-time estimates use static speed limits and do not include live traffic.
- The road network and block/unblock changes are in-memory only.
- The multi-stop trip planner supports at most 12 destinations.
- The CSV reader expects the documented headers and unquoted, comma-separated fields.

## Possible improvements

- Replace approximate road lengths with verified measurements.
- Allow the input CSV paths to be selected when starting the program.
- Add more tests for larger files and unusual CSV input.
