# Smart Route Finder notes

## How the algorithms work

### Dijkstra

Each place has a best-known cost from the starting place. A priority queue always
selects the unsettled place with the smallest cost. The algorithm checks its roads
and updates neighboring costs when it finds a cheaper route. The cost is either
kilometres or distance divided by the road's speed limit. Parent links are kept so
the chosen route can be reconstructed at the end.

### A*

A* uses the same road-cost updates as Dijkstra, but prioritizes a place by
`cost so far + estimated cost remaining`. The estimate is the straight-line
haversine distance to the destination. For a time search, that distance is divided
by the fastest speed limit in the graph. Those estimates cannot be greater than
the remaining road cost, so they do not make A* skip a better route.

### BFS

BFS explores places in layers: first places one road away, then two roads away,
and so on. The first time it reaches the destination, the route uses the fewest
roads. It does not try to minimize kilometres or travel time.

### Alternative route

The program first finds the best route. It blocks each road on that route in turn,
runs Dijkstra again, and keeps the best reachable route among those trials. The
chosen result therefore differs by at least one road from the original route.

### Multi-stop trip (bitmask DP)

The program calculates shortest-distance paths between the start and every
selected destination. A bitmask records which destinations have already been
visited; a table stores the cheapest cost to reach each possible last destination
for that visited set. The table grows by adding one unvisited destination at a
time. It then rebuilds the order and joins the saved route segments. The
destination count is capped because the number of bitmask states doubles for
every extra destination.

## Likely interview questions

1. **How is the road network stored?**  
   Places are stored in a vector and mapped from integer ids to vector positions.
   An adjacency list stores each outgoing road for fast neighbor traversal.

2. **Why use an adjacency list?**  
   Road networks are sparse: each place connects to only a few others. An
   adjacency list stores those roads without reserving space for every possible
   place-to-place pair.

3. **What does Dijkstra optimize here?**  
   It minimizes either total road distance or the sum of distance divided by
   speed limit, depending on the selected weight.

4. **Why does Dijkstra use a priority queue?**  
   It efficiently selects the unprocessed place with the smallest current cost.

5. **How is A* different from Dijkstra?**  
   A* also considers an estimate of the remaining cost to the destination,
   which can reduce how much of the graph it explores.

6. **Why is the A* heuristic admissible?**  
   A straight-line distance cannot exceed the distance along roads. For travel
   time, dividing that lower-bound distance by the graph's maximum speed still
   cannot overestimate the remaining time.

7. **When would BFS be useful?**  
   When the goal is the route with the fewest road segments, rather than the
   shortest distance or estimated time.

8. **How are one-way roads represented?**  
   A two-way road adds an adjacency entry in both directions. A one-way road
   adds only the forward entry.

9. **What happens when a road is blocked?**  
   Its stored edge is marked blocked, and route searches ignore it. The road
   can be enabled again without rebuilding the graph.

10. **How does blocking a place work?**  
    The place is marked blocked. Searches do not enter it, and they reject a
    blocked start or destination.

11. **How does the trip planner choose a visit order?**  
    Its DP state is a visited-destinations bitmask plus the last destination.
    It records the cheapest way to reach that state.

12. **Why is the trip planner limited to 12 destinations?**  
    A bitmask DP needs `2^n` visited-set states. Memory and work grow quickly
    as destinations are added.

13. **Does the alternative route find every possible second-best route?**  
    It checks alternatives formed by blocking each road on the single best
    route. It returns the best of those trials, not every possible distinct
    route in the graph.

14. **How is estimated travel time calculated?**  
    For each road, the program divides its distance by its speed limit and sums
    those times. It does not model traffic or stops.

15. **How did you test the algorithms?**  
    Plain-assert CTest cases cover small known routes, one-way and disconnected
    graphs, blocked items, BFS, the trip DP, CSV errors, and 200 random
    Dijkstra/A* comparisons.
