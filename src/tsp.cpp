#include "algorithms.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <unordered_set>
#include <vector>

namespace routefinder {

TripResult shortestMultiStopTrip(const Graph& graph, int startId,
                                 const std::vector<int>& stopIds)
{
    TripResult result;
    constexpr std::size_t maximumStops = 12;
    const std::size_t stopCount = stopIds.size();
    if (stopCount == 0 || stopCount > maximumStops ||
        graph.nodeById(startId) == nullptr ||
        graph.nodeById(startId)->blocked) {
        return result;
    }

    std::unordered_set<int> uniqueIds;
    uniqueIds.insert(startId);
    for (int stopId : stopIds) {
        const Node* stop = graph.nodeById(stopId);
        if (stop == nullptr || stop->blocked ||
            !uniqueIds.insert(stopId).second) {
            return result;
        }
    }

    std::vector<int> locations;
    locations.push_back(startId);
    locations.insert(locations.end(), stopIds.begin(), stopIds.end());
    std::vector<std::vector<RouteResult>> legs(
        stopCount + 1, std::vector<RouteResult>(stopCount + 1));
    for (std::size_t from = 0; from <= stopCount; ++from) {
        for (std::size_t to = 0; to <= stopCount; ++to) {
            if (from != to) {
                legs[from][to] = dijkstra(
                    graph, locations[from], locations[to], WeightMode::Distance);
            }
        }
    }

    const std::size_t stateCount = std::size_t{1} << stopCount;
    const double infinity = std::numeric_limits<double>::infinity();
    std::vector<std::vector<double>> best(
        stateCount, std::vector<double>(stopCount, infinity));
    std::vector<std::vector<int>> previous(
        stateCount, std::vector<int>(stopCount, -1));
    for (std::size_t stop = 0; stop < stopCount; ++stop) {
        if (legs[0][stop + 1].found) {
            best[std::size_t{1} << stop][stop] =
                legs[0][stop + 1].totalDistanceKm;
        }
    }

    for (std::size_t mask = 1; mask < stateCount; ++mask) {
        for (std::size_t last = 0; last < stopCount; ++last) {
            if ((mask & (std::size_t{1} << last)) == 0 ||
                !std::isfinite(best[mask][last])) {
                continue;
            }
            for (std::size_t next = 0; next < stopCount; ++next) {
                const std::size_t nextBit = std::size_t{1} << next;
                if ((mask & nextBit) != 0 || !legs[last + 1][next + 1].found) {
                    continue;
                }
                const std::size_t nextMask = mask | nextBit;
                const double candidate =
                    best[mask][last] +
                    legs[last + 1][next + 1].totalDistanceKm;
                if (candidate < best[nextMask][next]) {
                    best[nextMask][next] = candidate;
                    previous[nextMask][next] = static_cast<int>(last);
                }
            }
        }
    }

    const std::size_t completeMask = stateCount - 1;
    double totalDistance = infinity;
    int lastStop = -1;
    for (std::size_t stop = 0; stop < stopCount; ++stop) {
        if (best[completeMask][stop] < totalDistance) {
            totalDistance = best[completeMask][stop];
            lastStop = static_cast<int>(stop);
        }
    }
    if (lastStop < 0) {
        return result;
    }

    std::vector<int> reverseOrder;
    std::size_t mask = completeMask;
    int current = lastStop;
    while (current >= 0) {
        reverseOrder.push_back(current);
        const int preceding = previous[mask][static_cast<std::size_t>(current)];
        mask ^= std::size_t{1} << static_cast<std::size_t>(current);
        current = preceding;
    }
    for (auto position = reverseOrder.rbegin();
         position != reverseOrder.rend(); ++position) {
        result.visitOrder.push_back(stopIds[static_cast<std::size_t>(*position)]);
    }

    std::vector<int> fullOrder;
    fullOrder.push_back(startId);
    fullOrder.insert(fullOrder.end(), result.visitOrder.begin(),
                     result.visitOrder.end());
    result.path.push_back(startId);
    for (std::size_t leg = 1; leg < fullOrder.size(); ++leg) {
        const auto from = std::find(locations.begin(), locations.end(),
                                    fullOrder[leg - 1]);
        const auto to = std::find(locations.begin(), locations.end(),
                                  fullOrder[leg]);
        const std::size_t fromIndex =
            static_cast<std::size_t>(from - locations.begin());
        const std::size_t toIndex =
            static_cast<std::size_t>(to - locations.begin());
        const RouteResult& route = legs[fromIndex][toIndex];
        result.path.insert(result.path.end(), route.path.begin() + 1,
                           route.path.end());
        result.totalDistanceKm += route.totalDistanceKm;
        result.totalTimeHours += route.totalTimeHours;
    }
    result.found = true;
    return result;
}

}
