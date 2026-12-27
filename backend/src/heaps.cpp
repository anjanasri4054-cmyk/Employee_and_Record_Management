#include "../include/heaps.hpp"

BinaryHeap::BinaryHeap(bool isMinHeap, int initialCapacity)
    : data_(nullptr), size_(0), capacity_(initialCapacity < 4 ? 16 : initialCapacity), isMinHeap_(isMinHeap) {
    data_ = new int[capacity_];
}

BinaryHeap::~BinaryHeap() { delete[] data_; }

void BinaryHeap::ensureCapacity(int minCap) {
    if (minCap <= capacity_) return;
    int newCap = capacity_ * 2;
    if (newCap < minCap) newCap = minCap;
    int* next = new int[newCap];
    for (int i = 0; i < size_; ++i) next[i] = data_[i];
    delete[] data_;
    data_ = next;
    capacity_ = newCap;
}

void BinaryHeap::swapAt(int i, int j) {
    int tmp = data_[i];
    data_[i] = data_[j];
    data_[j] = tmp;
}

JsonValue BinaryHeap::snapshotArray() const {
    JsonValue arr = JsonValue::array();
    for (int i = 0; i < size_; ++i) arr.push(data_[i]);
    return arr;
}

void BinaryHeap::siftUp(int idx, SimTrace* trace) {
    while (idx > 0) {
        int parent = (idx - 1) / 2;
        if (compare(data_[idx], data_[parent])) {
            if (trace) {
                trace->add("SIFT_UP_SWAP", "Swapped index " + std::to_string(idx) + " (" + std::to_string(data_[idx]) + ") with parent index " + std::to_string(parent) + " (" + std::to_string(data_[parent]) + ")", data_[idx], snapshotArray());
            }
            swapAt(idx, parent);
            idx = parent;
        } else {
            break;
        }
    }
}

void BinaryHeap::siftDown(int idx, int n, SimTrace* trace) {
    while (true) {
        int left = 2 * idx + 1;
        int right = 2 * idx + 2;
        int target = idx;

        if (left < n && compare(data_[left], data_[target])) target = left;
        if (right < n && compare(data_[right], data_[target])) target = right;

        if (target != idx) {
            if (trace) {
                trace->add("SIFT_DOWN_SWAP", "Swapped index " + std::to_string(idx) + " (" + std::to_string(data_[idx]) + ") with child index " + std::to_string(target) + " (" + std::to_string(data_[target]) + ")", data_[target], snapshotArray());
            }
            swapAt(idx, target);
            idx = target;
        } else {
            break;
        }
    }
}

void BinaryHeap::setMode(bool isMinHeap) {
    if (isMinHeap_ == isMinHeap) return;
    isMinHeap_ = isMinHeap;
    for (int i = size_ / 2 - 1; i >= 0; --i) siftDown(i, size_, nullptr);
}

void BinaryHeap::clear() { size_ = 0; }

void BinaryHeap::insert(int value, SimTrace* trace) {
    ensureCapacity(size_ + 1);
    data_[size_] = value;
    int insertedIdx = size_;
    ++size_;
    if (trace) trace->add("INSERT", "Appended " + std::to_string(value) + " at index " + std::to_string(insertedIdx) + ". Running sift-up.", value, snapshotArray());
    siftUp(insertedIdx, trace);
    if (trace) trace->add("DONE", "Heap property restored after inserting " + std::to_string(value) + ".", value, snapshotArray());
}

bool BinaryHeap::extractRoot(int& outVal, std::string& error, SimTrace* trace) {
    if (size_ == 0) {
        error = std::string(isMinHeap_ ? "Min" : "Max") + " heap is empty.";
        if (trace) trace->add("EMPTY", error);
        return false;
    }
    outVal = data_[0];
    data_[0] = data_[size_ - 1];
    --size_;
    if (trace) {
        trace->add("EXTRACT", std::string("Extracted root ") + std::to_string(outVal) + (size_ > 0 ? ". Moved last element " + std::to_string(data_[0]) + " to root; running sift-down." : ". Heap is now empty."), outVal, snapshotArray());
    }
    if (size_ > 0) siftDown(0, size_, trace);
    return true;
}

bool BinaryHeap::deleteAt(int index, int& removedVal, std::string& error, SimTrace* trace) {
    if (index < 0 || index >= size_) {
        error = "Index out of bounds for heap deletion.";
        return false;
    }
    removedVal = data_[index];
    data_[index] = data_[size_ - 1];
    --size_;
    if (trace) trace->add("DELETE", "Deleted value " + std::to_string(removedVal) + " at index " + std::to_string(index) + "; restoring heap property.", removedVal, snapshotArray());
    if (index < size_) {
        siftUp(index, trace);
        siftDown(index, size_, trace);
    }
    return true;
}

bool BinaryHeap::deleteValue(int value, std::string& error, SimTrace* trace) {
    for (int i = 0; i < size_; ++i) {
        if (data_[i] == value) {
            int removed = 0;
            return deleteAt(i, removed, error, trace);
        }
    }
    error = "Value " + std::to_string(value) + " not found in heap.";
    if (trace) trace->add("NOT_FOUND", error);
    return false;
}

bool BinaryHeap::peek(int& outVal, std::string& error) const {
    if (size_ == 0) { error = "Heap is empty."; return false; }
    outVal = data_[0];
    return true;
}

void BinaryHeap::heapifyFrom(const DynamicArray<int>& values, SimTrace* trace) {
    clear();
    ensureCapacity(static_cast<int>(values.size()) + 1);
    for (size_t i = 0; i < values.size(); ++i) data_[size_++] = values[i];
    if (trace) trace->add("INIT", "Loaded " + std::to_string(size_) + " elements. Running Floyd's O(n) bottom-up heapify.", -1, snapshotArray());
    for (int i = size_ / 2 - 1; i >= 0; --i) {
        if (trace) trace->add("HEAPIFY_NODE", "Sifting down subtree rooted at index " + std::to_string(i) + " (val=" + std::to_string(data_[i]) + ")", data_[i], snapshotArray());
        siftDown(i, size_, trace);
    }
    if (trace) trace->add("DONE", "Heapify complete!", -1, snapshotArray());
}

JsonValue BinaryHeap::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("mode", isMinHeap_ ? "min" : "max");
    obj.set("size", size_);
    if (size_ > 0) obj.set("root", data_[0]);
    obj.set("array", snapshotArray());

    // Parent-child relationship table
    JsonValue links = JsonValue::array();
    for (int i = 0; i < size_; ++i) {
        int l = 2 * i + 1;
        int r = 2 * i + 2;
        if (l < size_ || r < size_) {
            JsonValue row = JsonValue::object();
            row.set("index", i);
            row.set("value", data_[i]);
            if (l < size_) row.set("left", data_[l]);
            if (r < size_) row.set("right", data_[r]);
            links.push(row);
        }
    }
    obj.set("relationships", links);
    return obj;
}
