#include "dijkstra.hpp"
#include "min_heap.hpp"
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc != 2) return 1;
    std::string test = argv[1];

    try {
        if (test == "heap") {
            MinHeap heap(3);
            heap.insertOrDecrease(0, 500);
            heap.insertOrDecrease(1, 200);
            heap.insertOrDecrease(0, 100);
            return heap.size() == 2 && heap.extractMin() == 0 ? 0 : 1;
        }

        // The walk through 1 is shorter than the direct path.
        Graph graph(3);
        addWalkway(graph, 0, 2, 500);
        addWalkway(graph, 0, 1, 100);
        addWalkway(graph, 1, 2, 200);

        auto method = test == "scan" ? Method::Scan : Method::Heap;
        auto route = shortestPath(graph, 0, 2, method);
        return route.centimeters == 300 && route.path == std::vector<int>{0, 1, 2} ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
