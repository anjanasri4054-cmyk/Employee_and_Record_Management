#include "../include/binary_tree.hpp"

namespace {
// Custom pointer queue for level-order insertion & traversal (no std::queue)
struct BTQueueNode {
    BinaryTree::Node* treeNode;
    BTQueueNode* next;
    BTQueueNode(BinaryTree::Node* t) : treeNode(t), next(nullptr) {}
};

class BTNodeQueue {
    BTQueueNode* front_ = nullptr;
    BTQueueNode* rear_ = nullptr;
    int size_ = 0;
public:
    ~BTNodeQueue() { while (front_) { BTQueueNode* n = front_->next; delete front_; front_ = n; } }
    bool empty() const { return front_ == nullptr; }
    int size() const { return size_; }
    void push(BinaryTree::Node* t) {
        BTQueueNode* n = new BTQueueNode(t);
        if (!rear_) front_ = rear_ = n;
        else { rear_->next = n; rear_ = n; }
        ++size_;
    }
    BinaryTree::Node* pop() {
        BTQueueNode* n = front_;
        BinaryTree::Node* t = n->treeNode;
        front_ = front_->next;
        if (!front_) rear_ = nullptr;
        delete n;
        --size_;
        return t;
    }
};
} // anonymous namespace

BinaryTree::BinaryTree() : root_(nullptr) {}

BinaryTree::~BinaryTree() { clear(); }

void BinaryTree::freeTree(Node* node) {
    if (!node) return;
    freeTree(node->left);
    freeTree(node->right);
    delete node;
}

void BinaryTree::clear() {
    freeTree(root_);
    root_ = nullptr;
}

void BinaryTree::insertLevelOrder(int key, const std::string& label, SimTrace* trace) {
    Node* newNode = new Node(key, label);
    if (!root_) {
        root_ = newNode;
        if (trace) trace->add("INSERT_ROOT", "Tree was empty. Inserted " + std::to_string(key) + " as root.", key);
        return;
    }

    BTNodeQueue q;
    q.push(root_);
    while (!q.empty()) {
        Node* cur = q.pop();
        if (!cur->left) {
            cur->left = newNode;
            if (trace) trace->add("INSERT_LEFT", "Inserted " + std::to_string(key) + " as left child of " + std::to_string(cur->key), key);
            return;
        }
        q.push(cur->left);

        if (!cur->right) {
            cur->right = newNode;
            if (trace) trace->add("INSERT_RIGHT", "Inserted " + std::to_string(key) + " as right child of " + std::to_string(cur->key), key);
            return;
        }
        q.push(cur->right);
    }
}

void BinaryTree::buildFromArray(const DynamicArray<int>& values, SimTrace* trace) {
    clear();
    for (size_t i = 0; i < values.size(); ++i) {
        insertLevelOrder(values[i], "", trace);
    }
}

int BinaryTree::heightHelper(Node* node) const {
    if (!node) return 0;
    int lh = heightHelper(node->left);
    int rh = heightHelper(node->right);
    return 1 + (lh > rh ? lh : rh);
}

int BinaryTree::countHelper(Node* node) const {
    if (!node) return 0;
    return 1 + countHelper(node->left) + countHelper(node->right);
}

void BinaryTree::inorderHelper(Node* node, JsonValue& arr, SimTrace* trace) const {
    if (!node) return;
    inorderHelper(node->left, arr, trace);
    arr.push(node->key);
    if (trace) trace->add("VISIT", "Inorder (L-Root-R) visited node " + std::to_string(node->key), node->key);
    inorderHelper(node->right, arr, trace);
}

void BinaryTree::preorderHelper(Node* node, JsonValue& arr, SimTrace* trace) const {
    if (!node) return;
    arr.push(node->key);
    if (trace) trace->add("VISIT", "Preorder (Root-L-R) visited node " + std::to_string(node->key), node->key);
    preorderHelper(node->left, arr, trace);
    preorderHelper(node->right, arr, trace);
}

void BinaryTree::postorderHelper(Node* node, JsonValue& arr, SimTrace* trace) const {
    if (!node) return;
    postorderHelper(node->left, arr, trace);
    postorderHelper(node->right, arr, trace);
    arr.push(node->key);
    if (trace) trace->add("VISIT", "Postorder (L-R-Root) visited node " + std::to_string(node->key), node->key);
}

JsonValue BinaryTree::inorder(SimTrace* trace) const {
    JsonValue arr = JsonValue::array();
    inorderHelper(root_, arr, trace);
    return arr;
}

JsonValue BinaryTree::preorder(SimTrace* trace) const {
    JsonValue arr = JsonValue::array();
    preorderHelper(root_, arr, trace);
    return arr;
}

JsonValue BinaryTree::postorder(SimTrace* trace) const {
    JsonValue arr = JsonValue::array();
    postorderHelper(root_, arr, trace);
    return arr;
}

JsonValue BinaryTree::levelOrder(SimTrace* trace) const {
    JsonValue arr = JsonValue::array();
    if (!root_) return arr;
    BTNodeQueue q;
    q.push(root_);
    int level = 0;
    while (!q.empty()) {
        int lvlSize = q.size();
        for (int i = 0; i < lvlSize; ++i) {
            Node* cur = q.pop();
            arr.push(cur->key);
            if (trace) trace->add("VISIT", "Level " + std::to_string(level) + ": visited node " + std::to_string(cur->key), cur->key);
            if (cur->left) q.push(cur->left);
            if (cur->right) q.push(cur->right);
        }
        ++level;
    }
    return arr;
}

int BinaryTree::height() const { return heightHelper(root_); }
int BinaryTree::nodeCount() const { return countHelper(root_); }

JsonValue BinaryTree::nodeToJson(Node* node) const {
    if (!node) return JsonValue(nullptr);
    JsonValue obj = JsonValue::object();
    obj.set("key", node->key);
    obj.set("label", node->label);
    obj.set("left", nodeToJson(node->left));
    obj.set("right", nodeToJson(node->right));
    return obj;
}

JsonValue BinaryTree::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("height", height());
    obj.set("nodeCount", nodeCount());
    obj.set("root", nodeToJson(root_));
    return obj;
}
