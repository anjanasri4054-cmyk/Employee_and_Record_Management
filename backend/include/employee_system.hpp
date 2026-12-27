#ifndef EMPLOYEE_SYSTEM_HPP
#define EMPLOYEE_SYSTEM_HPP

#include <mutex>
#include <string>
#include "balanced_trees.hpp"
#include "binary_tree.hpp"
#include "bst.hpp"
#include "dynamic_array.hpp"
#include "employee.hpp"
#include "hash_table_arrays.hpp"
#include "heaps.hpp"
#include "json.hpp"
#include "linked_lists.hpp"
#include "monotonic_queues.hpp"
#include "priority_queue_sort.hpp"
#include "stacks.hpp"
#include "trace.hpp"

struct ActivityEntry {
    std::string timestamp;
    std::string type;
    std::string message;
    JsonValue toJson() const {
        JsonValue obj = JsonValue::object();
        obj.set("timestamp", timestamp);
        obj.set("type", type);
        obj.set("message", message);
        return obj;
    }
};

// Central coordinator keeping all custom data structures synchronized with file persistence.
class EmployeeSystem {
private:
    std::string dataFilePath_;
    std::string sampleFilePath_;
    DynamicArray<Employee> employees_;
    DynamicArray<ActivityEntry> activityLog_;

    // Live synchronized data structures for the employee index
    EmployeeHashTable hashTable_;
    SinglyLinkedList sll_;
    DoublyLinkedList dll_;
    CircularLinkedList cll_;
    EmployeeBST bst_;
    AVLTree avl_;
    RedBlackTree rbt_;
    BinaryTree btree_;
    EmployeePriorityQueue priorityQueue_;

    // Interactive sandbox data structures for Modules 4, 5, 9
    ArrayStack arrayStack_;
    LinkedStack linkedStack_;
    MinStack minStack_;
    ArrayQueue arrayQueue_;
    LinkedQueue linkedQueue_;
    StackUsingQueues stackViaQueues_;
    QueueUsingStacks queueViaStacks_;
    BinaryHeap minHeap_;
    BinaryHeap maxHeap_;

    void rebuildIndexes();
    void logActivity(const std::string& type, const std::string& message);
    static std::string currentTimestamp();
    static void mergeSortEmployees(DynamicArray<Employee>& arr, int left, int right,
                                   const std::string& sortBy, bool ascending);
    static int compareEmployees(const Employee& a, const Employee& b, const std::string& sortBy);

public:
    std::mutex mtx;

    EmployeeSystem(const std::string& dataFilePath, const std::string& sampleFilePath);

    bool loadFromCsv(const std::string& path, bool append, int& loadedCount, std::string& error);
    bool saveToCsv(const std::string& path, std::string& error) const;
    std::string exportCsvString() const;
    bool importSampleData(int& loadedCount, std::string& error);

    // Employee CRUD & queries
    JsonValue listEmployees(const std::string& search, const std::string& department,
                            const std::string& sortBy, const std::string& order) const;
    bool addEmployee(const Employee& emp, std::string& error, JsonValue& outResult);
    bool getEmployeeById(int id, Employee& out, SimTrace& hashTrace, SimTrace& bstTrace) const;
    bool updateEmployee(int id, const Employee& updated, std::string& error);
    bool deleteEmployee(int id, std::string& error);
    JsonValue getStats() const;
    JsonValue getActivityLog() const;

    // Accessors for simulation endpoints
    EmployeeHashTable& hashTable() { return hashTable_; }
    SinglyLinkedList& sll() { return sll_; }
    DoublyLinkedList& dll() { return dll_; }
    CircularLinkedList& cll() { return cll_; }
    BinaryTree& btree() { return btree_; }
    EmployeeBST& bst() { return bst_; }
    AVLTree& avl() { return avl_; }
    RedBlackTree& rbt() { return rbt_; }
    ArrayStack& arrayStack() { return arrayStack_; }
    LinkedStack& linkedStack() { return linkedStack_; }
    MinStack& minStack() { return minStack_; }
    ArrayQueue& arrayQueue() { return arrayQueue_; }
    LinkedQueue& linkedQueue() { return linkedQueue_; }
    StackUsingQueues& stackViaQueues() { return stackViaQueues_; }
    QueueUsingStacks& queueViaStacks() { return queueViaStacks_; }
    BinaryHeap& minHeap() { return minHeap_; }
    BinaryHeap& maxHeap() { return maxHeap_; }
    EmployeePriorityQueue& priorityQueue() { return priorityQueue_; }
    const DynamicArray<Employee>& employees() const { return employees_; }
    void record(const std::string& type, const std::string& msg) { logActivity(type, msg); }
    void syncEmployeeIndexes() { rebuildIndexes(); }
};

#endif // EMPLOYEE_SYSTEM_HPP
