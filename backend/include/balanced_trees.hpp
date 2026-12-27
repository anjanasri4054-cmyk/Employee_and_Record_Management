#ifndef BALANCED_TREES_HPP
#define BALANCED_TREES_HPP

#include <string>
#include "dynamic_array.hpp"
#include "employee.hpp"
#include "json.hpp"
#include "trace.hpp"

// Module 8A: Self-Balancing AVL Tree (manual pointers, heights, LL/RR/LR/RL rotations)
class AVLTree {
public:
    struct Node {
        int key;
        std::string label;
        int height;
        Node* left;
        Node* right;
        Node(int k, const std::string& lbl = "")
            : key(k), label(lbl), height(1), left(nullptr), right(nullptr) {}
    };

private:
    Node* root_;
    DynamicArray<std::string> rotations_;

    int getHeight(Node* n) const { return n ? n->height : 0; }
    int getBalance(Node* n) const { return n ? (getHeight(n->left) - getHeight(n->right)) : 0; }
    void updateHeight(Node* n);
    Node* rotateRight(Node* y, SimTrace* trace, const std::string& reason);
    Node* rotateLeft(Node* x, SimTrace* trace, const std::string& reason);
    Node* rebalance(Node* node, int key, bool isDelete, SimTrace* trace);
    Node* insertHelper(Node* node, int key, const std::string& label, bool& inserted, SimTrace* trace);
    Node* deleteHelper(Node* node, int key, bool& deleted, SimTrace* trace);
    Node* minValueNode(Node* node) const;
    void freeTree(Node* node);
    int countHelper(Node* node) const;
    JsonValue nodeToJson(Node* node) const;

public:
    AVLTree();
    ~AVLTree();
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    void clear();
    bool insert(int key, const std::string& label = "", SimTrace* trace = nullptr);
    bool remove(int key, SimTrace* trace = nullptr);
    bool search(int key, SimTrace* trace = nullptr) const;
    int height() const { return getHeight(root_); }
    int nodeCount() const { return countHelper(root_); }
    const DynamicArray<std::string>& lastRotations() const { return rotations_; }
    JsonValue toJson() const;
};

// Module 8B: Self-Balancing Red-Black Tree (NIL sentinel, recoloring & rotations, insert & delete)
class RedBlackTree {
public:
    enum Color { RED, BLACK };

    struct Node {
        int key;
        std::string label;
        Color color;
        Node* left;
        Node* right;
        Node* parent;
        Node(int k, const std::string& lbl, Color c, Node* nil)
            : key(k), label(lbl), color(c), left(nil), right(nil), parent(nil) {}
    };

private:
    Node* nil_;
    Node* root_;
    DynamicArray<std::string> events_;

    void leftRotate(Node* x, SimTrace* trace);
    void rightRotate(Node* y, SimTrace* trace);
    void insertFixup(Node* z, SimTrace* trace);
    void transplant(Node* u, Node* v);
    void deleteFixup(Node* x, SimTrace* trace);
    Node* minimum(Node* n) const;
    Node* searchNode(int key, SimTrace* trace) const;
    void freeSubtree(Node* n);
    int countHelper(Node* n) const;
    int heightHelper(Node* n) const;
    JsonValue nodeToJson(Node* n) const;

public:
    RedBlackTree();
    ~RedBlackTree();
    RedBlackTree(const RedBlackTree&) = delete;
    RedBlackTree& operator=(const RedBlackTree&) = delete;

    void clear();
    bool insert(int key, const std::string& label = "", SimTrace* trace = nullptr);
    bool remove(int key, SimTrace* trace = nullptr);
    bool search(int key, SimTrace* trace = nullptr) const;
    int height() const { return heightHelper(root_); }
    int nodeCount() const { return countHelper(root_); }
    const DynamicArray<std::string>& lastEvents() const { return events_; }
    JsonValue toJson() const;
};

#endif // BALANCED_TREES_HPP
