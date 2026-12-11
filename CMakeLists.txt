cmake_minimum_required(VERSION 3.16)
project(SmartRouteFinder LANGUAGES CXX)
include(CTest)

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

if(BUILD_TESTING)
    add_executable(route_tests
        tests/test_routes.cpp
        src/graph.cpp
        src/dijkstra.cpp
        src/astar.cpp
        src/bfs.cpp
        src/alternative.cpp
        src/tsp.cpp
    )
    target_include_directories(route_tests PRIVATE src)
    add_test(NAME route_tests COMMAND route_tests)
endif()

if(MSVC)
    foreach(target smart_route_finder graph_generator route_benchmark)
        target_compile_options(${target} PRIVATE /W4)
    endforeach()
    if(BUILD_TESTING)
        target_compile_options(route_tests PRIVATE /W4 /UNDEBUG)
    endif()
else()
    foreach(target smart_route_finder graph_generator route_benchmark)
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endforeach()
    if(BUILD_TESTING)
        target_compile_options(route_tests PRIVATE
            -Wall -Wextra -Wpedantic -UNDEBUG
        )
    endif()
endif()
