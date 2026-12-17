#include "dijkstra.hpp"
#include <stdexcept>
#include <vector>
#include <limits>
#include <algorithm>

// Task 1. Find the shortest walk using a full vertex scan.
Result scanDijkstra(const Graph& graph, int start, int goal) {
    int n = graph.size();

    if (start < 0 || start >= n || goal < 0 || goal >= n) {
        throw std::out_of_range("Invalid start or goal vertex");
    }

    Result result;

    std::vector<long long> distance(n, std::numeric_limits<long long>::max());
    std::vector<int> previous(n, -1);
    std::vector<bool> visited(n, false);

    distance[start] = 0;

    while (true) {
        int current = -1;

        // Find the unvisited vertex with the smallest distance.
        for (int i = 0; i < n; i++) {
            result.scanVisits++;

            if (!visited[i] &&
                distance[i] != std::numeric_limits<long long>::max() &&
                (current == -1 || distance[i] < distance[current])) {
                current = i;
            }
        }

        // No reachable unvisited vertices remain.
        if (current == -1) {
            break;
        }

        visited[current] = true;
        result.settled.push_back(current);

        if (current == goal) {
            break;
        }

        // Relax all outgoing edges.
        for (const Edge& edge : graph[current]) {
            result.edgesChecked++;

            long long newDistance =
                distance[current] + edge.centimeters;

            if (newDistance < distance[edge.to]) {
                distance[edge.to] = newDistance;
                previous[edge.to] = current;
            }
        }
    }

    // Goal is unreachable.
    if (distance[goal] == std::numeric_limits<long long>::max()) {
        return result;
    }

    result.centimeters = distance[goal];

    // Reconstruct the path from goal back to start.
    for (int vertex = goal; vertex != -1; vertex = previous[vertex]) {
        result.path.push_back(vertex);
    }

    reverse(result.path.begin(), result.path.end());

    return result;
}
