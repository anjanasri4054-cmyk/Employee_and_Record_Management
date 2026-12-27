#include "../include/priority_queue_sort.hpp"

// ==================== EmployeePriorityQueue (Max-Heap) ====================
EmployeePriorityQueue::EmployeePriorityQueue(int initialCapacity)
    : data_(nullptr), size_(0), capacity_(initialCapacity < 4 ? 16 : initialCapacity) {
    data_ = new Item[capacity_];
}

EmployeePriorityQueue::~EmployeePriorityQueue() { delete[] data_; }

void EmployeePriorityQueue::ensureCapacity(int minCap) {
    if (minCap <= capacity_) return;
    int newCap = capacity_ * 2;
    if (newCap < minCap) newCap = minCap;
    Item* next = new Item[newCap];
    for (int i = 0; i < size_; ++i) next[i] = data_[i];
    delete[] data_;
    data_ = next;
    capacity_ = newCap;
}

void EmployeePriorityQueue::swapAt(int i, int j) {
    Item tmp = data_[i];
    data_[i] = data_[j];
    data_[j] = tmp;
}

void EmployeePriorityQueue::siftUp(int idx, SimTrace* trace) {
    while (idx > 0) {
        int p = (idx - 1) / 2;
        if (data_[idx].priority > data_[p].priority) {
            if (trace) trace->add("SIFT_UP", data_[idx].name + " (" + std::to_string(data_[idx].priority) + ") bubbled above " + data_[p].name + " (" + std::to_string(data_[p].priority) + ")", data_[idx].employeeId);
            swapAt(idx, p);
            idx = p;
        } else {
            break;
        }
    }
}

void EmployeePriorityQueue::siftDown(int idx, SimTrace* trace) {
    while (true) {
        int l = 2 * idx + 1;
        int r = 2 * idx + 2;
        int best = idx;
        if (l < size_ && data_[l].priority > data_[best].priority) best = l;
        if (r < size_ && data_[r].priority > data_[best].priority) best = r;
        if (best != idx) {
            if (trace) trace->add("SIFT_DOWN", "Swapped " + data_[idx].name + " with higher-priority child " + data_[best].name, data_[best].employeeId);
            swapAt(idx, best);
            idx = best;
        } else {
            break;
        }
    }
}

void EmployeePriorityQueue::clear() { size_ = 0; }

void EmployeePriorityQueue::enqueue(const Item& item, SimTrace* trace) {
    ensureCapacity(size_ + 1);
    data_[size_] = item;
    if (trace) trace->add("ENQUEUE", "Enqueued Employee #" + std::to_string(item.employeeId) + " (" + item.name + ") with priority " + std::to_string(item.priority), item.employeeId);
    siftUp(size_, trace);
    ++size_;
}

bool EmployeePriorityQueue::dequeue(Item& outItem, std::string& error, SimTrace* trace) {
    if (size_ == 0) {
        error = "Priority queue is empty.";
        if (trace) trace->add("EMPTY", error);
        return false;
    }
    outItem = data_[0];
    data_[0] = data_[size_ - 1];
    --size_;
    if (trace) trace->add("PROCESS", "Processed highest-priority Employee #" + std::to_string(outItem.employeeId) + " (" + outItem.name + ", priority=" + std::to_string(outItem.priority) + ")", outItem.employeeId);
    if (size_ > 0) siftDown(0, trace);
    return true;
}

bool EmployeePriorityQueue::peek(Item& outItem, std::string& error) const {
    if (size_ == 0) { error = "Priority queue is empty."; return false; }
    outItem = data_[0];
    return true;
}

JsonValue EmployeePriorityQueue::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("size", size_);
    if (size_ > 0) obj.set("top", data_[0].toJson());
    JsonValue items = JsonValue::array();
    for (int i = 0; i < size_; ++i) items.push(data_[i].toJson());
    obj.set("items", items);
    return obj;
}

// ==================== Heap Sort Algorithm ====================
namespace HeapSortAlgorithm {

static JsonValue snap(int* a, int n) {
    JsonValue arr = JsonValue::array();
    for (int i = 0; i < n; ++i) arr.push(a[i]);
    return arr;
}

static void heapify(int* a, int n, int root, int totalN, bool ascending, SimTrace& trace, int& swaps) {
    int extreme = root;
    int l = 2 * root + 1;
    int r = 2 * root + 2;

    if (ascending) {
        if (l < n && a[l] > a[extreme]) extreme = l;
        if (r < n && a[r] > a[extreme]) extreme = r;
    } else {
        if (l < n && a[l] < a[extreme]) extreme = l;
        if (r < n && a[r] < a[extreme]) extreme = r;
    }

    if (extreme != root) {
        int tmp = a[root];
        a[root] = a[extreme];
        a[extreme] = tmp;
        ++swaps;
        trace.add("HEAPIFY_SWAP", "Swapped index " + std::to_string(root) + " (" + std::to_string(a[extreme]) + ") with index " + std::to_string(extreme) + " (" + std::to_string(a[root]) + ") within heap size " + std::to_string(n), -1, snap(a, totalN));
        heapify(a, n, extreme, totalN, ascending, trace, swaps);
    }
}

JsonValue sortWithSteps(const DynamicArray<int>& input, bool ascending) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    int n = static_cast<int>(input.size());
    if (n == 0) {
        res.set("error", "Provide at least one integer for Heap Sort.");
        return res;
    }

    int* a = new int[n];
    for (int i = 0; i < n; ++i) a[i] = input[i];
    res.set("input", snap(a, n));
    trace.add("INIT", std::string("Starting Heap Sort (") + (ascending ? "Ascending using Max-Heap" : "Descending using Min-Heap") + ") on " + std::to_string(n) + " elements.", -1, snap(a, n));

    int swaps = 0;
    // Phase 1: Build heap
    for (int i = n / 2 - 1; i >= 0; --i) {
        heapify(a, n, i, n, ascending, trace, swaps);
    }
    trace.add("HEAP_BUILT", "Initial heap constructed!", -1, snap(a, n));

    // Phase 2: Repeatedly extract root to end
    for (int i = n - 1; i > 0; --i) {
        int tmp = a[0];
        a[0] = a[i];
        a[i] = tmp;
        ++swaps;
        trace.add("EXTRACT_SWAP", "Placed root " + std::to_string(a[i]) + " into sorted position index " + std::to_string(i) + ".", -1, snap(a, n));
        heapify(a, i, 0, n, ascending, trace, swaps);
    }

    trace.add("DONE", "Heap Sort complete with " + std::to_string(swaps) + " total swaps.", -1, snap(a, n));
    res.set("ascending", ascending);
    res.set("swaps", swaps);
    res.set("sorted", snap(a, n));
    res.set("steps", trace.toJson());
    delete[] a;
    return res;
}

} // namespace HeapSortAlgorithm
