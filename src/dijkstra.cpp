#include "dijkstra.hpp"
#include <stdexcept>

// Store both directions so we can walk either way.
void addWalkway(Graph& graph, int a, int b, int centimeters) {
    if (centimeters < 0) throw std::invalid_argument("negative distance");
    auto& from = graph.at(a);
    auto& to = graph.at(b);
    from.push_back({b, centimeters});
    to.push_back({a, centimeters});
}

// Check the endpoints before calling either version of Dijkstra.
Result shortestPath(const Graph& graph, int start, int goal, Method method) {
    const int n = static_cast<int>(graph.size());
    if (start < 0 || goal < 0 || start >= n || goal >= n)
        throw std::out_of_range("invalid endpoint");

    if (method == Method::Scan) return scanDijkstra(graph, start, goal);
    return heapDijkstra(graph, start, goal);
}
