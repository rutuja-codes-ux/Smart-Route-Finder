#include "algorithms.h"

#include <limits>

namespace routefinder {

RouteResult alternativeRoute(Graph& graph, int startId, int endId,
                             WeightMode mode)
{
    const RouteResult bestRoute = dijkstra(graph, startId, endId, mode);
    if (!bestRoute.found) {
        return {};
    }

    RouteResult bestAlternative;
    double bestWeight = std::numeric_limits<double>::infinity();
    for (std::size_t edgeId : bestRoute.edgePath) {
        if (!graph.setEdgeBlocked(edgeId, true)) {
            continue;
        }
        const RouteResult candidate = dijkstra(graph, startId, endId, mode);
        graph.setEdgeBlocked(edgeId, false);
        if (!candidate.found) {
            continue;
        }
        const double candidateWeight =
            mode == WeightMode::Distance ? candidate.totalDistanceKm
                                         : candidate.totalTimeHours;
        if (candidateWeight < bestWeight) {
            bestWeight = candidateWeight;
            bestAlternative = candidate;
        }
    }
    return bestAlternative;
}

}
