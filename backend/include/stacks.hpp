#ifndef STACKS_HPP
#define STACKS_HPP

#include <string>
#include "dynamic_array.hpp"
#include "json.hpp"
#include "trace.hpp"

// Module 4: Stack using manual fixed-capacity array (demonstrates overflow/underflow)
class ArrayStack {
private:
    int* data_;
    int top_;
    int capacity_;

public:
    explicit ArrayStack(int capacity = 8);
    ~ArrayStack();
    ArrayStack(const ArrayStack&) = delete;
    ArrayStack& operator=(const ArrayStack&) = delete;

    bool push(int value, std::string& error, SimTrace* trace = nullptr);
    bool pop(int& popped, std::string& error, SimTrace* trace = nullptr);
    bool peek(int& topVal, std::string& error) const;
    void clear();
    bool isEmpty() const { return top_ < 0; }
    bool isFull() const { return top_ >= capacity_ - 1; }
    int size() const { return top_ + 1; }
    int capacity() const { return capacity_; }
    JsonValue toJson() const;
};

// Module 4: Stack using manual singly linked list nodes
class LinkedStack {
public:
    struct Node {
        int value;
        Node* next;
        Node(int v, Node* n = nullptr) : value(v), next(n) {}
    };

private:
    Node* top_;
    int size_;

public:
    LinkedStack();
    ~LinkedStack();
    LinkedStack(const LinkedStack&) = delete;
    LinkedStack& operator=(const LinkedStack&) = delete;

    void push(int value, SimTrace* trace = nullptr);
    bool pop(int& popped, std::string& error, SimTrace* trace = nullptr);
    bool peek(int& topVal, std::string& error) const;
    void clear();
    bool isEmpty() const { return top_ == nullptr; }
    int size() const { return size_; }
    JsonValue toJson() const;
};

// Module 4: Min Stack with O(1) push, pop, top, and getMin using manual linked nodes
class MinStack {
public:
    struct Node {
        int value;
        int currentMin;
        Node* next;
        Node(int v, int m, Node* n = nullptr) : value(v), currentMin(m), next(n) {}
    };

private:
    Node* top_;
    int size_;

public:
    MinStack();
    ~MinStack();
    MinStack(const MinStack&) = delete;
    MinStack& operator=(const MinStack&) = delete;

    void push(int value, SimTrace* trace = nullptr);
    bool pop(int& popped, std::string& error, SimTrace* trace = nullptr);
    bool top(int& val, std::string& error) const;
    bool getMin(int& minVal, std::string& error) const;
    void clear();
    bool isEmpty() const { return top_ == nullptr; }
    int size() const { return size_; }
    JsonValue toJson() const;
};

// Module 4 Expression & Stack Algorithms (using custom pointer stacks internally)
namespace StackAlgorithms {
    JsonValue infixToPostfix(const std::string& expr);
    JsonValue infixToPrefix(const std::string& expr);
    JsonValue evaluatePostfix(const std::string& expr);
    JsonValue checkBalancedParentheses(const std::string& expr);
}

#endif // STACKS_HPP
