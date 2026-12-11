#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <unordered_set>
#include <vector>

namespace {

double roadDistanceKm(double firstLatitude, double firstLongitude,
                      double secondLatitude, double secondLongitude)
{
    constexpr double earthRadiusKm = 6371.0;
    constexpr double degreesToRadians = 3.14159265358979323846 / 180.0;
    const double latitudeDifference =
        (secondLatitude - firstLatitude) * degreesToRadians;
    const double longitudeDifference =
        (secondLongitude - firstLongitude) * degreesToRadians;
    const double firstLatitudeRadians = firstLatitude * degreesToRadians;
    const double secondLatitudeRadians = secondLatitude * degreesToRadians;
    const double latitudeTerm = std::sin(latitudeDifference / 2.0);
    const double longitudeTerm = std::sin(longitudeDifference / 2.0);
    const double haversine =
        latitudeTerm * latitudeTerm +
        std::cos(firstLatitudeRadians) * std::cos(secondLatitudeRadians) *
            longitudeTerm * longitudeTerm;
    return 2.0 * earthRadiusKm *
           std::asin(std::sqrt(std::min(1.0, haversine))) * 1.25;
}

bool parseNodeCount(const std::string& text, int& count)
{
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(text, &consumed);
        if (consumed != text.size() || parsed < 2 || parsed > 100000) {
            return false;
        }
        count = parsed;
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

}

int main(int argc, char* argv[])
{
    if (argc != 2 && argc != 4) {
        std::cerr << "Usage: graph_generator N [nodes.csv edges.csv]\n";
        return 1;
    }
    int nodeCount = 0;
    if (!parseNodeCount(argv[1], nodeCount)) {
        std::cerr << "N must be an integer from 2 to 100000.\n";
        return 1;
    }
    const std::string nodesPath = argc == 4 ? argv[2] : "generated_nodes.csv";
    const std::string edgesPath = argc == 4 ? argv[3] : "generated_edges.csv";
    std::ofstream nodesOutput(nodesPath);
    std::ofstream edgesOutput(edgesPath);
    if (!nodesOutput || !edgesOutput) {
        std::cerr << "Could not open output CSV files.\n";
        return 1;
    }

    constexpr unsigned int seed = 20261211;
    std::mt19937 generator(seed);
    std::uniform_real_distribution<double> coordinateJitter(-0.0004, 0.0004);
    std::uniform_int_distribution<int> speedDistribution(40, 100);
    std::uniform_int_distribution<int> directionDistribution(0, 4);
    const int columns = static_cast<int>(std::ceil(std::sqrt(nodeCount)));
    std::vector<double> latitudes(static_cast<std::size_t>(nodeCount));
    std::vector<double> longitudes(static_cast<std::size_t>(nodeCount));

    nodesOutput << "id,name,latitude,longitude\n";
    for (int id = 1; id <= nodeCount; ++id) {
        const int index = id - 1;
        const int row = index / columns;
        const int column = index % columns;
        const double latitude =
            19.0 + static_cast<double>(row) * 0.0025 + coordinateJitter(generator);
        const double longitude =
            73.8 + static_cast<double>(column) * 0.0025 + coordinateJitter(generator);
        latitudes[static_cast<std::size_t>(index)] = latitude;
        longitudes[static_cast<std::size_t>(index)] = longitude;
        nodesOutput << id << ",Test Place " << id << ',' << latitude << ','
                    << longitude << '\n';
    }

    edgesOutput << "from,to,distance_km,speed_limit_kmph,one_way\n";
    std::unordered_set<std::uint64_t> roadPairs;
    roadPairs.reserve(static_cast<std::size_t>(nodeCount) * 2);
    const auto writeRoad = [&](int from, int to, bool oneWay) {
        const int lowerId = from < to ? from : to;
        const int higherId = from < to ? to : from;
        const std::uint64_t key =
            (static_cast<std::uint64_t>(lowerId) << 32U) |
            static_cast<std::uint32_t>(higherId);
        if (!roadPairs.insert(key).second) {
            return;
        }
        const std::size_t first = static_cast<std::size_t>(from - 1);
        const std::size_t second = static_cast<std::size_t>(to - 1);
        const double distance = roadDistanceKm(
            latitudes[first], longitudes[first], latitudes[second],
            longitudes[second]);
        edgesOutput << from << ',' << to << ',' << distance << ','
                    << speedDistribution(generator) << ','
                    << (oneWay ? 1 : 0) << '\n';
    };

    for (int id = 1; id <= nodeCount; ++id) {
        const int index = id - 1;
        const int row = index / columns;
        const int column = index % columns;
        if (column > 0) {
            writeRoad(id - 1, id, false);
        }
        if (row > 0) {
            writeRoad(id - columns, id, false);
        }
    }

    std::uniform_int_distribution<int> nodeDistribution(1, nodeCount);
    const int extraRoadCount = nodeCount / 5;
    for (int road = 0; road < extraRoadCount; ++road) {
        const int from = nodeDistribution(generator);
        const int to = nodeDistribution(generator);
        if (from != to) {
            writeRoad(from, to, directionDistribution(generator) == 0);
        }
    }

    if (!nodesOutput || !edgesOutput) {
        std::cerr << "Writing a CSV file failed.\n";
        return 1;
    }
    std::cout << "Generated " << nodeCount << " places and "
              << roadPairs.size() << " roads using seed " << seed << ".\n"
              << "Nodes: " << nodesPath << "\nRoads: " << edgesPath << '\n';
    return 0;
}
