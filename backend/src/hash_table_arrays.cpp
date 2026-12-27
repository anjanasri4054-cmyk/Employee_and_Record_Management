#include "../include/hash_table_arrays.hpp"
#include <cmath>
#include <sstream>

EmployeeHashTable::EmployeeHashTable(int capacity)
    : buckets_(nullptr), capacity_(capacity < 3 ? 11 : capacity), size_(0) {
    buckets_ = new HashNode*[capacity_];
    for (int i = 0; i < capacity_; ++i) buckets_[i] = nullptr;
}

EmployeeHashTable::~EmployeeHashTable() {
    freeAll();
}

void EmployeeHashTable::clear() {
    if (!buckets_) return;
    for (int i = 0; i < capacity_; ++i) {
        HashNode* cur = buckets_[i];
        while (cur) {
            HashNode* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
        buckets_[i] = nullptr;
    }
    size_ = 0;
}

bool EmployeeHashTable::insert(const Employee& emp, SimTrace* trace, bool* wasUpdate, bool* hadCollision) {
    int idx = hashFn(emp.id);
    if (trace) {
        std::ostringstream oss;
        oss << "hash(" << emp.id << ") = " << emp.id << " % " << capacity_ << " = " << idx;
        trace->add("HASH", oss.str(), emp.id);
    }

    HashNode* cur = buckets_[idx];
    while (cur) {
        if (cur->key == emp.id) {
            cur->value = emp;
            if (wasUpdate) *wasUpdate = true;
            if (hadCollision) *hadCollision = false;
            if (trace) trace->add("UPDATE", "Key already exists in bucket " + std::to_string(idx) + "; updated employee record.", emp.id);
            return true;
        }
        cur = cur->next;
    }

    bool collision = (buckets_[idx] != nullptr);
    if (hadCollision) *hadCollision = collision;
    if (wasUpdate) *wasUpdate = false;

    if (collision && trace) {
        trace->add("COLLISION", "Bucket " + std::to_string(idx) + " is occupied! Handling collision using separate chaining (prepend to linked list).", emp.id);
    }

    HashNode* node = new HashNode(emp.id, emp, buckets_[idx]);
    buckets_[idx] = node;
    ++size_;

    if (trace) {
        trace->add("INSERT", "Inserted Employee #" + std::to_string(emp.id) + " (" + emp.name + ") into bucket[" + std::to_string(idx) + "].", emp.id);
    }
    return true;
}

bool EmployeeHashTable::remove(int id, SimTrace* trace) {
    int idx = hashFn(id);
    if (trace) trace->add("HASH", "hash(" + std::to_string(id) + ") = " + std::to_string(idx), id);

    HashNode* cur = buckets_[idx];
    HashNode* prev = nullptr;
    while (cur) {
        if (cur->key == id) {
            if (prev) prev->next = cur->next;
            else buckets_[idx] = cur->next;
            delete cur;
            --size_;
            if (trace) trace->add("DELETE", "Removed Employee #" + std::to_string(id) + " from bucket[" + std::to_string(idx) + "].", id);
            return true;
        }
        if (trace) trace->add("PROBE", "Checked ID #" + std::to_string(cur->key) + " in chain, moving to next node.", cur->key);
        prev = cur;
        cur = cur->next;
    }
    if (trace) trace->add("NOT_FOUND", "Employee #" + std::to_string(id) + " not found in bucket[" + std::to_string(idx) + "].", id);
    return false;
}

const Employee* EmployeeHashTable::search(int id, SimTrace* trace) const {
    int idx = hashFn(id);
    if (trace) {
        trace->add("HASH", "hash(" + std::to_string(id) + ") = " + std::to_string(id) + " % " + std::to_string(capacity_) + " = " + std::to_string(idx), id);
    }
    HashNode* cur = buckets_[idx];
    int stepInChain = 0;
    while (cur) {
        ++stepInChain;
        if (cur->key == id) {
            if (trace) {
                trace->add("FOUND", "Found Employee #" + std::to_string(id) + " (" + cur->value.name + ") in bucket[" + std::to_string(idx) + "] at chain position " + std::to_string(stepInChain) + ".", id);
            }
            return &cur->value;
        }
        if (trace) {
            trace->add("COMPARE", "Chain node " + std::to_string(stepInChain) + " has ID #" + std::to_string(cur->key) + " != #" + std::to_string(id) + ". Following next pointer.", cur->key);
        }
        cur = cur->next;
    }
    if (trace) {
        trace->add("NOT_FOUND", "Reached end of chain in bucket[" + std::to_string(idx) + "]. Employee #" + std::to_string(id) + " does not exist.", id);
    }
    return nullptr;
}

Employee* EmployeeHashTable::searchMutable(int id) {
    int idx = hashFn(id);
    HashNode* cur = buckets_[idx];
    while (cur) {
        if (cur->key == id) return &cur->value;
        cur = cur->next;
    }
    return nullptr;
}

int EmployeeHashTable::collisionCount() const {
    int collisions = 0;
    for (int i = 0; i < capacity_; ++i) {
        int len = 0;
        HashNode* cur = buckets_[i];
        while (cur) { ++len; cur = cur->next; }
        if (len > 1) collisions += (len - 1);
    }
    return collisions;
}

JsonValue EmployeeHashTable::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("capacity", capacity_);
    obj.set("size", size_);
    obj.set("collisions", collisionCount());
    obj.set("loadFactor", loadFactor());

    JsonValue bucketsArr = JsonValue::array();
    for (int i = 0; i < capacity_; ++i) {
        JsonValue b = JsonValue::object();
        b.set("index", i);
        JsonValue chain = JsonValue::array();
        HashNode* cur = buckets_[i];
        while (cur) {
            JsonValue item = JsonValue::object();
            item.set("key", cur->key);
            item.set("name", cur->value.name);
            item.set("department", cur->value.department);
            item.set("salary", cur->value.salary);
            chain.push(item);
            cur = cur->next;
        }
        b.set("chain", chain);
        bucketsArr.push(b);
    }
    obj.set("buckets", bucketsArr);
    return obj;
}

