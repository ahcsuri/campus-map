#include "min_heap.hpp"
#include <vector>
#include <stdexcept>

// Task 2. Implement the binary min-heap.
MinHeap::MinHeap(int vertices) {
    position.resize(vertices, -1);
}

bool MinHeap::empty() const {
    return heap.empty();
}

int MinHeap::size() const {
    return static_cast<int>(heap.size());
}

// Smaller distance wins; ties go to smaller vertex ID.
bool MinHeap::smaller(const Node& a, const Node& b) const {
    if (a.distance != b.distance) {
        return a.distance < b.distance;
    }

    return a.vertex < b.vertex;
}

void MinHeap::swapNodes(int a, int b) {
    std::swap(heap[a], heap[b]);

    position[heap[a].vertex] = a;
    position[heap[b].vertex] = b;
}

void MinHeap::heapifyUp(int index) {
    while (index > 0) {
        int parent = (index - 1) / 2;

        if (!smaller(heap[index], heap[parent])) {
            break;
        }

        swapNodes(index, parent);
        index = parent;
    }
}

void MinHeap::heapifyDown(int index) {
    int n = size();

    while (true) {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int smallest = index;

        if (left < n && smaller(heap[left], heap[smallest])) {
            smallest = left;
        }

        if (right < n && smaller(heap[right], heap[smallest])) {
            smallest = right;
        }

        if (smallest == index) {
            break;
        }

        swapNodes(index, smallest);
        index = smallest;
    }
}

// If the vertex is already in the heap, only keep the shorter distance.
void MinHeap::insertOrDecrease(int vertex, long long distance) {
    // Search for the vertex in the heap
    for (int i = 0; i < heap.size(); i++) {

        if (heap[i].vertex == vertex) {


            if (distance < heap[i].distance) {
                heap[i].distance = distance;

                heapifyUp(i);
            }
            return;
        }
    }

    Node node;
    node.vertex = vertex;
    node.distance = distance;

    heap.push_back(node);
    position[vertex] = static_cast<int>(heap.size()) - 1;
    heapifyUp(static_cast<int>(heap.size()) - 1);
}

// Remove the closest vertex and return its ID.
int MinHeap::extractMin() {

    if (heap.empty()) {
        throw std::out_of_range("Cannot extract from empty heap");
    }

    int minimum = heap[0].vertex;

    position[minimum] = -1;

    if (heap.size() == 1) {
        heap.pop_back();
        return minimum;
    }

    heap[0] = heap.back();
    heap.pop_back();

    position[heap[0].vertex] = 0;

    heapifyDown(0);

    return minimum;
}