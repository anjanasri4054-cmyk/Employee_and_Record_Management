#ifndef HEAPS_HPP
#define HEAPS_HPP

#include <string>
#include "dynamic_array.hpp"
#include "json.hpp"
#include "trace.hpp"

// Module 9: Binary Heap supporting both Min-Heap and Max-Heap modes (manual dynamic array)
class BinaryHeap {
private:
    int* data_;
    int size_;
    int capacity_;
    bool isMinHeap_;

    bool compare(int a, int b) const {
        return isMinHeap_ ? (a < b) : (a > b);
    }

    void ensureCapacity(int minCap);
    void swapAt(int i, int j);
    void siftUp(int idx, SimTrace* trace);
    void siftDown(int idx, int n, SimTrace* trace);
    JsonValue snapshotArray() const;

public:
    explicit BinaryHeap(bool isMinHeap = true, int initialCapacity = 16);
    ~BinaryHeap();
    BinaryHeap(const BinaryHeap&) = delete;
    BinaryHeap& operator=(const BinaryHeap&) = delete;

    void setMode(bool isMinHeap);
    bool isMinHeap() const { return isMinHeap_; }
    void clear();
    void insert(int value, SimTrace* trace = nullptr);
    bool extractRoot(int& outVal, std::string& error, SimTrace* trace = nullptr);
    bool deleteValue(int value, std::string& error, SimTrace* trace = nullptr);
    bool deleteAt(int index, int& removedVal, std::string& error, SimTrace* trace = nullptr);
    bool peek(int& outVal, std::string& error) const;
    void heapifyFrom(const DynamicArray<int>& values, SimTrace* trace = nullptr);

    int size() const { return size_; }
    bool isEmpty() const { return size_ == 0; }
    JsonValue toJson() const;
};

#endif // HEAPS_HPP