namespace ArrayAlgorithms {

JsonValue slidingWindow(const DynamicArray<double>& arr, int k, const std::string& mode) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    int n = static_cast<int>(arr.size());

    if (n == 0 || k <= 0 || k > n) {
        res.set("error", "Window size k must satisfy 1 <= k <= array length.");
        return res;
    }

    double winSum = 0.0;
    for (int i = 0; i < k; ++i) winSum += arr[i];

    double bestSum = winSum;
    int bestStart = 0;

    auto makeWindowSnap = [&](int l, int r, double curSum) {
        JsonValue s = JsonValue::object();
        s.set("left", l);
        s.set("right", r);
        s.set("sum", curSum);
        s.set("average", curSum / k);
        return s;
    };

    trace.add("INIT", "Initial window [0.." + std::to_string(k - 1) + "] sum = " + std::to_string(winSum), -1, makeWindowSnap(0, k - 1, winSum));

    for (int i = k; i < n; ++i) {
        double removed = arr[i - k];
        double added = arr[i];
        winSum = winSum - removed + added;
        int start = i - k + 1;
        bool improved = (mode == "min_sum") ? (winSum < bestSum) : (winSum > bestSum);
        if (improved) {
            bestSum = winSum;
            bestStart = start;
        }
        std::ostringstream oss;
        oss << "Slide [" << start << ".." << i << "]: -" << removed << " +" << added
            << " => sum = " << winSum << (improved ? " (NEW BEST)" : "");
        trace.add(improved ? "BEST" : "SLIDE", oss.str(), -1, makeWindowSnap(start, i, winSum));
    }

    JsonValue inputArr = JsonValue::array();
    JsonValue windowArr = JsonValue::array();
    for (int i = 0; i < n; ++i) inputArr.push(arr[i]);
    for (int i = bestStart; i < bestStart + k; ++i) windowArr.push(arr[i]);

    res.set("input", inputArr);
    res.set("k", k);
    res.set("mode", mode);
    res.set("bestStart", bestStart);
    res.set("bestEnd", bestStart + k - 1);
    res.set("bestSum", bestSum);
    res.set("bestAverage", bestSum / k);
    res.set("bestWindow", windowArr);
    res.set("steps", trace.toJson());
    return res;
}

