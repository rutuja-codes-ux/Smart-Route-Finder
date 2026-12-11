#include "algorithms.h"

#include <cassert>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

namespace {

routefinder::Graph makeSmallGraph()
{
    routefinder::Graph graph;
    std::string error;
    assert(graph.addNode(1, "Alpha", 19.0, 74.0, error));
    assert(graph.addNode(2, "Beta", 19.01, 74.01, error));
    assert(graph.addNode(3, "Gamma", 19.02, 74.02, error));
    assert(graph.addNode(4, "Delta", 19.03, 74.03, error));
    assert(graph.addNode(5, "Isolated", 20.0, 75.0, error));
    assert(graph.addEdge(1, 2, 5.0, 50.0, false, error));
    assert(graph.addEdge(2, 3, 5.0, 50.0, false, error));
    assert(graph.addEdge(1, 3, 15.0, 100.0, false, error));
    assert(graph.addEdge(3, 4, 2.0, 50.0, false, error));
    assert(graph.addEdge(2, 4, 1.0, 30.0, true, error));
    return graph;
}

void testKnownShortestRoutes()
{
    const routefinder::Graph graph = makeSmallGraph();
    const routefinder::RouteResult distanceRoute =
        routefinder::dijkstra(graph, 1, 3, routefinder::WeightMode::Distance);
    assert(distanceRoute.found);
    assert(std::abs(distanceRoute.totalDistanceKm - 8.0) < 1e-9);
    assert((distanceRoute.path == std::vector<int>{1, 2, 4, 3}));

    const routefinder::RouteResult timeRoute =
        routefinder::dijkstra(graph, 1, 3, routefinder::WeightMode::TravelTime);
    assert(timeRoute.found);
    assert(std::abs(timeRoute.totalDistanceKm - 15.0) < 1e-9);
    assert(std::abs(timeRoute.totalTimeHours - 0.15) < 1e-9);
}

void testDisconnectedAndOneWayRoad()
{
    const routefinder::Graph graph = makeSmallGraph();
    assert(!routefinder::dijkstra(graph, 1, 5,
                                  routefinder::WeightMode::Distance)
                .found);
    const routefinder::RouteResult forward =
        routefinder::dijkstra(graph, 2, 4, routefinder::WeightMode::Distance);
    assert(forward.found);
    assert(forward.path.size() == 2);
    const routefinder::RouteResult reverse =
        routefinder::dijkstra(graph, 4, 2, routefinder::WeightMode::Distance);
    assert(reverse.found);
    assert(reverse.path.size() == 3);
}

void testBlockedRoadAndPlace()
{
    routefinder::Graph graph = makeSmallGraph();
    assert(graph.setEdgeBlocked(0, true));
    routefinder::RouteResult route =
        routefinder::dijkstra(graph, 1, 2, routefinder::WeightMode::Distance);
    assert(route.found);
    assert(std::abs(route.totalDistanceKm - 20.0) < 1e-9);
    assert(graph.setNodeBlocked(3, true));
    route = routefinder::dijkstra(graph, 1, 4,
                                  routefinder::WeightMode::Distance);
    assert(!route.found);
    assert(!graph.setNodeBlocked(99, true));
    assert(!graph.setEdgeBlocked(99, true));
}

void testAlternativeRoute()
{
    routefinder::Graph graph = makeSmallGraph();
    const routefinder::RouteResult alternative =
        routefinder::alternativeRoute(graph, 1, 3,
                                      routefinder::WeightMode::Distance);
    assert(alternative.found);
    assert(std::abs(alternative.totalDistanceKm - 10.0) < 1e-9);
    assert(!graph.edges()[0].blocked);
}

void testBfsFewestRoads()
{
    const routefinder::Graph graph = makeSmallGraph();
    const routefinder::RouteResult route =
        routefinder::breadthFirstSearch(graph, 1, 4);
    assert(route.found);
    assert(route.path.size() - 1 == 2);
}

void testTripDynamicProgramming()
{
    routefinder::Graph graph;
    std::string error;
    for (int id = 1; id <= 4; ++id) {
        assert(graph.addNode(id, "Place " + std::to_string(id), 19.0 + id,
                             74.0 + id, error));
    }
    assert(graph.addEdge(1, 2, 1.0, 50.0, false, error));
    assert(graph.addEdge(2, 3, 1.0, 50.0, false, error));
    assert(graph.addEdge(3, 4, 1.0, 50.0, false, error));
    assert(graph.addEdge(1, 3, 2.0, 50.0, false, error));
    assert(graph.addEdge(2, 4, 2.0, 50.0, false, error));
    assert(graph.addEdge(1, 4, 10.0, 50.0, false, error));

    const routefinder::TripResult trip =
        routefinder::shortestMultiStopTrip(graph, 1, {2, 3, 4});
    assert(trip.found);
    assert(std::abs(trip.totalDistanceKm - 3.0) < 1e-9);
    assert((trip.visitOrder == std::vector<int>{2, 3, 4}));
    assert((trip.path == std::vector<int>{1, 2, 3, 4}));
    assert(!routefinder::shortestMultiStopTrip(graph, 1, {2, 2, 4}).found);
}

void testRandomAStarMatchesDijkstra()
{
    routefinder::Graph graph;
    std::string error;
    for (int id = 1; id <= 50; ++id) {
        assert(graph.addNode(id, "Node " + std::to_string(id),
                             19.0 + id * 0.0001, 74.0 + id * 0.0001, error));
    }
    std::mt19937 generator(77123);
    std::uniform_real_distribution<double> distanceDistribution(1.0, 10.0);
    for (int id = 1; id < 50; ++id) {
        assert(graph.addEdge(id, id + 1, distanceDistribution(generator),
                             50.0, false, error));
    }
    std::uniform_int_distribution<int> nodeDistribution(1, 50);
    for (int edge = 0; edge < 100; ++edge) {
        int from = nodeDistribution(generator);
        int to = nodeDistribution(generator);
        while (to == from) {
            to = nodeDistribution(generator);
        }
        assert(graph.addEdge(from, to, distanceDistribution(generator),
                             60.0, false, error));
    }

    for (int query = 0; query < 200; ++query) {
        const int start = nodeDistribution(generator);
        const int finish = nodeDistribution(generator);
        const routefinder::RouteResult dijkstraDistance =
            routefinder::dijkstra(graph, start, finish,
                                  routefinder::WeightMode::Distance);
        const routefinder::RouteResult aStarDistance =
            routefinder::aStar(graph, start, finish,
                               routefinder::WeightMode::Distance);
        assert(dijkstraDistance.found == aStarDistance.found);
        assert(std::abs(dijkstraDistance.totalDistanceKm -
                        aStarDistance.totalDistanceKm) < 1e-8);

        const routefinder::RouteResult dijkstraTime =
            routefinder::dijkstra(graph, start, finish,
                                  routefinder::WeightMode::TravelTime);
        const routefinder::RouteResult aStarTime =
            routefinder::aStar(graph, start, finish,
                               routefinder::WeightMode::TravelTime);
        assert(dijkstraTime.found == aStarTime.found);
        assert(std::abs(dijkstraTime.totalTimeHours -
                        aStarTime.totalTimeHours) < 1e-8);
    }
}

void testCsvErrorsAndNameSearch()
{
    const auto timestamp = std::chrono::steady_clock::now()
                              .time_since_epoch()
                              .count();
    const std::filesystem::path directory = std::filesystem::temp_directory_path() /
        ("smart-route-finder-tests-" + std::to_string(timestamp));
    std::filesystem::create_directories(directory);
    const std::filesystem::path nodesPath = directory / "nodes.csv";
    const std::filesystem::path edgesPath = directory / "edges.csv";
    {
        std::ofstream nodes(nodesPath);
        nodes << "id,name,latitude,longitude\n"
              << "1,Alpha,19.0,74.0\n"
              << "1,Duplicate,19.1,74.1\n";
        std::ofstream edges(edgesPath);
        edges << "from,to,distance_km,speed_limit_kmph,one_way\n";
    }
    routefinder::Graph graph;
    std::string error;
    assert(!routefinder::Graph::loadFromCsv(graph, nodesPath.string(),
                                            edgesPath.string(), error));
    assert(error.find("Duplicate place id") != std::string::npos);

    {
        std::ofstream nodes(nodesPath);
        nodes << "id,name,latitude,longitude\n"
              << "1,Alpha,19.0,74.0\n"
              << "2,Beta,19.1,74.1\n";
        std::ofstream edges(edgesPath);
        edges << "from,to,distance_km,speed_limit_kmph,one_way\n"
              << "1,2,0,50,0\n";
    }
    assert(!routefinder::Graph::loadFromCsv(graph, nodesPath.string(),
                                            edgesPath.string(), error));
    assert(error.find("must be positive") != std::string::npos);

    {
        std::ofstream edges(edgesPath);
        edges << "from,to,distance_km,speed_limit_kmph,one_way\n"
              << "1,2,3,0,0\n";
    }
    assert(!routefinder::Graph::loadFromCsv(graph, nodesPath.string(),
                                            edgesPath.string(), error));
    assert(error.find("must be positive") != std::string::npos);

    {
        std::ofstream nodes(nodesPath);
        nodes << "id,name,latitude,longitude\n"
              << "1,Alpha,19.0,74.0\n"
              << "2,Beta,19.1\n";
    }
    assert(!routefinder::Graph::loadFromCsv(graph, nodesPath.string(),
                                            edgesPath.string(), error));
    assert(error.find("Malformed nodes CSV line") != std::string::npos);

    {
        std::ofstream nodes(nodesPath);
        nodes << "id,name,latitude,longitude\n"
              << "1,Alpha Place,19.0,74.0\n"
              << "2,Beta Place,19.1,74.1\n";
        std::ofstream edges(edgesPath);
        edges << "from,to,distance_km,speed_limit_kmph,one_way\n"
              << "1,2,3,50,0\n";
    }
    assert(routefinder::Graph::loadFromCsv(graph, nodesPath.string(),
                                           edgesPath.string(), error));
    assert((graph.searchNames("pLaCe") == std::vector<int>{1, 2}));
    std::filesystem::remove_all(directory);
}

}

int main()
{
    testKnownShortestRoutes();
    testDisconnectedAndOneWayRoad();
    testBlockedRoadAndPlace();
    testAlternativeRoute();
    testBfsFewestRoads();
    testTripDynamicProgramming();
    testRandomAStarMatchesDijkstra();
    testCsvErrorsAndNameSearch();
    std::cout << "All route finder tests passed.\n";
    return 0;
}
