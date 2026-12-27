#ifndef ADS_BST_H
#define ADS_BST_H

#include <vector>
#include "Employee.h"
#include "Json.h"
#include "TraceEvent.h"

namespace ads {

// Module 7: Unbalanced Binary Search Tree baseline for comparing against AVL and Red-Black Trees.
class BST {
public:
    struct Node {
        int key;
        Employee data;
        Node* left = nullptr;
        Node* right = nullptr;
        explicit Node(const Employee& e) : key(e.id), data(e) {}
    };

private:
    Node* root_ = nullptr;
    int size_ = 0;

    void freeSubtree(Node* n);
    Node* insertRec(Node* n, const Employee& e, bool& inserted, OperationMetrics* m);
    Node* deleteRec(Node* n, int key, bool& deleted, OperationMetrics* m);
    Node* findMin(Node* n) const;
    int heightRec(Node* n) const;
    void inorderRec(Node* n, std::vector<Employee>& out) const;
    void preorderRec(Node* n, std::vector<int>& out) const;
    void postorderRec(Node* n, std::vector<int>& out) const;
    bool validateRec(Node* n, bool hasLo, int lo, bool hasHi, int hi, ValidationResult& vr) const;
    JsonValue nodeToJson(Node* n) const;

public:
    BST() = default;
    ~BST();
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    void clear();
    bool insert(const Employee& e, OperationMetrics* metrics = nullptr);
    bool update(const Employee& e, OperationMetrics* metrics = nullptr);
    bool remove(int key, OperationMetrics* metrics = nullptr);
    const Employee* search(int key, OperationMetrics* metrics = nullptr) const;
    int height() const;
    int size() const { return size_; }

    std::vector<Employee> inorder() const;
    std::vector<int> preorder() const;
    std::vector<int> postorder() const;
    ValidationResult validate() const;
    JsonValue toJson() const;
};

} // namespace ads

#endif // ADS_BST_H
