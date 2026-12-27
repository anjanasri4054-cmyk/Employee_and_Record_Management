#ifndef ADS_RED_BLACK_TREE_H
#define ADS_RED_BLACK_TREE_H

#include <string>
#include <vector>
#include "Employee.h"
#include "Json.h"
#include "TraceEvent.h"

namespace ads {

// Module 8: Independent manual Red-Black Tree implementation using sentinel NIL node.
// Guarantees O(log N) height via:
// 1. Every node is RED or BLACK.
// 2. Root is BLACK.
// 3. Every NIL leaf is BLACK.
// 4. Red nodes cannot have red children (no double-red).
// 5. Equal black-height on every path from any node to its descendant NIL leaves.
class RedBlackTree {
public:
    enum Color { RED, BLACK };

    struct Node {
        int key;
        Employee data;
        Color color;
        Node* left;
        Node* right;
        Node* parent;
        Node(int k, const Employee& e, Color c, Node* nil)
            : key(k), data(e), color(c), left(nil), right(nil), parent(nil) {}
    };

private:
    Node* nil_ = nullptr;
    Node* root_ = nullptr;
    int size_ = 0;
    long long totalRotations_ = 0;
    long long totalRecolorings_ = 0;
    long long totalComparisons_ = 0;

    void leftRotate(Node* x, OperationMetrics* m, bool recordSnapshots = false);
    void rightRotate(Node* y, OperationMetrics* m, bool recordSnapshots = false);
    void insertFixup(Node* z, OperationMetrics* m, bool recordSnapshots);
    void transplant(Node* u, Node* v);
    void deleteFixup(Node* x, OperationMetrics* m, bool recordSnapshots);
    Node* minimum(Node* n) const;
    Node* searchNode(int key, OperationMetrics* m) const;
    void freeSubtree(Node* n);

    int heightRec(Node* n) const;
    void inorderRec(Node* n, std::vector<Employee>& out) const;
    void reverseInorderRec(Node* n, std::vector<Employee>& out) const;
    void rangeRec(Node* n, int minId, int maxId, std::vector<Employee>& out, int& comparisons) const;
    bool validateRec(Node* n, bool hasLo, int lo, bool hasHi, int hi,
                     int curBlack, int& expectedBlack, ValidationResult& vr) const;
    JsonValue nodeToJson(Node* n) const;

public:
    RedBlackTree();
    ~RedBlackTree();
    RedBlackTree(const RedBlackTree&) = delete;
    RedBlackTree& operator=(const RedBlackTree&) = delete;

    void clear();
    bool insert(const Employee& e, OperationMetrics* metrics = nullptr, bool recordSnapshots = false);
    bool update(const Employee& e, OperationMetrics* metrics = nullptr);
    bool remove(int key, OperationMetrics* metrics = nullptr, bool recordSnapshots = false);
    const Employee* search(int key, OperationMetrics* metrics = nullptr) const;

    std::vector<Employee> rangeQuery(int minId, int maxId, int* comparisons = nullptr) const;
    std::vector<Employee> getAscending() const;
    std::vector<Employee> getDescending() const;

    ValidationResult validate() const;
    int height() const { return heightRec(root_); }
    int size() const { return size_; }
    long long totalRotations() const { return totalRotations_; }
    long long totalRecolorings() const { return totalRecolorings_; }
    long long totalComparisons() const { return totalComparisons_; }
    void resetStats();

    JsonValue toJson() const;
    JsonValue statsJson() const;
};

} // namespace ads

#endif // ADS_RED_BLACK_TREE_H
