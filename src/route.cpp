#include "dijkstra.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <string>

using Clock = std::chrono::steady_clock;

// Write the vertex IDs as a JSON array for the server.
void printArray(const std::vector<int>& values) {
    std::cout << '[';
    for (size_t i = 0; i < values.size(); ++i) {
        if (i) std::cout << ',';
        std::cout << values[i];
    }
    std::cout << ']';
}

// Read "vertices edges start goal", then one "from to centimeters" per walkway.
int main() {
    try {
        int n, m, start, goal;
        if (!(std::cin >> n >> m >> start >> goal) || n < 1 || m < 0)
            throw std::invalid_argument("expected vertices edges start goal");
        Graph graph(n);
        for (int i = 0; i < m; ++i) {
            int a, b, weight;
            if (!(std::cin >> a >> b >> weight)) throw std::invalid_argument("missing edge");
            addWalkway(graph, a, b, weight);
        }
        auto before = Clock::now();
        Result scan = shortestPath(graph, start, goal, Method::Scan);
        auto middle = Clock::now();
        Result heap = shortestPath(graph, start, goal, Method::Heap);
        auto after = Clock::now();
        if (scan.centimeters != heap.centimeters || scan.path != heap.path ||
            scan.settled != heap.settled)
            throw std::logic_error("algorithms disagree");

        using Micros = std::chrono::duration<double, std::micro>;
        std::cout << "{\"centimeters\":" << heap.centimeters
                  << ",\"scanUs\":" << Micros(middle - before).count()
                  << ",\"heapUs\":" << Micros(after - middle).count()
                  << ",\"scanVisits\":" << scan.scanVisits
                  << ",\"updates\":" << heap.heapUpdates
                  << ",\"edgesChecked\":" << heap.edgesChecked
                  << ",\"path\":";
        printArray(heap.path);
        std::cout << ",\"settled\":";
        printArray(heap.settled);
        std::cout << "}\n";
    } catch (const std::exception& error) {
        if (std::string(error.what()).rfind("TODO:", 0) == 0) {
            std::cout << "{\"pending\":true}\n";
            return 0;
        }
        std::cerr << error.what() << '\n';
        return 1;
    }
}
