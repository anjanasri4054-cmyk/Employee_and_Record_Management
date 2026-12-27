#include "../include/BST.h"
#include <chrono>

namespace ads {

BST::~BST() { clear(); }

void BST::freeSubtree(Node* n) {
    if (!n) return;
    freeSubtree(n->left);
    freeSubtree(n->right);
    delete n;
}

void BST::clear() {
    freeSubtree(root_);
    root_ = nullptr;
    size_ = 0;
}

BST::Node* BST::insertRec(Node* n, const Employee& e, bool& inserted, OperationMetrics* m) {
    if (!n) {
        inserted = true;
        ++size_;
        if (m) m->addEvent("INSERT", "Inserted #" + std::to_string(e.id), e.id);
        return new Node(e);
    }
    if (m) {
        m->comparisons++;
        m->nodesVisited++;
        m->searchPath.push_back(n->key);
    }
    if (e.id < n->key) n->left = insertRec(n->left, e, inserted, m);
    else if (e.id > n->key) n->right = insertRec(n->right, e, inserted, m);
    else inserted = false;
    return n;
}

bool BST::insert(const Employee& e, OperationMetrics* m) {
    bool inserted = false;
    root_ = insertRec(root_, e, inserted, m);
    if (m) m->success = inserted;
    return inserted;
}

bool BST::update(const Employee& e, OperationMetrics* m) {
    Node* cur = root_;
    while (cur) {
        if (m) { m->comparisons++; m->nodesVisited++; }
        if (e.id == cur->key) { cur->data = e; if (m) { m->found = true; m->success = true; } return true; }
        cur = (e.id < cur->key) ? cur->left : cur->right;
    }
    if (m) { m->found = false; m->success = false; }
    return false;
}

BST::Node* BST::findMin(Node* n) const {
    while (n && n->left) n = n->left;
    return n;
}

BST::Node* BST::deleteRec(Node* n, int key, bool& deleted, OperationMetrics* m) {
    if (!n) return nullptr;
    if (m) { m->comparisons++; m->nodesVisited++; }
    if (key < n->key) n->left = deleteRec(n->left, key, deleted, m);
    else if (key > n->key) n->right = deleteRec(n->right, key, deleted, m);
    else {
        deleted = true;
        if (!n->left || !n->right) {
            Node* child = n->left ? n->left : n->right;
            delete n;
            --size_;
            return child;
        }
        Node* succ = findMin(n->right);
        n->key = succ->key;
        n->data = succ->data;
        bool dummy = false;
        n->right = deleteRec(n->right, succ->key, dummy, m);
    }
    return n;
}

bool BST::remove(int key, OperationMetrics* m) {
    bool deleted = false;
    root_ = deleteRec(root_, key, deleted, m);
    if (m) m->success = deleted;
    return deleted;
}

const Employee* BST::search(int key, OperationMetrics* m) const {
    auto t0 = std::chrono::steady_clock::now();
    Node* cur = root_;
    while (cur) {
        if (m) { m->comparisons++; m->nodesVisited++; m->searchPath.push_back(cur->key); }
        if (key == cur->key) {
            auto t1 = std::chrono::steady_clock::now();
            if (m) {
                m->found = true; m->success = true;
                m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
            }
            return &cur->data;
        }
        cur = (key < cur->key) ? cur->left : cur->right;
    }
    auto t1 = std::chrono::steady_clock::now();
    if (m) {
        m->found = false;
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
    }
    return nullptr;
}

int BST::heightRec(Node* n) const {
    if (!n) return 0;
    int l = heightRec(n->left), r = heightRec(n->right);
    return 1 + (l > r ? l : r);
}

int BST::height() const { return heightRec(root_); }

void BST::inorderRec(Node* n, std::vector<Employee>& out) const {
    if (!n) return;
    inorderRec(n->left, out);
    out.push_back(n->data);
    inorderRec(n->right, out);
}

void BST::preorderRec(Node* n, std::vector<int>& out) const {
    if (!n) return;
    out.push_back(n->key);
    preorderRec(n->left, out);
    preorderRec(n->right, out);
}

void BST::postorderRec(Node* n, std::vector<int>& out) const {
    if (!n) return;
    postorderRec(n->left, out);
    postorderRec(n->right, out);
    out.push_back(n->key);
}

std::vector<Employee> BST::inorder() const { std::vector<Employee> o; inorderRec(root_, o); return o; }
std::vector<int> BST::preorder() const { std::vector<int> o; preorderRec(root_, o); return o; }
std::vector<int> BST::postorder() const { std::vector<int> o; postorderRec(root_, o); return o; }

bool BST::validateRec(Node* n, bool hasLo, int lo, bool hasHi, int hi, ValidationResult& vr) const {
    if (!n) return true;
    if ((hasLo && n->key <= lo) || (hasHi && n->key >= hi)) {
        vr.valid = false;
        vr.errors.push_back("BST ordering violated at key " + std::to_string(n->key));
        return false;
    }
    return validateRec(n->left, hasLo, lo, true, n->key, vr) &&
           validateRec(n->right, true, n->key, hasHi, hi, vr);
}

ValidationResult BST::validate() const {
    ValidationResult vr;
    vr.structure = "Unbalanced BST";
    vr.nodeCount = size_;
    vr.height = height();
    if (validateRec(root_, false, 0, false, 0, vr)) {
        vr.checks.push_back("BST ordering property holds across all nodes.");
    }
    return vr;
}

JsonValue BST::nodeToJson(Node* n) const {
    if (!n) return JsonValue(nullptr);
    JsonValue o = JsonValue::object();
    o.set("key", n->key);
    o.set("name", n->data.name);
    o.set("left", nodeToJson(n->left));
    o.set("right", nodeToJson(n->right));
    return o;
}

JsonValue BST::toJson() const {
    JsonValue o = JsonValue::object();
    o.set("type", "bst");
    o.set("height", height());
    o.set("size", size_);
    JsonValue pre = JsonValue::array(), post = JsonValue::array(), in = JsonValue::array();
    for (int k : preorder()) pre.push(k);
    for (int k : postorder()) post.push(k);
    for (const auto& e : inorder()) in.push(e.id);
    o.set("preorder", pre);
    o.set("inorder", in);
    o.set("postorder", post);
    o.set("root", nodeToJson(root_));
    return o;
}

} // namespace ads
