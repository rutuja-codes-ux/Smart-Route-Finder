cmake_minimum_required(VERSION 3.16)
project(SmartRouteFinder LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(smart_route_finder
    src/main.cpp
    src/graph.cpp
    src/dijkstra.cpp
    src/astar.cpp
    src/bfs.cpp
    src/alternative.cpp
    src/tsp.cpp
)

add_executable(graph_generator tools/generate_graph.cpp)
add_executable(route_benchmark
    tools/benchmark.cpp
    src/graph.cpp
    src/dijkstra.cpp
    src/astar.cpp
)
target_include_directories(route_benchmark PRIVATE src)

foreach(target smart_route_finder graph_generator route_benchmark)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endforeach()
