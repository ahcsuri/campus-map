#include "min_heap.hpp"
#include <stdexcept>

// Task 2. Implement the binary min-heap.
MinHeap::MinHeap(int /*vertices*/) {
    throw std::logic_error("TODO: MinHeap constructor");
}

bool MinHeap::empty() const {
    throw std::logic_error("TODO: empty");
}

int MinHeap::size() const {
    throw std::logic_error("TODO: size");
}

// If the vertex is already in the heap, only keep the shorter distance.
void MinHeap::insertOrDecrease(int /*vertex*/, long long /*distance*/) {
    throw std::logic_error("TODO: insertOrDecrease");
}

// Remove the closest vertex and return its ID.
int MinHeap::extractMin() {
    throw std::logic_error("TODO: extractMin");
}
