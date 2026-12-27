#ifndef LINKED_LISTS_HPP
#define LINKED_LISTS_HPP

#include <string>
#include "dynamic_array.hpp"
#include "employee.hpp"
#include "json.hpp"
#include "trace.hpp"

// Module 2: Singly Linked List (manual pointers)
class SinglyLinkedList {
public:
    struct Node {
        Employee data;
        Node* next;
        explicit Node(const Employee& e, Node* n = nullptr) : data(e), next(n) {}
    };

private:
    Node* head_;
    Node* tail_;
    int size_;

public:
    SinglyLinkedList();
    ~SinglyLinkedList();
    SinglyLinkedList(const SinglyLinkedList&) = delete;
    SinglyLinkedList& operator=(const SinglyLinkedList&) = delete;

    void clear();
    bool insert(const Employee& emp, const std::string& where = "tail", int position = 0, SimTrace* trace = nullptr);
    bool removeById(int id, SimTrace* trace = nullptr);
    const Employee* search(int id, SimTrace* trace = nullptr) const;
    bool updateById(int id, const Employee& updated, SimTrace* trace = nullptr);
    void reverse(SimTrace* trace = nullptr);
    int size() const { return size_; }
    Node* head() const { return head_; }
    JsonValue toJson() const;
};

// Module 2: Doubly Linked List (manual prev/next pointers)
class DoublyLinkedList {
public:
    struct Node {
        Employee data;
        Node* prev;
        Node* next;
        explicit Node(const Employee& e) : data(e), prev(nullptr), next(nullptr) {}
    };

private:
    Node* head_;
    Node* tail_;
    int size_;

public:
    DoublyLinkedList();
    ~DoublyLinkedList();
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    void clear();
    bool insert(const Employee& emp, const std::string& where = "tail", int position = 0, SimTrace* trace = nullptr);
    bool removeById(int id, SimTrace* trace = nullptr);
    const Employee* search(int id, SimTrace* trace = nullptr) const;
    bool updateById(int id, const Employee& updated, SimTrace* trace = nullptr);
    void reverse(SimTrace* trace = nullptr);
    int size() const { return size_; }
    JsonValue toJson() const;
};

// Module 2: Circular Linked List (tail->next points back to head)
class CircularLinkedList {
public:
    struct Node {
        Employee data;
        Node* next;
        explicit Node(const Employee& e, Node* n = nullptr) : data(e), next(n) {}
    };

private:
    Node* tail_;
    int size_;

public:
    CircularLinkedList();
    ~CircularLinkedList();
    CircularLinkedList(const CircularLinkedList&) = delete;
    CircularLinkedList& operator=(const CircularLinkedList&) = delete;

    void clear();
    bool insert(const Employee& emp, const std::string& where = "tail", int position = 0, SimTrace* trace = nullptr);
    bool removeById(int id, SimTrace* trace = nullptr);
    const Employee* search(int id, SimTrace* trace = nullptr) const;
    bool updateById(int id, const Employee& updated, SimTrace* trace = nullptr);
    int size() const { return size_; }
    JsonValue toJson() const;
};

#endif // LINKED_LISTS_HPP
