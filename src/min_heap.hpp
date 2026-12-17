#pragma once
#include <vector>

class MinHeap {
private:
    struct Node {
        int vertex;
        long long distance;
    };

    std::vector<Node> heap;
    std::vector<int> position;

    bool smaller(const Node& a, const Node& b) const;

    void heapifyUp(int index);
    void heapifyDown(int index);

    void swapNodes(int a, int b);

public:
    explicit MinHeap(int vertices);
    bool empty() const;
    int size() const;
    // Keep one entry per vertex. Break ties by smaller ID.
    void insertOrDecrease(int vertex, long long distance);
    int extractMin();
};
