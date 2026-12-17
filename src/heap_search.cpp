
#include "dijkstra.hpp"
#include "min_heap.hpp"
#include <stdexcept>
#include <limits>
#include <algorithm>

// Task 3. Find the shortest walk using your team's MinHeap.
Result heapDijkstra(const Graph& graph, int start, int goal) {
    int n = graph.size();

    if (start < 0 || start >= n || goal < 0 || goal >= n) {
        throw std::out_of_range("Invalid start or goal vertex");
    }

    Result result;

    vector<long long> distance(n, numeric_limits<long long>::max());
    vector<int> previous(n, -1);
    vector<bool> visited(n, false);

    MinHeap heap;

    distance[start] = 0;
    heap.insertOrDecrease(start, 0);
    result.heapUpdates++;

    while (!heap.isEmpty()) {
        int current = heap.extractMin();

        if (visited[current]) {
            continue;
        }

        visited[current] = true;
        result.settled.push_back(current);

        if (current == goal) {
            break;
        }

        for (const Edge& edge : graph[current]) {
            result.edgesChecked++;

            if (visited[edge.to]) {
                continue;
            }

            long long newDistance =
                distance[current] + edge.centimeters;

            if (newDistance < distance[edge.to]) {
                distance[edge.to] = newDistance;
                previous[edge.to] = current;

                heap.insertOrDecrease(edge.to, newDistance);
                result.heapUpdates++;
            }
        }
    }

    if (distance[goal] == numeric_limits<long long>::max()) {
        return result;
    }

    result.centimeters = distance[goal];

    for (int vertex = goal; vertex != -1; vertex = previous[vertex]) {
        result.path.push_back(vertex);
    }

    reverse(result.path.begin(), result.path.end());

    return result;
}
