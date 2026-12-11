#include "graph.h"

#include <cmath>
#include <fstream>
#include <sstream>

namespace routefinder {
namespace {

std::vector<std::string> splitCsvLine(const std::string& line)
{
    std::vector<std::string> fields;
    std::stringstream stream(line);
    std::string field;
    while (std::getline(stream, field, ',')) {
        fields.push_back(field);
    }
    if (!line.empty() && line.back() == ',') {
        fields.emplace_back();
    }
    return fields;
}

bool parseInteger(const std::string& text, int& value)
{
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(text, &consumed);
        if (consumed != text.size()) {
            return false;
        }
        value = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool parseDouble(const std::string& text, double& value)
{
    try {
        std::size_t consumed = 0;
        const double parsed = std::stod(text, &consumed);
        if (consumed != text.size() || !std::isfinite(parsed)) {
            return false;
        }
        value = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool loadNodes(Graph& graph, const std::string& path, std::string& error)
{
    std::ifstream input(path);
    if (!input) {
        error = "Could not open nodes file: " + path;
        return false;
    }

    std::string line;
    if (!std::getline(input, line) || line != "id,name,latitude,longitude") {
        error = "Invalid nodes CSV header in " + path;
        return false;
    }

    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        if (line.empty()) {
            error = "Malformed nodes CSV line " + std::to_string(lineNumber);
            return false;
        }
        const std::vector<std::string> fields = splitCsvLine(line);
        int id = 0;
        double latitude = 0.0;
        double longitude = 0.0;
        if (fields.size() != 4 || !parseInteger(fields[0], id) ||
            fields[1].empty() || !parseDouble(fields[2], latitude) ||
            !parseDouble(fields[3], longitude) ||
            !graph.addNode(id, fields[1], latitude, longitude, error)) {
            if (error.empty()) {
                error = "Malformed nodes CSV line " + std::to_string(lineNumber);
            } else {
                error += " (nodes CSV line " + std::to_string(lineNumber) + ")";
            }
            return false;
        }
    }
    if (graph.nodes().empty()) {
        error = "Nodes CSV contains no places";
        return false;
    }
    return true;
}

bool loadEdges(Graph& graph, const std::string& path, std::string& error)
{
    std::ifstream input(path);
    if (!input) {
        error = "Could not open edges file: " + path;
        return false;
    }

    std::string line;
    if (!std::getline(input, line) ||
        line != "from,to,distance_km,speed_limit_kmph,one_way") {
        error = "Invalid edges CSV header in " + path;
        return false;
    }

    std::size_t lineNumber = 1;
    while (std::getline(input, line)) {
        ++lineNumber;
        const std::vector<std::string> fields = splitCsvLine(line);
        int from = 0;
        int to = 0;
        int oneWay = 0;
        double distanceKm = 0.0;
        double speedLimitKmph = 0.0;
        if (fields.size() != 5 || !parseInteger(fields[0], from) ||
            !parseInteger(fields[1], to) ||
            !parseDouble(fields[2], distanceKm) ||
            !parseDouble(fields[3], speedLimitKmph) ||
            !parseInteger(fields[4], oneWay) || (oneWay != 0 && oneWay != 1) ||
            !graph.addEdge(from, to, distanceKm, speedLimitKmph,
                           oneWay == 1, error)) {
            if (error.empty()) {
                error = "Malformed edges CSV line " + std::to_string(lineNumber);
            } else {
                error += " (edges CSV line " + std::to_string(lineNumber) + ")";
            }
            return false;
        }
    }
    return true;
}

}

std::string lowercase(const std::string& text)
{
    std::string result = text;
    for (char& character : result) {
        if (character >= 'A' && character <= 'Z') {
            character = static_cast<char>(character - 'A' + 'a');
        }
    }
    return result;
}

bool Graph::addNode(int id, const std::string& name, double latitude,
                    double longitude, std::string& error)
{
    if (idToIndex_.find(id) != idToIndex_.end()) {
        error = "Duplicate place id: " + std::to_string(id);
        return false;
    }
    if (id < 0 || name.empty() || !std::isfinite(latitude) ||
        !std::isfinite(longitude) ||
        latitude < -90.0 || latitude > 90.0 ||
        longitude < -180.0 || longitude > 180.0) {
        error = "Invalid place data for id " + std::to_string(id);
        return false;
    }
    const std::string normalizedName = lowercase(name);
    if (nameToId_.find(normalizedName) != nameToId_.end()) {
        error = "Duplicate place name: " + name;
        return false;
    }
    const std::size_t index = nodes_.size();
    nodes_.push_back({id, name, latitude, longitude, false});
    adjacency_.emplace_back();
    idToIndex_[id] = index;
    nameToId_[normalizedName] = id;
    error.clear();
    return true;
}

bool Graph::addEdge(int from, int to, double distanceKm,
                    double speedLimitKmph, bool oneWay, std::string& error)
{
    const auto fromIterator = idToIndex_.find(from);
    const auto toIterator = idToIndex_.find(to);
    if (fromIterator == idToIndex_.end() || toIterator == idToIndex_.end()) {
        error = "Road refers to an unknown place id";
        return false;
    }
    if (!std::isfinite(distanceKm) || !std::isfinite(speedLimitKmph) ||
        distanceKm <= 0.0 || speedLimitKmph <= 0.0) {
        error = "Road distance and speed must be positive";
        return false;
    }
    const std::size_t edgeIndex = edges_.size();
    edges_.push_back({edgeIndex, from, to, distanceKm, speedLimitKmph,
                      oneWay, false});
    adjacency_[fromIterator->second].push_back({toIterator->second, edgeIndex});
    if (!oneWay) {
        adjacency_[toIterator->second].push_back({fromIterator->second, edgeIndex});
    }
    maximumSpeedKmph_ = std::max(maximumSpeedKmph_, speedLimitKmph);
    error.clear();
    return true;
}

bool Graph::loadFromCsv(Graph& graph, const std::string& nodesPath,
                        const std::string& edgesPath, std::string& error)
{
    graph = Graph{};
    error.clear();
    return loadNodes(graph, nodesPath, error) &&
           loadEdges(graph, edgesPath, error);
}

const Node* Graph::nodeById(int id) const
{
    const auto found = idToIndex_.find(id);
    return found == idToIndex_.end() ? nullptr : &nodes_[found->second];
}

Node* Graph::nodeById(int id)
{
    const auto found = idToIndex_.find(id);
    return found == idToIndex_.end() ? nullptr : &nodes_[found->second];
}

const Edge* Graph::edgeById(std::size_t id) const
{
    return id < edges_.size() ? &edges_[id] : nullptr;
}

const std::vector<Node>& Graph::nodes() const { return nodes_; }
const std::vector<Edge>& Graph::edges() const { return edges_; }

const std::vector<Arc>& Graph::adjacent(std::size_t nodeIndex) const
{
    return adjacency_[nodeIndex];
}

std::size_t Graph::indexOf(int id) const
{
    const auto found = idToIndex_.find(id);
    return found == idToIndex_.end() ? nodes_.size() : found->second;
}

int Graph::idAt(std::size_t nodeIndex) const { return nodes_[nodeIndex].id; }

int Graph::findExactName(const std::string& name) const
{
    const auto found = nameToId_.find(lowercase(name));
    return found == nameToId_.end() ? -1 : found->second;
}

std::vector<int> Graph::searchNames(const std::string& partialName) const
{
    const std::string query = lowercase(partialName);
    std::vector<int> matches;
    for (const Node& node : nodes_) {
        if (lowercase(node.name).find(query) != std::string::npos) {
            matches.push_back(node.id);
        }
    }
    return matches;
}

double Graph::maximumSpeed() const { return maximumSpeedKmph_; }

bool Graph::setNodeBlocked(int id, bool blocked)
{
    Node* node = nodeById(id);
    if (node == nullptr) {
        return false;
    }
    node->blocked = blocked;
    return true;
}

bool Graph::setEdgeBlocked(std::size_t id, bool blocked)
{
    if (id >= edges_.size()) {
        return false;
    }
    edges_[id].blocked = blocked;
    return true;
}

}
