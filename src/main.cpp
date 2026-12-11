#include "algorithms.h"
#include "graph.h"
#include "utils.h"

#include <chrono>
#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {

bool readInteger(const std::string& prompt, int& value)
{
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return false;
    }
    std::istringstream input(line);
    if (!(input >> value)) {
        return false;
    }
    input >> std::ws;
    return input.eof();
}

bool loadGraph(routefinder::Graph& graph)
{
    routefinder::Graph loadedGraph;
    std::string error;
    if (!routefinder::Graph::loadFromCsv(loadedGraph, "data/nodes.csv",
                                         "data/edges.csv", error)) {
        std::cout << "Could not load graph: " << error << '\n';
        return false;
    }
    graph = std::move(loadedGraph);
    std::cout << "Loaded " << graph.nodes().size() << " places and "
              << graph.edges().size() << " roads.\n";
    return true;
}

bool readPlaceId(const routefinder::Graph& graph, const std::string& prompt,
                 int& id)
{
    std::cout << prompt;
    std::string input;
    if (!std::getline(std::cin, input)) {
        return false;
    }
    std::istringstream numberInput(input);
    int number = 0;
    if (numberInput >> number) {
        numberInput >> std::ws;
        if (numberInput.eof()) {
            if (graph.nodeById(number) == nullptr) {
                std::cout << "Unknown place id.\n";
                return false;
            }
            id = number;
            return true;
        }
    }
    id = graph.findExactName(input);
    if (id < 0) {
        std::cout << "Unknown place name. Use an exact name or place id.\n";
        return false;
    }
    return true;
}

bool readRouteEndpoints(const routefinder::Graph& graph, int& startId,
                        int& endId)
{
    return readPlaceId(graph, "Start place name or id: ", startId) &&
           readPlaceId(graph, "Destination place name or id: ", endId);
}

bool readWeightMode(routefinder::WeightMode& mode)
{
    int choice = 0;
    if (!readInteger("Optimize distance (1) or travel time (2): ", choice) ||
        (choice != 1 && choice != 2)) {
        std::cout << "Choose 1 for distance or 2 for travel time.\n";
        return false;
    }
    mode = choice == 1 ? routefinder::WeightMode::Distance
                       : routefinder::WeightMode::TravelTime;
    return true;
}

void printPath(const routefinder::Graph& graph, const std::vector<int>& path)
{
    for (std::size_t index = 0; index < path.size(); ++index) {
        const routefinder::Node* node = graph.nodeById(path[index]);
        if (index != 0) {
            std::cout << " -> ";
        }
        std::cout << (node == nullptr ? "?" : node->name);
    }
    std::cout << '\n';
}

void printRoute(const routefinder::Graph& graph,
                const routefinder::RouteResult& route)
{
    if (!route.found) {
        std::cout << "No route is available for those places.\n";
        return;
    }
    std::cout << "Route: ";
    printPath(graph, route.path);
    std::cout << "Distance: " << route.totalDistanceKm << " km\n"
              << "Estimated travel time: "
              << routefinder::formatHours(route.totalTimeHours) << '\n'
              << "Nodes visited: " << route.visitedNodes << '\n';
}

void listOrSearch(const routefinder::Graph& graph)
{
    std::cout << "Enter a search term, or press Enter to list all places: ";
    std::string query;
    if (!std::getline(std::cin, query)) {
        return;
    }
    if (query.empty()) {
        for (const routefinder::Node& node : graph.nodes()) {
            std::cout << node.id << ": " << node.name;
            if (node.blocked) {
                std::cout << " [blocked]";
            }
            std::cout << '\n';
        }
        return;
    }
    const std::vector<int> matches = graph.searchNames(query);
    if (matches.empty()) {
        std::cout << "No places match that search.\n";
        return;
    }
    for (int id : matches) {
        const routefinder::Node* node = graph.nodeById(id);
        std::cout << node->id << ": " << node->name;
        if (node->blocked) {
            std::cout << " [blocked]";
        }
        std::cout << '\n';
    }
}

