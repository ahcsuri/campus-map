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

The project is implemented in C++.

The graph representation and shared shortest-path functionality are declared in `dijkstra.hpp` and implemented in the corresponding source files.

The Scan Dijkstra implementation is contained in `scan.cpp`.

The heap-based implementation is contained in `heap_search.cpp`.

The custom MinHeap is implemented in `min_heap.hpp` and `min_heap.cpp`.

The application and benchmark have separate entry points so they can be compiled and run independently.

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

## 7. Analysis

The results show that the heap-based implementation performs significantly better as the graph increases in size.

Scan-based Dijkstra repeatedly searches through the vertices to find the next smallest tentative distance. This results in a time complexity of approximately O(V² + E).

The heap-based implementation uses a priority queue to efficiently select the next vertex. Its expected complexity with a binary heap is approximately O((V + E) log V), assuming efficient heap updates.

The performance difference becomes more significant as the number of vertices increases.

The results demonstrate that choosing an appropriate data structure can substantially improve the runtime of an algorithm without changing the underlying shortest-path problem.

## 8. Limitations and Future Work

Possible improvements include:
- Adding a more detailed graphical campus map
- Displaying routes visually between buildings
- Using real campus walkway measurements

## 9. Conclusion

This project applies graph representation, Dijkstra's algorithm, and a custom binary MinHeap to a campus navigation problem.

The comparison between scan-based and heap-based Dijkstra demonstrates the impact of data structure selection on algorithm performance.

The benchmark results show that the MinHeap implementation can significantly reduce runtime on larger graphs while still solving the same shortest-path problem.
