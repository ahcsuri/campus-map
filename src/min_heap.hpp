#pragma once

class MinHeap {
private:
    // Task 2. Choose your data members and helper methods.

public:
    explicit MinHeap(int vertices);
    bool empty() const;
    int size() const;
    // Keep one entry per vertex. Break ties by smaller ID.
    void insertOrDecrease(int vertex, long long distance);
    int extractMin();
};
