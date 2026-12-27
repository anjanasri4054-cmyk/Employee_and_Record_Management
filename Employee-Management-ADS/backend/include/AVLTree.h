#ifndef ADS_AVL_TREE_H
#define ADS_AVL_TREE_H

#include <string>
#include <vector>
#include "Employee.h"
#include "Json.h"
#include "TraceEvent.h"

namespace ads {

// Module 8: Independent manual AVL Tree implementation.
// Maintains strict height balance: |height(left) - height(right)| <= 1 at every node.
class AVLTree {
public:
    struct Node {
        int key;
        Employee data;
        int height = 1;
        Node* left = nullptr;
        Node* right = nullptr;
        explicit Node(const Employee& e) : key(e.id), data(e), height(1) {}
    };

private:
    Node* root_ = nullptr;
    int size_ = 0;
    long long totalRotations_ = 0;
    long long totalComparisons_ = 0;
    long long llCount_ = 0;
    long long rrCount_ = 0;
    long long lrCount_ = 0;
    long long rlCount_ = 0;

    static int nodeHeight(Node* n) { return n ? n->height : 0; }
    static int balanceFactor(Node* n) { return n ? (nodeHeight(n->left) - nodeHeight(n->right)) : 0; }
    static void updateHeight(Node* n);

    Node* rotateRight(Node* y, OperationMetrics* m, const std::string& label);
    Node* rotateLeft(Node* x, OperationMetrics* m, const std::string& label);
    Node* rebalance(Node* n, OperationMetrics* m, bool isDelete, int keyHint);

    Node* insertRec(Node* n, const Employee& e, bool& inserted, OperationMetrics* m);
    Node* deleteRec(Node* n, int key, bool& deleted, OperationMetrics* m);
    Node* findMin(Node* n) const;
    void freeSubtree(Node* n);

    void inorderRec(Node* n, std::vector<Employee>& out) const;
    void reverseInorderRec(Node* n, std::vector<Employee>& out) const;
    void rangeRec(Node* n, int minId, int maxId, std::vector<Employee>& out, int& comparisons) const;
    bool validateRec(Node* n, bool hasLo, int lo, bool hasHi, int hi, ValidationResult& vr) const;
    JsonValue nodeToJson(Node* n) const;

public:
    AVLTree() = default;
    ~AVLTree();
    AVLTree(const AVLTree&) = delete;
    AVLTree& operator=(const AVLTree&) = delete;

    void clear();
    bool insert(const Employee& e, OperationMetrics* metrics = nullptr, bool recordSnapshots = false);
    bool update(const Employee& e, OperationMetrics* metrics = nullptr);
    bool remove(int key, OperationMetrics* metrics = nullptr, bool recordSnapshots = false);
    const Employee* search(int key, OperationMetrics* metrics = nullptr) const;

    // Efficient inorder-based range traversal: skips subtrees outside [minId, maxId]
    std::vector<Employee> rangeQuery(int minId, int maxId, int* comparisons = nullptr) const;
    std::vector<Employee> getAscending() const;
    std::vector<Employee> getDescending() const;

    ValidationResult validate() const;
    int height() const { return nodeHeight(root_); }
    int size() const { return size_; }
    long long totalRotations() const { return totalRotations_; }
    long long totalComparisons() const { return totalComparisons_; }
    void resetStats();

    JsonValue toJson() const;
    JsonValue statsJson() const;
};

} // namespace ads

#endif // ADS_AVL_TREE_H
