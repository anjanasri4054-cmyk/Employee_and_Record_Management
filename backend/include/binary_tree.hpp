#ifndef BINARY_TREE_HPP
#define BINARY_TREE_HPP

#include <string>
#include "dynamic_array.hpp"
#include "employee.hpp"
#include "json.hpp"
#include "trace.hpp"

// Module 6: General Binary Tree (level-order insertion, manual pointer nodes)
class BinaryTree {
public:
    struct Node {
        int key;
        std::string label;
        Node* left;
        Node* right;
        Node(int k, const std::string& lbl = "")
            : key(k), label(lbl), left(nullptr), right(nullptr) {}
    };

private:
    Node* root_;

    void freeTree(Node* node);
    int heightHelper(Node* node) const;
    int countHelper(Node* node) const;
    void inorderHelper(Node* node, JsonValue& arr, SimTrace* trace) const;
    void preorderHelper(Node* node, JsonValue& arr, SimTrace* trace) const;
    void postorderHelper(Node* node, JsonValue& arr, SimTrace* trace) const;
    JsonValue nodeToJson(Node* node) const;

public:
    BinaryTree();
    ~BinaryTree();
    BinaryTree(const BinaryTree&) = delete;
    BinaryTree& operator=(const BinaryTree&) = delete;

    void clear();
    void insertLevelOrder(int key, const std::string& label = "", SimTrace* trace = nullptr);
    void buildFromArray(const DynamicArray<int>& values, SimTrace* trace = nullptr);

    JsonValue inorder(SimTrace* trace = nullptr) const;
    JsonValue preorder(SimTrace* trace = nullptr) const;
    JsonValue postorder(SimTrace* trace = nullptr) const;
    JsonValue levelOrder(SimTrace* trace = nullptr) const;

    int height() const;
    int nodeCount() const;
    JsonValue toJson() const;
};

#endif // BINARY_TREE_HPP