void runDijkstra(const routefinder::Graph& graph)
{
    int startId = 0;
    int endId = 0;
    routefinder::WeightMode mode = routefinder::WeightMode::Distance;
    if (readRouteEndpoints(graph, startId, endId) && readWeightMode(mode)) {
        printRoute(graph, routefinder::dijkstra(graph, startId, endId, mode));
    }
}

void runAStar(const routefinder::Graph& graph)
{
    int startId = 0;
    int endId = 0;
    routefinder::WeightMode mode = routefinder::WeightMode::Distance;
    if (readRouteEndpoints(graph, startId, endId) && readWeightMode(mode)) {
        printRoute(graph, routefinder::aStar(graph, startId, endId, mode));
    }
}

void runBfs(const routefinder::Graph& graph)
{
    int startId = 0;
    int endId = 0;
    if (!readRouteEndpoints(graph, startId, endId)) {
        return;
    }
    const routefinder::RouteResult route =
        routefinder::breadthFirstSearch(graph, startId, endId);
    if (!route.found) {
        std::cout << "No route is available for those places.\n";
        return;
    }
    std::cout << "Fewest-road route: ";
    printPath(graph, route.path);
    std::cout << "Roads: " << (route.path.empty() ? 0 : route.path.size() - 1)
              << "\nDistance: " << route.totalDistanceKm << " km\n"
              << "Estimated travel time: "
              << routefinder::formatHours(route.totalTimeHours) << '\n';
}

void blockRoadOrPlace(routefinder::Graph& graph)
{
    int itemType = 0;
    if (!readInteger("Block a place (1) or road (2): ", itemType) ||
        (itemType != 1 && itemType != 2)) {
        std::cout << "Enter 1 for a place or 2 for a road.\n";
        return;
    }
    int action = 0;
    if (!readInteger("Block (1) or unblock (2): ", action) ||
        (action != 1 && action != 2)) {
        std::cout << "Enter 1 to block or 2 to unblock.\n";
        return;
    }
    const bool blocked = action == 1;
    if (itemType == 1) {
        int id = 0;
        if (!readPlaceId(graph, "Place name or id: ", id)) {
            return;
        }
        graph.setNodeBlocked(id, blocked);
        const routefinder::Node* node = graph.nodeById(id);
        std::cout << node->name << (blocked ? " is blocked.\n"
                                             : " is unblocked.\n");
        return;
    }

    for (const routefinder::Edge& edge : graph.edges()) {
        const routefinder::Node* from = graph.nodeById(edge.from);
        const routefinder::Node* to = graph.nodeById(edge.to);
        std::cout << edge.id + 1 << ": " << from->name << " -> " << to->name;
        if (!edge.oneWay) {
            std::cout << " (both directions)";
        }
        std::cout << (edge.blocked ? " [blocked]\n" : "\n");
    }
    int displayedId = 0;
    if (!readInteger("Road number: ", displayedId) || displayedId <= 0 ||
        static_cast<std::size_t>(displayedId) > graph.edges().size()) {
        std::cout << "Unknown road number.\n";
        return;
    }
    const std::size_t edgeId = static_cast<std::size_t>(displayedId - 1);
    graph.setEdgeBlocked(edgeId, blocked);
    std::cout << "Road " << displayedId
              << (blocked ? " is blocked.\n" : " is unblocked.\n");
}

void runAlternative(routefinder::Graph& graph)
{
    int startId = 0;
    int endId = 0;
    routefinder::WeightMode mode = routefinder::WeightMode::Distance;
    if (!readRouteEndpoints(graph, startId, endId) || !readWeightMode(mode)) {
        return;
    }
    const routefinder::RouteResult route =
        routefinder::alternativeRoute(graph, startId, endId, mode);
    if (!route.found) {
        std::cout << "No different alternative route is available.\n";
        return;
    }
    std::cout << "Best route with a different road: ";
    printRoute(graph, route);
}