JsonValue twoPointer(const DynamicArray<double>& arr, double target) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    int n = static_cast<int>(arr.size());
    if (n < 2) {
        res.set("error", "At least 2 numbers are required for two-pointer search.");
        return res;
    }

    // Manual copy & insertion sort so input doesn't need to be pre-sorted
    DynamicArray<double> sorted = arr;
    for (int i = 1; i < n; ++i) {
        double key = sorted[i];
        int j = i - 1;
        while (j >= 0 && sorted[j] > key) {
            sorted[j + 1] = sorted[j];
            --j;
        }
        sorted[j + 1] = key;
    }

    JsonValue sortedJson = JsonValue::array();
    for (int i = 0; i < n; ++i) sortedJson.push(sorted[i]);
    trace.add("SORT", "Sorted array in ascending order for the two-pointer scan.", -1);

    int l = 0, r = n - 1;
    bool found = false;
    int foundL = -1, foundR = -1;
    while (l < r) {
        double sum = sorted[l] + sorted[r];
        JsonValue snap = JsonValue::object();
        snap.set("left", l);
        snap.set("right", r);
        snap.set("sum", sum);

        if (std::fabs(sum - target) < 1e-6) {
            trace.add("FOUND", "sorted[" + std::to_string(l) + "] + sorted[" + std::to_string(r) + "] = " + std::to_string(sum) + " == target!", -1, snap);
            found = true;
            foundL = l;
            foundR = r;
            break;
        } else if (sum < target) {
            trace.add("MOVE_LEFT", "Sum " + std::to_string(sum) + " < target " + std::to_string(target) + "; increment left pointer.", -1, snap);
            ++l;
        } else {
            trace.add("MOVE_RIGHT", "Sum " + std::to_string(sum) + " > target " + std::to_string(target) + "; decrement right pointer.", -1, snap);
            --r;
        }
    }

    if (!found) {
        trace.add("NOT_FOUND", "Pointers crossed without finding a pair summing to " + std::to_string(target) + ".");
    }

    res.set("sortedArray", sortedJson);
    res.set("target", target);
    res.set("found", found);
    if (found) {
        res.set("leftIndex", foundL);
        res.set("rightIndex", foundR);
        res.set("leftValue", sorted[foundL]);
        res.set("rightValue", sorted[foundR]);
    }
    res.set("steps", trace.toJson());
    return res;
}

JsonValue kadane(const DynamicArray<double>& arr) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    int n = static_cast<int>(arr.size());
    if (n == 0) {
        res.set("error", "Array cannot be empty for Kadane's algorithm.");
        return res;
    }

    double curSum = arr[0];
    double maxSum = arr[0];
    int curStart = 0, bestStart = 0, bestEnd = 0;

    JsonValue s0 = JsonValue::object();
    s0.set("index", 0); s0.set("curStart", 0); s0.set("curSum", curSum); s0.set("maxSum", maxSum);
    trace.add("INIT", "Initialize currentSum = maxSum = arr[0] = " + std::to_string(arr[0]), -1, s0);

    for (int i = 1; i < n; ++i) {
        std::string action = "EXTEND";
        if (arr[i] > curSum + arr[i]) {
            curSum = arr[i];
            curStart = i;
            action = "RESTART";
        } else {
            curSum += arr[i];
        }
        bool isBest = false;
        if (curSum > maxSum) {
            maxSum = curSum;
            bestStart = curStart;
            bestEnd = i;
            isBest = true;
            action = "NEW_MAX";
        }

        JsonValue snap = JsonValue::object();
        snap.set("index", i);
        snap.set("curStart", curStart);
        snap.set("curSum", curSum);
        snap.set("maxSum", maxSum);
        snap.set("bestStart", bestStart);
        snap.set("bestEnd", bestEnd);

        std::ostringstream oss;
        oss << "i=" << i << " (val=" << arr[i] << "): curSum=" << curSum
            << ", maxSum=" << maxSum << (isBest ? " [updated global max]" : "");
        trace.add(action, oss.str(), -1, snap);
    }

    JsonValue inputArr = JsonValue::array();
    JsonValue subArr = JsonValue::array();
    for (int i = 0; i < n; ++i) inputArr.push(arr[i]);
    for (int i = bestStart; i <= bestEnd; ++i) subArr.push(arr[i]);

    res.set("input", inputArr);
    res.set("maxSum", maxSum);
    res.set("startIndex", bestStart);
    res.set("endIndex", bestEnd);
    res.set("subarray", subArr);
    res.set("steps", trace.toJson());
    return res;
}

} // namespace ArrayAlgorithms
