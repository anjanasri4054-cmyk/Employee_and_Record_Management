#ifndef PRIORITY_QUEUE_SORT_HPP
#define PRIORITY_QUEUE_SORT_HPP

#include <string>
#include "dynamic_array.hpp"
#include "employee.hpp"
#include "json.hpp"
#include "trace.hpp"

// Module 10: Max-Heap Priority Queue for Employee Priority Processing (manual array heap)
class EmployeePriorityQueue {
public:
    struct Item {
        int employeeId;
        std::string name;
        std::string department;
        double priority;
        std::string reason;
        Item() : employeeId(0), priority(0.0) {}
        Item(int id, const std::string& n, const std::string& d, double p, const std::string& r)
            : employeeId(id), name(n), department(d), priority(p), reason(r) {}

        JsonValue toJson() const {
            JsonValue obj = JsonValue::object();
            obj.set("employeeId", employeeId);
            obj.set("name", name);
            obj.set("department", department);
            obj.set("priority", priority);
            obj.set("reason", reason);
            return obj;
        }
    };

private:
    Item* data_;
    int size_;
    int capacity_;

    void ensureCapacity(int minCap);
    void swapAt(int i, int j);
    void siftUp(int idx, SimTrace* trace);
    void siftDown(int idx, SimTrace* trace);

public:
    explicit EmployeePriorityQueue(int initialCapacity = 16);
    ~EmployeePriorityQueue();
    EmployeePriorityQueue(const EmployeePriorityQueue&) = delete;
    EmployeePriorityQueue& operator=(const EmployeePriorityQueue&) = delete;

    void clear();
    void enqueue(const Item& item, SimTrace* trace = nullptr);
    bool dequeue(Item& outItem, std::string& error, SimTrace* trace = nullptr);
    bool peek(Item& outItem, std::string& error) const;
    int size() const { return size_; }
    bool isEmpty() const { return size_ == 0; }
    JsonValue toJson() const;
};

// Module 10: Step-by-step Heap Sort
namespace HeapSortAlgorithm {
    JsonValue sortWithSteps(const DynamicArray<int>& input, bool ascending = true);
}

#endif // PRIORITY_QUEUE_SORT_HPP
