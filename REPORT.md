# Campus Shortest Path Navigation
## Data Structures and Algorithms Final Project Report

## 1. Problem and Motivation

Navigating a campus involves moving between buildings and locations using connecting walkways. Finding a short route can be represented as a graph problem.

The goal of this project is to develop a C++ application that calculates the shortest walking distance between two campus locations. The project also investigates how the choice of data structure affects the efficiency of shortest-path computation.

## 2. Proposed Solution

The campus is represented as a weighted graph. Each vertex represents a campus location, and each edge represents a walkway connecting two locations. The edge weight stores the distance of that walkway.

The application uses Dijkstra's algorithm to determine the shortest path between a starting location and a destination.

Two implementations are compared:

1. Scan-based Dijkstra, which searches through the vertices to find the next smallest tentative distance.
2. MinHeap-based Dijkstra, which uses a binary MinHeap to efficiently retrieve the vertex with the smallest tentative distance.

Both implementations aim to calculate the same shortest-path distance.

## 3. Data Structures and Algorithms

### Weighted Graph

The graph is represented using an adjacency list implemented as a vector of vectors.

Each edge stores:
- The destination vertex
- The distance in centimeters

This representation is suitable for a sparse graph because it stores only existing connections instead of every possible vertex-to-vertex connection.

### Dijkstra's Algorithm

Dijkstra's algorithm calculates the shortest distance from a starting vertex to a destination vertex.

The algorithm maintains:
- A distance array containing the best known distance to each vertex
- A previous-vertex array used to reconstruct the route
- A visited or settled collection tracking processed vertices

When a shorter route to a neighboring vertex is found, its distance and predecessor are updated.

### Binary MinHeap

The MinHeap is used by the heap-based Dijkstra implementation to select the vertex with the smallest tentative distance.

The heap maintains priority ordering so the minimum can be retrieved efficiently. This avoids repeatedly scanning every vertex to determine which one should be processed next.

## 4. Implementation

The routing algorithms and local server are implemented in C++. Students and visitors can select two locations on a map of URI's Kingston campus, close a walkway or choose to avoid stairs.

The [Python import script](tools/import_osm.py) converts [OpenStreetMap data](data/README.md) into two files. The browser draws the background from `map.json`. The walking network in `campus.json` contains 2,117 vertices, 2,389 two-way walkway segments and 47 named locations. The application uses the saved files, so running the map does not require Python.

The graph and the shared `shortestPath` function are declared in [dijkstra.hpp](src/dijkstra.hpp). The function calls either the scan in [scan.cpp](src/scan.cpp) or the heap search in [heap_search.cpp](src/heap_search.cpp). The custom MinHeap is implemented in `min_heap.hpp` and `min_heap.cpp`.

When a user selects a route, [app.js](web/app.js) sends the endpoints and any restrictions to `/route`. The [C++ server](src/server.cpp) passes the request to [route.cpp](src/route.cpp), which leaves out closed walkways and any stairs the user wants to avoid. Both searches run on the same graph. The server returns the path, distance, order of settled vertices and timing results as JSON. JavaScript draws the path and lets the user replay the search.

The application and benchmark have separate entry points so they can be compiled and run independently.

### Testing

All three [routing tests](tests/routing_tests.cpp) passed. The heap test checks that lowering a distance changes the minimum without adding a duplicate. The two search tests use a 500 cm direct path and a shorter path through a third vertex. Both searches returned the expected route, 0 → 1 → 2, and the correct distance of 300 cm. For each map request, the server also checks that both searches agree on the distance, path and order of settled vertices.

## 5. Baseline and Evaluation Plan

The scan-based Dijkstra implementation serves as the baseline for evaluating the heap-based implementation.

Both implementations are tested on graphs of increasing size.

The benchmark records:
- Number of vertices
- Number of edges
- Scan Dijkstra runtime
- MinHeap Dijkstra runtime

Runtime is measured in microseconds.

The purpose of the evaluation is to compare how the two implementations scale as the number of vertices and edges increases.

## 6. Experimental Results

The [benchmark](benchmarks/benchmark.cpp) searches between opposite corners of each weighted square grid. It runs each method once to warm up, then times nine runs per method, alternating which one runs first. It checks that both distances agree and reports each method's median search time. The timer excludes grid construction and map drawing.

