#ifndef SMART_ROUTE_FINDER_ALGORITHMS_H
#define SMART_ROUTE_FINDER_ALGORITHMS_H

#include "graph.h"

#include <vector>

namespace routefinder {

enum class WeightMode {
    Distance,
    TravelTime
};

struct RouteResult {
    bool found = false;
    std::vector<int> path;
    std::vector<std::size_t> edgePath;
    double totalDistanceKm = 0.0;
    double totalTimeHours = 0.0;
    std::size_t visitedNodes = 0;
};

struct TripResult {
    bool found = false;
    std::vector<int> path;
    std::vector<int> visitOrder;
    double totalDistanceKm = 0.0;
    double totalTimeHours = 0.0;
};

RouteResult dijkstra(const Graph& graph, int startId, int endId,
                     WeightMode mode);
RouteResult aStar(const Graph& graph, int startId, int endId, WeightMode mode);
RouteResult breadthFirstSearch(const Graph& graph, int startId, int endId);
RouteResult alternativeRoute(Graph& graph, int startId, int endId,
                             WeightMode mode);
TripResult shortestMultiStopTrip(const Graph& graph, int startId,
                                 const std::vector<int>& stopIds);

}

#endif
