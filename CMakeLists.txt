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
target_compile_options(smart_route_finder PRIVATE -Wall -Wextra -Wpedantic)