void runMultiStopTrip(const routefinder::Graph& graph)
{
    int startId = 0;
    if (!readPlaceId(graph, "Starting place name or id: ", startId)) {
        return;
    }
    int stopCount = 0;
    if (!readInteger("Number of places to visit (3 to 8): ", stopCount) ||
        stopCount < 3 || stopCount > 8) {
        std::cout << "Choose between 3 and 8 places to visit.\n";
        return;
    }
    std::vector<int> stopIds;
    for (int stop = 0; stop < stopCount; ++stop) {
        int id = 0;
        if (!readPlaceId(graph, "Place " + std::to_string(stop + 1) +
                                     " name or id: ",
                         id)) {
            return;
        }
        stopIds.push_back(id);
    }
    const routefinder::TripResult trip =
        routefinder::shortestMultiStopTrip(graph, startId, stopIds);
    if (!trip.found) {
        std::cout << "No complete trip is available. Check for duplicate, "
                     "blocked, or disconnected places.\n";
        return;
    }
    std::cout << "Visit order: ";
    printPath(graph, trip.visitOrder);
    std::cout << "Full route: ";
    printPath(graph, trip.path);
    std::cout << "Distance: " << trip.totalDistanceKm << " km\n"
              << "Estimated travel time: "
              << routefinder::formatHours(trip.totalTimeHours) << '\n';
}

void runComparison(const routefinder::Graph& graph)
{
    int startId = 0;
    int endId = 0;
    if (!readRouteEndpoints(graph, startId, endId)) {
        return;
    }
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
    if (!dijkstraRoute.found || !aStarRoute.found) {
        std::cout << "No route is available for those places.\n";
        return;
    }
    const auto dijkstraMicros =
        std::chrono::duration_cast<std::chrono::microseconds>(dijkstraEnd -
                                                               dijkstraStart)
            .count();
    const auto aStarMicros =
        std::chrono::duration_cast<std::chrono::microseconds>(aStarEnd -
                                                               aStarStart)
            .count();
    const bool sameDistance =
        std::abs(dijkstraRoute.totalDistanceKm - aStarRoute.totalDistanceKm) <
        1e-8;
    std::cout << "Dijkstra distance: " << dijkstraRoute.totalDistanceKm
              << " km, visited " << dijkstraRoute.visitedNodes
              << " nodes, " << dijkstraMicros << " microseconds\n"
              << "A* distance: " << aStarRoute.totalDistanceKm
              << " km, visited " << aStarRoute.visitedNodes
              << " nodes, " << aStarMicros << " microseconds\n"
              << "Distances match: " << (sameDistance ? "yes" : "NO") << '\n';
}

void printMenu()
{
    std::cout << "\nSmart Route Finder\n"
              << "1. Load or reload graph\n"
              << "2. List or search places\n"
              << "3. Shortest route with Dijkstra\n"
              << "4. Shortest route with A*\n"
              << "5. Fewest-roads route with BFS\n"
              << "6. Block or unblock a place or road\n"
              << "7. Find an alternative route\n"
              << "8. Plan a multi-stop trip\n"
              << "9. Compare Dijkstra and A*\n"
              << "0. Exit\n";
}

}

int main()
{
    routefinder::Graph graph;
    loadGraph(graph);
    while (std::cin) {
        printMenu();
        int choice = -1;
        if (!readInteger("Choice: ", choice)) {
            if (!std::cin) {
                break;
            }
            std::cout << "Enter a valid menu number.\n";
            continue;
        }
        switch (choice) {
        case 0:
            return 0;
        case 1:
            loadGraph(graph);
            break;
        case 2:
            listOrSearch(graph);
            break;
        case 3:
            runDijkstra(graph);
            break;
        case 4:
            runAStar(graph);
            break;
        case 5:
            runBfs(graph);
            break;
        case 6:
            blockRoadOrPlace(graph);
            break;
        case 7:
            runAlternative(graph);
            break;
        case 8:
            runMultiStopTrip(graph);
            break;
        case 9:
            runComparison(graph);
            break;
        default:
            std::cout << "Unknown menu option.\n";
            break;
        }
    }
    return 0;
}