| Vertices | Edges | Scan (µs) | MinHeap (µs) |
|---:|---:|---:|---:|
| 64 | 112 | 138.705 | 39.916 |
| 256 | 480 | 3,321.62 | 269.461 |
| 576 | 1,104 | 13,683.1 | 584.035 |
| 1,024 | 1,984 | 32,887.2 | 886.585 |
| 1,600 | 3,120 | 73,617 | 1,388.87 |
| 2,304 | 4,512 | 142,326 | 2,039.8 |
| 3,136 | 6,160 | 259,803 | 2,976.41 |
| 4,096 | 8,064 | 457,065 | 4,619.91 |

At 4,096 vertices, Scan Dijkstra required approximately 457 milliseconds, while MinHeap Dijkstra required approximately 4.62 milliseconds.

The MinHeap implementation was approximately 99 times faster in this benchmark.

![Median search time on eight grid sizes. The MinHeap took less time than the scan at every size.](benchmarks/report-results.svg)

*Figure 1. Median search time versus the number of vertices. Each step up the vertical axis represents a tenfold increase in time. This scale keeps both methods visible as the gap grows.*

## 7. Analysis

Let $n$ be the number of vertices. The campus graph and the test grids are sparse. For this analysis, the number of walkways grows at most linearly with $n$.

**Scan-based Dijkstra.** Each scan checks all $n$ vertices to select the next one. The search can repeat this step $n$ times. Each walkway appears in two adjacency lists, so checking all the neighbors adds only linear work on these graphs. The worst-case running time is $\mathcal{O}(n^2)$.

**MinHeap-based Dijkstra.** Removing the minimum takes $\mathcal{O}(\log n)$ time because the replacement entry moves down at most one branch of the tree. When a shorter route is found, [`insertOrDecrease`](src/min_heap.cpp) scans the heap to find the vertex before moving it up. That lookup can take $\mathcal{O}(n)$ time. Each edge can cause at most one successful update in this undirected graph, so the search makes $\mathcal{O}(n)$ updates on these sparse graphs. This gives the current implementation an upper bound of $\mathcal{O}(n^2)$.

The MinHeap took less time at all eight grid sizes even though the two methods have the same upper bound. On the first step of the largest grid, the scan checks 4,096 vertices. The heap contains only the starting vertex. As the search continues, the heap holds only the vertices that have been reached but have yet to be settled. The measured speedup applies to the search itself. The map runs both searches on each request so users can compare them.

**Space.** The adjacency lists use $\mathcal{O}(n)$ space on these sparse graphs. Both searches use $\mathcal{O}(n)$ additional space for distances, predecessors, visited flags and results. The heap stores at most one entry per vertex, so it stays within the same space bound.

## 8. Limitations and Future Work

The map estimates building entrances and only filters stairs marked in the data. For example, the only mapped connection to Lippitt Hall is a stairway. Choosing **Avoid stairs** removes that connection, so the application cannot find a route there. Verifying entrances and additional paths on campus would make the map more reliable. The current closures are simulated and could be updated using campus construction notices.

The MinHeap already tracks each vertex's index in the `position` array. Using `position[vertex]` directly would make the lookup $\mathcal{O}(1)$ and bring the update cost down to $\mathcal{O}(\log n)$. That would give the heap search a time bound of $\mathcal{O}(n \log n)$ on these sparse graphs. We could then repeat the same benchmark to measure the effect of that change.

## 9. Conclusion

This project applies graph representation, Dijkstra's algorithm, and a custom binary MinHeap to a campus navigation problem.

The comparison between scan-based and heap-based Dijkstra demonstrates the impact of data structure selection on algorithm performance.

The benchmark results show that the MinHeap implementation can significantly reduce runtime on larger graphs while still solving the same shortest-path problem.

## 10. AI Usage

An AI assistant generated the prototype, including the map interface, data importer, server, tests and benchmark code. We discarded the generated routing code and switched to Assignment 3's C++ server design so the map could run without Python. The assistant also helped edit the report and plot the benchmark results.

## 11. Contributions

- **Charlie Allenson** implemented both versions of Dijkstra's algorithm and the binary min-heap, and submitted the main report and benchmark results.
- **Ashtin Horton** directed the map and test setup through AI prompts and requested the switch from Python to the C++ server.
