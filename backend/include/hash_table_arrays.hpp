#ifndef HASH_TABLE_ARRAYS_HPP
#define HASH_TABLE_ARRAYS_HPP

#include <string>
#include "dynamic_array.hpp"
#include "employee.hpp"
#include "json.hpp"
#include "trace.hpp"

// Module 1: Hash Table with Separate Chaining (custom pointer chains, no STL maps)
class EmployeeHashTable {
public:
    struct HashNode {
        int key;
        Employee value;
        HashNode* next;
        HashNode(int k, const Employee& v, HashNode* n = nullptr)
            : key(k), value(v), next(n) {}
    };

private:
    HashNode** buckets_;
    int capacity_;
    int size_;

    int hashFn(int key) const {
        if (capacity_ <= 0) return 0;
        int h = key % capacity_;
        return (h < 0) ? (h + capacity_) : h;
    }

    void freeAll() {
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
        delete[] buckets_;
        buckets_ = nullptr;
        size_ = 0;
    }

public:
    explicit EmployeeHashTable(int capacity = 11);
    ~EmployeeHashTable();

    EmployeeHashTable(const EmployeeHashTable&) = delete;
    EmployeeHashTable& operator=(const EmployeeHashTable&) = delete;

    void clear();
    bool insert(const Employee& emp, SimTrace* trace = nullptr, bool* wasUpdate = nullptr, bool* hadCollision = nullptr);
    bool remove(int id, SimTrace* trace = nullptr);
    const Employee* search(int id, SimTrace* trace = nullptr) const;
    Employee* searchMutable(int id);
    int computeHash(int id) const { return hashFn(id); }

    int capacity() const { return capacity_; }
    int size() const { return size_; }
    int collisionCount() const;
    double loadFactor() const { return capacity_ > 0 ? static_cast<double>(size_) / capacity_ : 0.0; }

    JsonValue toJson() const;
};

// Module 1 Array Algorithms (custom DynamicArray, step-by-step traces)
namespace ArrayAlgorithms {
    JsonValue slidingWindow(const DynamicArray<double>& arr, int k, const std::string& mode = "max_sum");
    JsonValue twoPointer(const DynamicArray<double>& arr, double target);
    JsonValue kadane(const DynamicArray<double>& arr);
}

#endif // HASH_TABLE_ARRAYS_HPP
