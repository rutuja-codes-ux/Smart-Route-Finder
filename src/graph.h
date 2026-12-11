#ifndef SMART_ROUTE_FINDER_GRAPH_H
#define SMART_ROUTE_FINDER_GRAPH_H

#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>

namespace routefinder {

struct Node {
    int id;
    std::string name;
    double latitude;
    double longitude;
    bool blocked = false;
};

struct Edge {
    std::size_t id;
    int from;
    int to;
    double distanceKm;
    double speedLimitKmph;
    bool oneWay;
    bool blocked = false;
};

struct Arc {
    std::size_t toIndex;
    std::size_t edgeIndex;
};

class Graph {
public:
    bool addNode(int id, const std::string& name, double latitude,
                 double longitude, std::string& error);
    bool addEdge(int from, int to, double distanceKm, double speedLimitKmph,
                 bool oneWay, std::string& error);
    static bool loadFromCsv(Graph& graph, const std::string& nodesPath,
                            const std::string& edgesPath, std::string& error);

    const Node* nodeById(int id) const;
    Node* nodeById(int id);
    const Edge* edgeById(std::size_t id) const;
    const std::vector<Node>& nodes() const;
    const std::vector<Edge>& edges() const;
    const std::vector<Arc>& adjacent(std::size_t nodeIndex) const;
    std::size_t indexOf(int id) const;
    int idAt(std::size_t nodeIndex) const;
    int findExactName(const std::string& name) const;
    std::vector<int> searchNames(const std::string& partialName) const;
    double maximumSpeed() const;
    bool setNodeBlocked(int id, bool blocked);
    bool setEdgeBlocked(std::size_t id, bool blocked);

private:
    std::vector<Node> nodes_;
    std::vector<Edge> edges_;
    std::vector<std::vector<Arc>> adjacency_;
    std::unordered_map<int, std::size_t> idToIndex_;
    std::unordered_map<std::string, int> nameToId_;
    double maximumSpeedKmph_ = 0.0;
};

std::string lowercase(const std::string& text);

}

#endif
