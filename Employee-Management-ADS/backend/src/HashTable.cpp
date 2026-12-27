#include "../include/HashTable.h"
#include <chrono>

namespace ads {

HashTable::HashTable(int capacity)
    : buckets_(nullptr), capacity_(capacity < 5 ? 17 : capacity), size_(0) {
    buckets_ = new Node*[capacity_];
    for (int i = 0; i < capacity_; ++i) buckets_[i] = nullptr;
}

HashTable::~HashTable() {
    freeBuckets();
}

void HashTable::freeBuckets() {
    if (!buckets_) return;
    for (int i = 0; i < capacity_; ++i) {
        Node* cur = buckets_[i];
        while (cur) {
            Node* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
        buckets_[i] = nullptr;
    }
    delete[] buckets_;
    buckets_ = nullptr;
    size_ = 0;
}

void HashTable::clear() {
    if (!buckets_) return;
    for (int i = 0; i < capacity_; ++i) {
        Node* cur = buckets_[i];
        while (cur) {
            Node* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
        buckets_[i] = nullptr;
    }
    size_ = 0;
    totalCollisions_ = 0;
    lastProbes_ = 0;
}

int HashTable::hashFunction(int key) const {
    // Simple deterministic modulo hash ideal for live explanation:
    // h(k) = |k| % capacity
    long long k = static_cast<long long>(key);
    if (k < 0) k = -k;
    return static_cast<int>(k % capacity_);
}

bool HashTable::insert(const Employee& emp, OperationMetrics* m) {
    auto t0 = std::chrono::steady_clock::now();
    int idx = hashFunction(emp.id);
    int probes = 0;

    if (m) m->addEvent("HASH", "h(" + std::to_string(emp.id) + ") = " + std::to_string(emp.id) + " % " + std::to_string(capacity_) + " = bucket[" + std::to_string(idx) + "]", emp.id);

    Node* cur = buckets_[idx];
    while (cur) {
        ++probes;
        if (cur->key == emp.id) {
            if (m) {
                m->comparisons = probes;
                m->nodesVisited = probes;
                m->success = false;
                m->message = "Duplicate Employee ID #" + std::to_string(emp.id) + " rejected in Hash Table.";
                m->addEvent("DUPLICATE", m->message, emp.id);
            }
            return false;
        }
        cur = cur->next;
    }

    if (buckets_[idx] != nullptr) {
        ++totalCollisions_;
        if (m) m->addEvent("COLLISION", "Bucket[" + std::to_string(idx) + "] is occupied — chaining Employee #" + std::to_string(emp.id) + " at head.", emp.id);
    }

    buckets_[idx] = new Node(emp.id, emp, buckets_[idx]);
    ++size_;
    lastProbes_ = probes + 1;

    auto t1 = std::chrono::steady_clock::now();
    if (m) {
        m->comparisons = probes + 1;
        m->nodesVisited = probes + 1;
        m->success = true;
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
        m->message = "Inserted #" + std::to_string(emp.id) + " into bucket[" + std::to_string(idx) + "].";
        m->addEvent("INSERT", m->message, emp.id);
    }
    return true;
}

bool HashTable::update(const Employee& emp, OperationMetrics* m) {
    auto t0 = std::chrono::steady_clock::now();
    int idx = hashFunction(emp.id);
    int probes = 0;
    Node* cur = buckets_[idx];
    while (cur) {
        ++probes;
        if (cur->key == emp.id) {
            cur->value = emp;
            auto t1 = std::chrono::steady_clock::now();
            if (m) {
                m->success = true;
                m->found = true;
                m->comparisons = probes;
                m->nodesVisited = probes;
                m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
                m->message = "Updated #" + std::to_string(emp.id) + " in bucket[" + std::to_string(idx) + "].";
                m->addEvent("UPDATE", m->message, emp.id);
            }
            return true;
        }
        cur = cur->next;
    }
    if (m) {
        m->success = false;
        m->found = false;
        m->comparisons = probes;
        m->message = "Employee #" + std::to_string(emp.id) + " not found in Hash Table.";
    }
    return false;
}

bool HashTable::remove(int id, OperationMetrics* m) {
    auto t0 = std::chrono::steady_clock::now();
    int idx = hashFunction(id);
    int probes = 0;
    Node* cur = buckets_[idx];
    Node* prev = nullptr;

    if (m) m->addEvent("HASH", "h(" + std::to_string(id) + ") = bucket[" + std::to_string(idx) + "]", id);

    while (cur) {
        ++probes;
        if (cur->key == id) {
            if (prev) prev->next = cur->next;
            else buckets_[idx] = cur->next;
            delete cur;
            --size_;
            auto t1 = std::chrono::steady_clock::now();
            if (m) {
                m->success = true;
                m->found = true;
                m->comparisons = probes;
                m->nodesVisited = probes;
                m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
                m->message = "Deleted #" + std::to_string(id) + " from bucket[" + std::to_string(idx) + "].";
                m->addEvent("DELETE", m->message, id);
            }
            return true;
        }
        prev = cur;
        cur = cur->next;
    }

    auto t1 = std::chrono::steady_clock::now();
    if (m) {
        m->success = false;
        m->found = false;
        m->comparisons = probes;
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
        m->message = "Employee #" + std::to_string(id) + " not found in Hash Table.";
        m->addEvent("NOT_FOUND", m->message, id);
    }
    return false;
}

const Employee* HashTable::search(int id, OperationMetrics* m) const {
    auto t0 = std::chrono::steady_clock::now();
    int idx = hashFunction(id);
    int probes = 0;

    if (m) m->addEvent("HASH", "Computed bucket = " + std::to_string(id) + " % " + std::to_string(capacity_) + " = " + std::to_string(idx), id);

    Node* cur = buckets_[idx];
    while (cur) {
        ++probes;
        if (m) {
            m->nodesVisited = probes;
            m->searchPath.push_back(cur->key);
        }
        if (cur->key == id) {
            auto t1 = std::chrono::steady_clock::now();
            if (m) {
                m->found = true;
                m->success = true;
                m->comparisons = probes;
                m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
                m->message = "Found #" + std::to_string(id) + " in bucket[" + std::to_string(idx) + "] after " + std::to_string(probes) + " comparison(s).";
                m->addEvent("FOUND", m->message, id);
            }
            return &cur->value;
        }
        if (m) m->addEvent("COMPARE", "Checked chain node #" + std::to_string(cur->key) + " != #" + std::to_string(id), cur->key);
        cur = cur->next;
    }

    auto t1 = std::chrono::steady_clock::now();
    if (m) {
        m->found = false;
        m->comparisons = probes;
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
        m->message = "Employee #" + std::to_string(id) + " not found in bucket[" + std::to_string(idx) + "].";
        m->addEvent("NOT_FOUND", m->message, id);
    }
    return nullptr;
}

int HashTable::bucketCollisions() const {
    int c = 0;
    for (int i = 0; i < capacity_; ++i) {
        int len = 0;
        for (Node* cur = buckets_[i]; cur; cur = cur->next) ++len;
        if (len > 1) c += (len - 1);
    }
    return c;
}

int HashTable::maxChainLength() const {
    int maxLen = 0;
    for (int i = 0; i < capacity_; ++i) {
        int len = 0;
        for (Node* cur = buckets_[i]; cur; cur = cur->next) ++len;
        if (len > maxLen) maxLen = len;
    }
    return maxLen;
}

JsonValue HashTable::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("capacity", capacity_);
    obj.set("size", size_);
    obj.set("collisions", bucketCollisions());
    obj.set("totalCollisions", static_cast<double>(totalCollisions_));
    obj.set("loadFactor", loadFactor());
    obj.set("maxChainLength", maxChainLength());
    obj.set("hashFormula", "h(id) = id % " + std::to_string(capacity_));

    JsonValue arr = JsonValue::array();
    for (int i = 0; i < capacity_; ++i) {
        JsonValue b = JsonValue::object();
        b.set("index", i);
        JsonValue chain = JsonValue::array();
        for (Node* cur = buckets_[i]; cur; cur = cur->next) {
            chain.push(cur->value.toJson());
        }
        b.set("chain", chain);
        arr.push(b);
    }
    obj.set("buckets", arr);
    return obj;
}

} // namespace ads
