#include "algorithms.h"

#include <chrono>
#include <cmath>
#include <iostream>
#include <random>
#include <string>

int main(int argc, char* argv[])
{
    if (argc != 4) {
        std::cerr << "Usage: route_benchmark nodes.csv edges.csv query_count\n";
        return 1;
    }
    int queryCount = 0;
    try {
        std::size_t consumed = 0;
        queryCount = std::stoi(argv[3], &consumed);
        if (consumed != std::string(argv[3]).size() || queryCount <= 0) {
            std::cerr << "Query count must be a positive integer.\n";
            return 1;
        }
    } catch (const std::exception&) {
        std::cerr << "Query count must be a positive integer.\n";
        return 1;
    }

    routefinder::Graph graph;
    std::string error;
    if (!routefinder::Graph::loadFromCsv(graph, argv[1], argv[2], error)) {
        std::cerr << "Could not load graph: " << error << '\n';
        return 1;
    }
    if (graph.nodes().size() < 2) {
        std::cerr << "Benchmark requires at least two places.\n";
        return 1;
    }

    constexpr unsigned int seed = 20261211;
    std::mt19937 generator(seed);
    std::uniform_int_distribution<std::size_t> nodeDistribution(
        0, graph.nodes().size() - 1);
    double dijkstraMicroseconds = 0.0;
    double aStarMicroseconds = 0.0;
    double dijkstraVisited = 0.0;
    double aStarVisited = 0.0;
    for (int query = 0; query < queryCount; ++query) {
        const std::size_t startIndex = nodeDistribution(generator);
        std::size_t endIndex = nodeDistribution(generator);
        while (endIndex == startIndex) {
            endIndex = nodeDistribution(generator);
        }
        const int startId = graph.idAt(startIndex);
        const int endId = graph.idAt(endIndex);
        const auto dijkstraStart = std::chrono::steady_clock::now();
        const routefinder::RouteResult dijkstraRoute =
            routefinder::dijkstra(graph, startId, endId,
                                  routefinder::WeightMode::Distance);
        const auto dijkstraEnd = std::chrono::steady_clock::now();
        const auto aStarStart = std::chrono::steady_clock::now();
        const routefinder::RouteResult aStarRoute =
            routefinder::aStar(graph, startId, endId,
                               routefinder::WeightMode::Distance);
        const auto aStarEnd = std::chrono::steady_clock::now();

        if (!dijkstraRoute.found || !aStarRoute.found ||
            std::abs(dijkstraRoute.totalDistanceKm -
                     aStarRoute.totalDistanceKm) > 1e-8) {
            std::cerr << "Route comparison failed on query " << query + 1
                      << ".\n";
            return 1;
        }
        dijkstraMicroseconds +=
            std::chrono::duration<double, std::micro>(dijkstraEnd -
                                                       dijkstraStart)
                .count();
        aStarMicroseconds +=
            std::chrono::duration<double, std::micro>(aStarEnd - aStarStart)
                .count();
        dijkstraVisited += static_cast<double>(dijkstraRoute.visitedNodes);
        aStarVisited += static_cast<double>(aStarRoute.visitedNodes);
    }

    const double queryCountAsDouble = static_cast<double>(queryCount);
    std::cout << "Nodes: " << graph.nodes().size() << "\nRoads: "
              << graph.edges().size() << "\nQueries: " << queryCount
              << "\nSeed: " << seed << "\n"
              << "Dijkstra average: "
              << dijkstraMicroseconds / queryCountAsDouble
              << " microseconds, "
              << dijkstraVisited / queryCountAsDouble << " nodes visited\n"
              << "A* average: " << aStarMicroseconds / queryCountAsDouble
              << " microseconds, " << aStarVisited / queryCountAsDouble
              << " nodes visited\n";
    return 0;
}
