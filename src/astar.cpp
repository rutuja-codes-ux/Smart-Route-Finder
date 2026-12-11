#include "algorithms.h"
#include "utils.h"

#include <limits>
#include <queue>
#include <tuple>
#include <vector>

namespace routefinder {
namespace {

double heuristic(const Graph& graph, std::size_t nodeIndex,
                 std::size_t finishIndex, WeightMode mode)
{
    const double directDistance =
        haversineKm(graph.nodes()[nodeIndex], graph.nodes()[finishIndex]);
    if (mode == WeightMode::Distance) {
        return directDistance;
    }
    const double maximumSpeed = graph.maximumSpeed();
    return maximumSpeed > 0.0 ? directDistance / maximumSpeed : 0.0;
}

}

RouteResult aStar(const Graph& graph, int startId, int endId, WeightMode mode)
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
    using QueueItem = std::tuple<double, double, std::size_t>;
    std::priority_queue<QueueItem, std::vector<QueueItem>,
                        std::greater<QueueItem>> frontier;

    distance[start] = 0.0;
    frontier.push({heuristic(graph, start, finish, mode), 0.0, start});
    std::size_t visitedNodes = 0;

    while (!frontier.empty()) {
        const QueueItem current = frontier.top();
        frontier.pop();
        const double currentDistance = std::get<1>(current);
        const std::size_t currentIndex = std::get<2>(current);
        if (currentDistance != distance[currentIndex]) {
            continue;
        }
        ++visitedNodes;
        if (currentIndex == finish) {
            break;
        }

        for (const Arc& arc : graph.adjacent(currentIndex)) {
            const Edge* edge = graph.edgeById(arc.edgeIndex);
            const Node& nextNode = graph.nodes()[arc.toIndex];
            if (edge == nullptr || edge->blocked || nextNode.blocked) {
                continue;
            }
            const double candidate =
                currentDistance + edgeWeight(*edge, mode);
            if (candidate < distance[arc.toIndex]) {
                distance[arc.toIndex] = candidate;
                parent[arc.toIndex] = currentIndex;
                parentEdge[arc.toIndex] = arc.edgeIndex;
                const double estimate =
                    candidate + heuristic(graph, arc.toIndex, finish, mode);
                frontier.push({estimate, candidate, arc.toIndex});
            }
        }
    }
    return makeRouteResult(graph, start, finish, parent, parentEdge,
                           visitedNodes);
}

}
