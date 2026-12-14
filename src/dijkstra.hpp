#pragma once
#include <vector>

struct Edge {
    int to;
    int centimeters;
};
using Graph = std::vector<std::vector<Edge>>;

enum class Method { Scan, Heap };

struct Result {
    long long centimeters = -1; // unreachable
    std::vector<int> path;
    std::vector<int> settled;
    long long scanVisits = 0;
    int heapUpdates = 0;
    int edgesChecked = 0;
};

void addWalkway(Graph& graph, int a, int b, int centimeters);
Result shortestPath(const Graph& graph, int start, int goal, Method method);

// Break ties by smaller vertex ID. Keep the first equal-length path.
Result scanDijkstra(const Graph& graph, int start, int goal);
Result heapDijkstra(const Graph& graph, int start, int goal);
