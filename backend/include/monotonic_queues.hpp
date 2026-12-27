#ifndef MONOTONIC_QUEUES_HPP
#define MONOTONIC_QUEUES_HPP

#include <string>
#include "dynamic_array.hpp"
#include "json.hpp"
#include "trace.hpp"

// Module 5: Circular Queue using manual fixed-capacity array
class ArrayQueue {
private:
    int* data_;
    int front_;
    int rear_;
    int count_;
    int capacity_;

public:
    explicit ArrayQueue(int capacity = 8);
    ~ArrayQueue();
    ArrayQueue(const ArrayQueue&) = delete;
    ArrayQueue& operator=(const ArrayQueue&) = delete;

    bool enqueue(int value, std::string& error, SimTrace* trace = nullptr);
    bool dequeue(int& outVal, std::string& error, SimTrace* trace = nullptr);
    bool peekFront(int& outVal, std::string& error) const;
    void clear();
    bool isEmpty() const { return count_ == 0; }
    bool isFull() const { return count_ == capacity_; }
    int size() const { return count_; }
    int capacity() const { return capacity_; }
    JsonValue toJson() const;
};

// Module 5: Queue using manual singly linked list pointers
class LinkedQueue {
public:
    struct Node {
        int value;
        Node* next;
        Node(int v, Node* n = nullptr) : value(v), next(n) {}
    };

private:
    Node* front_;
    Node* rear_;
    int size_;

public:
    LinkedQueue();
    ~LinkedQueue();
    LinkedQueue(const LinkedQueue&) = delete;
    LinkedQueue& operator=(const LinkedQueue&) = delete;

    void enqueue(int value, SimTrace* trace = nullptr);
    bool dequeue(int& outVal, std::string& error, SimTrace* trace = nullptr);
    bool peekFront(int& outVal, std::string& error) const;
    void clear();
    bool isEmpty() const { return front_ == nullptr; }
    int size() const { return size_; }
    JsonValue toJson() const;
};

// Module 5: Stack implemented using two manual LinkedQueues
class StackUsingQueues {
private:
    LinkedQueue q1_;
    LinkedQueue q2_;

public:
    void push(int value, SimTrace* trace = nullptr);
    bool pop(int& outVal, std::string& error, SimTrace* trace = nullptr);
    bool top(int& outVal, std::string& error) const;
    void clear();
    bool isEmpty() const { return q1_.isEmpty(); }
    int size() const { return q1_.size(); }
    JsonValue toJson() const;
};

// Module 5: Queue implemented using two manual LinkedStacks (amortized O(1))
class QueueUsingStacks {
private:
    struct Node {
        int value;
        Node* next;
        Node(int v, Node* n = nullptr) : value(v), next(n) {}
    };
    Node* inTop_;
    Node* outTop_;
    int inSize_;
    int outSize_;

    void pushNode(Node*& top, int& sz, int val);
    bool popNode(Node*& top, int& sz, int& out);
    void freeStack(Node*& top, int& sz);
    void transfer(SimTrace* trace);

public:
    QueueUsingStacks();
    ~QueueUsingStacks();
    QueueUsingStacks(const QueueUsingStacks&) = delete;
    QueueUsingStacks& operator=(const QueueUsingStacks&) = delete;

    void enqueue(int value, SimTrace* trace = nullptr);
    bool dequeue(int& outVal, std::string& error, SimTrace* trace = nullptr);
    void clear();
    bool isEmpty() const { return inSize_ + outSize_ == 0; }
    int size() const { return inSize_ + outSize_; }
    JsonValue toJson() const;
};

// Module 5 Monotonic Stack Algorithms
namespace MonotonicAlgorithms {
    JsonValue nextGreaterElement(const DynamicArray<int>& arr);
    JsonValue nextSmallerElement(const DynamicArray<int>& arr);
}

#endif // MONOTONIC_QUEUES_HPP
