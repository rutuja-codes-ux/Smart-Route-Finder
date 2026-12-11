#include "algorithms.h"
#include "utils.h"

#include <functional>
#include <limits>
#include <queue>

namespace routefinder {

RouteResult dijkstra(const Graph& graph, int startId, int endId,
                     WeightMode mode)
{
    const std::size_t start = graph.indexOf(startId);
    const std::size_t finish = graph.indexOf(endId);
    const std::size_t count = graph.nodes().size();
    if (start == count || finish == count || graph.nodes()[start].blocked ||
        graph.nodes()[finish].blocked) {
        return {};
    }
    if (start == finish) {
        RouteResult result;
        result.found = true;
        result.path.push_back(startId);
        result.visitedNodes = 1;
        return result;
    }

    const double infinity = std::numeric_limits<double>::infinity();
    std::vector<double> distance(count, infinity);
    std::vector<std::size_t> parent(count, count);
    std::vector<std::size_t> parentEdge(count, count);
    std::vector<bool> settled(count, false);
    using QueueItem = std::pair<double, std::size_t>;
    std::priority_queue<QueueItem, std::vector<QueueItem>,
                        std::greater<QueueItem>> frontier;

    distance[start] = 0.0;
    frontier.push({0.0, start});
    std::size_t visitedNodes = 0;

    while (!frontier.empty()) {
        const QueueItem current = frontier.top();
        frontier.pop();
        const std::size_t currentIndex = current.second;
        if (settled[currentIndex] || current.first != distance[currentIndex]) {
            continue;
        }
        settled[currentIndex] = true;
        ++visitedNodes;
        if (currentIndex == finish) {
            break;
        }

        for (const Arc& arc : graph.adjacent(currentIndex)) {
            const Edge* edge = graph.edgeById(arc.edgeIndex);
            const Node& nextNode = graph.nodes()[arc.toIndex];
            if (edge == nullptr || edge->blocked || nextNode.blocked ||
                settled[arc.toIndex]) {
                continue;
            }
            const double candidate =
                distance[currentIndex] + edgeWeight(*edge, mode);
            if (candidate < distance[arc.toIndex]) {
                distance[arc.toIndex] = candidate;
                parent[arc.toIndex] = currentIndex;
                parentEdge[arc.toIndex] = arc.edgeIndex;
                frontier.push({candidate, arc.toIndex});
            }
        }
    }
    return makeRouteResult(graph, start, finish, parent, parentEdge,
                           visitedNodes);
}

}
