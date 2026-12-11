#include "algorithms.h"
#include "utils.h"

#include <queue>
#include <vector>

namespace routefinder {

RouteResult breadthFirstSearch(const Graph& graph, int startId, int endId)
{
    const std::size_t start = graph.indexOf(startId);
    const std::size_t finish = graph.indexOf(endId);
    const std::size_t count = graph.nodes().size();
    if (start == count || finish == count || graph.nodes()[start].blocked ||
        graph.nodes()[finish].blocked) {
        return {};
    }

    std::vector<std::size_t> parent(count, count);
    std::vector<std::size_t> parentEdge(count, count);
    std::vector<bool> discovered(count, false);
    std::queue<std::size_t> frontier;
    frontier.push(start);
    discovered[start] = true;
    std::size_t visitedNodes = 0;

    while (!frontier.empty()) {
        const std::size_t current = frontier.front();
        frontier.pop();
        ++visitedNodes;
        if (current == finish) {
            break;
        }
        for (const Arc& arc : graph.adjacent(current)) {
            const Edge* edge = graph.edgeById(arc.edgeIndex);
            if (edge == nullptr || edge->blocked ||
                graph.nodes()[arc.toIndex].blocked || discovered[arc.toIndex]) {
                continue;
            }
            discovered[arc.toIndex] = true;
            parent[arc.toIndex] = current;
            parentEdge[arc.toIndex] = arc.edgeIndex;
            frontier.push(arc.toIndex);
        }
    }
    return makeRouteResult(graph, start, finish, parent, parentEdge,
                           visitedNodes);
}

}
