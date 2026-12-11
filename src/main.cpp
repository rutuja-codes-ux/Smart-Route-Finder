#include "graph.h"

#include <iostream>
#include <sstream>
#include <string>

namespace {

bool readInteger(const std::string& prompt, int& value)
{
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
        return false;
    }
    std::istringstream input(line);
    input >> value;
    input >> std::ws;
    return !input.fail() && input.eof();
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

void listOrSearch(const routefinder::Graph& graph)
{
    std::cout << "Enter a search term, or press Enter to list all places: ";
    std::string query;
    if (!std::getline(std::cin, query)) {
        return;
    }
    if (query.empty()) {
        for (const routefinder::Node& node : graph.nodes()) {
            std::cout << node.id << ": " << node.name << '\n';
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
        std::cout << node->id << ": " << node->name << '\n';
    }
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
        if (!readInteger("Place id: ", id)) {
            std::cout << "Invalid place id.\n";
            return;
        }
        if (!graph.setNodeBlocked(id, blocked)) {
            std::cout << "Unknown place id.\n";
            return;
        }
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

void printMenu()
{
    std::cout << "\nSmart Route Finder\n"
              << "1. Load or reload graph\n"
              << "2. List or search places\n"
              << "3. Block or unblock a place or road\n"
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
        if (choice == 0) {
            break;
        }
        if (choice == 1) {
            loadGraph(graph);
        } else if (choice == 2) {
            listOrSearch(graph);
        } else if (choice == 3) {
            blockRoadOrPlace(graph);
        } else {
            std::cout << "Unknown menu option.\n";
        }
    }
    return 0;
}
