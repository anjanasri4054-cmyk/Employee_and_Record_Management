#ifndef ADS_HASH_TABLE_H
#define ADS_HASH_TABLE_H

#include <string>
#include <vector>
#include "Employee.h"
#include "Json.h"
#include "TraceEvent.h"

namespace ads {

// Module 1: Custom Hash Table with Separate Chaining (no std::unordered_map).
// Uses polynomial/multiplicative integer mixing modulo table capacity.
class HashTable {
private:
    struct Node {
        int key;
        Employee value;
        Node* next;
        Node(int k, const Employee& v, Node* n = nullptr)
            : key(k), value(v), next(n) {}
    };

    Node** buckets_ = nullptr;
    int capacity_ = 17;
    int size_ = 0;
    long long totalCollisions_ = 0;
    long long lastProbes_ = 0;

    int hashFunction(int key) const;
    void freeBuckets();

public:
    explicit HashTable(int capacity = 17);
    ~HashTable();
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    void clear();
    bool insert(const Employee& emp, OperationMetrics* metrics = nullptr);
    bool update(const Employee& emp, OperationMetrics* metrics = nullptr);
    bool remove(int id, OperationMetrics* metrics = nullptr);
    const Employee* search(int id, OperationMetrics* metrics = nullptr) const;
    int computeHash(int id) const { return hashFunction(id); }

    int capacity() const { return capacity_; }
    int size() const { return size_; }
    int bucketCollisions() const;
    long long totalCollisions() const { return totalCollisions_; }
    long long lastProbes() const { return lastProbes_; }
    double loadFactor() const { return capacity_ > 0 ? static_cast<double>(size_) / capacity_ : 0.0; }
    int maxChainLength() const;

    JsonValue toJson() const;
};

} // namespace ads

#endif // ADS_HASH_TABLE_H
