#include "min_heap.hpp"
#include <stdexcept>

// Task 2. Implement the binary min-heap.
MinHeap::MinHeap(int /*vertices*/) {
    throw std::logic_error("TODO: MinHeap constructor");
}

bool MinHeap::empty() const {
    if (heap.size() == 0) {
        return true;
    } else {
        return false;
    }
}

int MinHeap::size() const {
    return heap.size();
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

    insert(node);
}

// Remove the closest vertex and return its ID.
int MinHeap::extractMin() {
    int minimum = heap[0].vertex;

    heap[0] = heap.back();
    heap.pop_back();

    if (!heap.empty()) {
        heapifyDown(0);
    }

    return minimum;
}