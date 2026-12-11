#ifndef SMART_ROUTE_FINDER_UTILS_H
#define SMART_ROUTE_FINDER_UTILS_H

#include "algorithms.h"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <limits>
#include <sstream>

namespace routefinder {

inline double haversineKm(const Node& first, const Node& second)
{
    constexpr double earthRadiusKm = 6371.0;
    constexpr double degreesToRadians = 3.14159265358979323846 / 180.0;
    const double firstLatitude = first.latitude * degreesToRadians;
    const double secondLatitude = second.latitude * degreesToRadians;
    const double latitudeDifference =
        (second.latitude - first.latitude) * degreesToRadians;
    const double longitudeDifference =
        (second.longitude - first.longitude) * degreesToRadians;
    const double latitudeTerm = std::sin(latitudeDifference / 2.0);
    const double longitudeTerm = std::sin(longitudeDifference / 2.0);
    const double haversine =
        latitudeTerm * latitudeTerm +
        std::cos(firstLatitude) * std::cos(secondLatitude) *
            longitudeTerm * longitudeTerm;
    return 2.0 * earthRadiusKm *
           std::asin(std::sqrt(std::min(1.0, haversine)));
}

inline double edgeTravelTimeHours(const Edge& edge)
{
    return edge.distanceKm / edge.speedLimitKmph;
}

inline double edgeWeight(const Edge& edge, WeightMode mode)
{
    return mode == WeightMode::Distance ? edge.distanceKm
                                         : edgeTravelTimeHours(edge);
}

inline RouteResult makeRouteResult(
    const Graph& graph, std::size_t startIndex, std::size_t endIndex,
    const std::vector<std::size_t>& parent,
    const std::vector<std::size_t>& parentEdge, std::size_t visitedNodes)
{
    RouteResult result;
    const std::size_t missing = graph.nodes().size();
    if (startIndex >= missing || endIndex >= missing) {
        return result;
    }

    std::vector<std::size_t> reverseIndices;
    std::size_t current = endIndex;
    reverseIndices.push_back(current);
    while (current != startIndex) {
        if (parent[current] == missing) {
            return result;
        }
        current = parent[current];
        reverseIndices.push_back(current);
    }

    result.found = true;
    result.visitedNodes = visitedNodes;
    for (auto position = reverseIndices.rbegin();
         position != reverseIndices.rend(); ++position) {
        result.path.push_back(graph.idAt(*position));
    }
    for (std::size_t index = reverseIndices.size() - 1; index > 0; --index) {
        const std::size_t edgeId = parentEdge[reverseIndices[index - 1]];
        const Edge* edge = graph.edgeById(edgeId);
        if (edge != nullptr) {
            result.edgePath.push_back(edgeId);
            result.totalDistanceKm += edge->distanceKm;
            result.totalTimeHours += edgeTravelTimeHours(*edge);
        }
    }
    return result;
}

inline std::string formatHours(double hours)
{
    const long long totalMinutes = static_cast<long long>(hours * 60.0 + 0.5);
    std::ostringstream output;
    output << totalMinutes / 60 << " h " << totalMinutes % 60 << " min";
    return output.str();
}

}

#endif
