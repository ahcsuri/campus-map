#include "dijkstra.hpp"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <random>
#include <stdexcept>

using Clock = std::chrono::steady_clock;

// Sparse grids keep the number of edges proportional to the number of vertices.
Graph makeGrid(int side) {
    Graph graph(side * side);
    std::mt19937 rng(212);
    for (int v = 0; v < side * side; ++v) {
        if (v % side) addWalkway(graph, v - 1, v, 100 + rng() % 100);
        if (v >= side) addWalkway(graph, v - side, v, 100 + rng() % 100);
    }
    return graph;
}

// Compare median search times between opposite corners of each grid.
int main() {
    std::cout << "vertices,edges,scan_us,heap_us\n";
    for (int side : {8, 16, 24, 32, 40, 48, 56, 64}) {
        const auto graph = makeGrid(side);
        const int n = side * side;
        std::vector<double> scan, heap;
        // One warm-up per method, then nine paired trials. Alternate execution order.
        for (int trial = 0; trial <= 9; ++trial) {
            long long expected = -1;
            for (int i = 0; i < 2; ++i) {
                auto method = (trial + i) % 2 ? Method::Scan : Method::Heap;
                auto start = Clock::now();
                auto route = shortestPath(graph, 0, n - 1, method);
                auto end = Clock::now();
                if (i == 0) expected = route.centimeters;
                if (expected < 0 || expected != route.centimeters)
                    throw std::logic_error("invalid benchmark result");
                double us = std::chrono::duration<double, std::micro>(end - start).count();
                if (trial > 0) (method == Method::Scan ? scan : heap).push_back(us);
            }
        }
        std::sort(scan.begin(), scan.end());
        std::sort(heap.begin(), heap.end());
        std::cout << n << ',' << 2 * side * (side - 1) << ',' << scan[4] << ',' << heap[4] << '\n';
    }
}
