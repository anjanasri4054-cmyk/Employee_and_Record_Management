#ifndef BST_HPP
#define BST_HPP

#include <string>
#include "employee.hpp"
#include "json.hpp"
#include "trace.hpp"

// Module 7: Binary Search Tree keyed by Employee ID (manual pointers)
class EmployeeBST {
public:
    struct Node {
        int key;
        Employee data;
        Node* left;
        Node* right;
        explicit Node(const Employee& e)
            : key(e.id), data(e), left(nullptr), right(nullptr) {}
    };

private:
    Node* root_;

    void freeTree(Node* node);
    Node* insertHelper(Node* node, const Employee& e, bool& inserted, SimTrace* trace);
    Node* deleteHelper(Node* node, int key, bool& deleted, SimTrace* trace);
    Node* findMinNode(Node* node) const;
    Node* findMaxNode(Node* node) const;
    int heightHelper(Node* node) const;
    int countHelper(Node* node) const;
    bool validateHelper(Node* node, bool hasMin, int minVal, bool hasMax, int maxVal, SimTrace* trace) const;
    void inorderHelper(Node* node, JsonValue& arr) const;
    JsonValue nodeToJson(Node* node) const;

public:
    EmployeeBST();
    ~EmployeeBST();
    EmployeeBST(const EmployeeBST&) = delete;
    EmployeeBST& operator=(const EmployeeBST&) = delete;

    void clear();
    bool insert(const Employee& emp, SimTrace* trace = nullptr);
    bool remove(int id, SimTrace* trace = nullptr);
    const Employee* search(int id, SimTrace* trace = nullptr) const;
    const Employee* findMin(SimTrace* trace = nullptr) const;
    const Employee* findMax(SimTrace* trace = nullptr) const;
    bool validate(SimTrace* trace = nullptr) const;
    JsonValue leftView(SimTrace* trace = nullptr) const;
    JsonValue rightView(SimTrace* trace = nullptr) const;
    int height() const;
    int nodeCount() const;
    JsonValue toJson() const;
};

#endif // BST_HPP
