#include "../include/bst.hpp"

namespace {
struct BSTQNode {
    EmployeeBST::Node* node;
    BSTQNode* next;
    explicit BSTQNode(EmployeeBST::Node* n) : node(n), next(nullptr) {}
};

class BSTQueue {
    BSTQNode* front_ = nullptr;
    BSTQNode* rear_ = nullptr;
    int size_ = 0;
public:
    ~BSTQueue() { while (front_) { BSTQNode* n = front_->next; delete front_; front_ = n; } }
    bool empty() const { return front_ == nullptr; }
    int size() const { return size_; }
    void push(EmployeeBST::Node* t) {
        BSTQNode* n = new BSTQNode(t);
        if (!rear_) front_ = rear_ = n;
        else { rear_->next = n; rear_ = n; }
        ++size_;
    }
    EmployeeBST::Node* pop() {
        BSTQNode* n = front_;
        EmployeeBST::Node* t = n->node;
        front_ = front_->next;
        if (!front_) rear_ = nullptr;
        delete n;
        --size_;
        return t;
    }
};
} // anonymous namespace

EmployeeBST::EmployeeBST() : root_(nullptr) {}
EmployeeBST::~EmployeeBST() { clear(); }

void EmployeeBST::freeTree(Node* node) {
    if (!node) return;
    freeTree(node->left);
    freeTree(node->right);
    delete node;
}

void EmployeeBST::clear() {
    freeTree(root_);
    root_ = nullptr;
}

EmployeeBST::Node* EmployeeBST::insertHelper(Node* node, const Employee& e, bool& inserted, SimTrace* trace) {
    if (!node) {
        inserted = true;
        if (trace) trace->add("INSERT", "Inserted Employee #" + std::to_string(e.id) + " (" + e.name + ") at empty leaf position.", e.id);
        return new Node(e);
    }
    if (e.id < node->key) {
        if (trace) trace->add("GO_LEFT", std::to_string(e.id) + " < " + std::to_string(node->key) + " -> move left.", node->key);
        node->left = insertHelper(node->left, e, inserted, trace);
    } else if (e.id > node->key) {
        if (trace) trace->add("GO_RIGHT", std::to_string(e.id) + " > " + std::to_string(node->key) + " -> move right.", node->key);
        node->right = insertHelper(node->right, e, inserted, trace);
    } else {
        node->data = e;
        inserted = false;
        if (trace) trace->add("UPDATE", "Employee #" + std::to_string(e.id) + " already exists; updated record.", e.id);
    }
    return node;
}

bool EmployeeBST::insert(const Employee& emp, SimTrace* trace) {
    bool inserted = false;
    root_ = insertHelper(root_, emp, inserted, trace);
    return inserted;
}

EmployeeBST::Node* EmployeeBST::findMinNode(Node* node) const {
    while (node && node->left) node = node->left;
    return node;
}

EmployeeBST::Node* EmployeeBST::findMaxNode(Node* node) const {
    while (node && node->right) node = node->right;
    return node;
}

EmployeeBST::Node* EmployeeBST::deleteHelper(Node* node, int key, bool& deleted, SimTrace* trace) {
    if (!node) {
        if (trace) trace->add("NOT_FOUND", "Key #" + std::to_string(key) + " not found in BST.");
        return nullptr;
    }
    if (key < node->key) {
        if (trace) trace->add("GO_LEFT", std::to_string(key) + " < " + std::to_string(node->key) + " -> search left subtree.", node->key);
        node->left = deleteHelper(node->left, key, deleted, trace);
    } else if (key > node->key) {
        if (trace) trace->add("GO_RIGHT", std::to_string(key) + " > " + std::to_string(node->key) + " -> search right subtree.", node->key);
        node->right = deleteHelper(node->right, key, deleted, trace);
    } else {
        deleted = true;
        if (!node->left && !node->right) {
            if (trace) trace->add("DELETE_LEAF", "Node #" + std::to_string(key) + " is a leaf; deleting directly.", key);
            delete node;
            return nullptr;
        } else if (!node->left) {
            if (trace) trace->add("DELETE_ONE_CHILD", "Node #" + std::to_string(key) + " has only a right child; promoting it.", key);
            Node* r = node->right;
            delete node;
            return r;
        } else if (!node->right) {
            if (trace) trace->add("DELETE_ONE_CHILD", "Node #" + std::to_string(key) + " has only a left child; promoting it.", key);
            Node* l = node->left;
            delete node;
            return l;
        } else {
            Node* succ = findMinNode(node->right);
            if (trace) trace->add("DELETE_TWO_CHILDREN", "Node #" + std::to_string(key) + " has 2 children. Replacing with inorder successor #" + std::to_string(succ->key) + ".", succ->key);
            node->key = succ->key;
            node->data = succ->data;
            bool dummy = false;
            node->right = deleteHelper(node->right, succ->key, dummy, trace);
        }
    }
    return node;
}

bool EmployeeBST::remove(int id, SimTrace* trace) {
    bool deleted = false;
    root_ = deleteHelper(root_, id, deleted, trace);
    return deleted;
}

const Employee* EmployeeBST::search(int id, SimTrace* trace) const {
    Node* cur = root_;
    while (cur) {
        if (id == cur->key) {
            if (trace) trace->add("FOUND", "Found Employee #" + std::to_string(id) + " (" + cur->data.name + ").", id);
            return &cur->data;
        } else if (id < cur->key) {
            if (trace) trace->add("GO_LEFT", std::to_string(id) + " < " + std::to_string(cur->key) + " -> go left.", cur->key);
            cur = cur->left;
        } else {
            if (trace) trace->add("GO_RIGHT", std::to_string(id) + " > " + std::to_string(cur->key) + " -> go right.", cur->key);
            cur = cur->right;
        }
    }
    if (trace) trace->add("NOT_FOUND", "Employee #" + std::to_string(id) + " not found in BST.");
    return nullptr;
}

const Employee* EmployeeBST::findMin(SimTrace* trace) const {
    Node* cur = root_;
    if (!cur) return nullptr;
    while (cur->left) {
        if (trace) trace->add("GO_LEFT", "Moving left from #" + std::to_string(cur->key), cur->key);
        cur = cur->left;
    }
    if (trace) trace->add("FOUND", "Minimum Employee ID is #" + std::to_string(cur->key) + " (" + cur->data.name + ").", cur->key);
    return &cur->data;
}

const Employee* EmployeeBST::findMax(SimTrace* trace) const {
    Node* cur = root_;
    if (!cur) return nullptr;
    while (cur->right) {
        if (trace) trace->add("GO_RIGHT", "Moving right from #" + std::to_string(cur->key), cur->key);
        cur = cur->right;
    }
    if (trace) trace->add("FOUND", "Maximum Employee ID is #" + std::to_string(cur->key) + " (" + cur->data.name + ").", cur->key);
    return &cur->data;
}

bool EmployeeBST::validateHelper(Node* node, bool hasMin, int minVal, bool hasMax, int maxVal, SimTrace* trace) const {
    if (!node) return true;
    if ((hasMin && node->key <= minVal) || (hasMax && node->key >= maxVal)) {
        if (trace) trace->add("INVALID", "BST property violated at node #" + std::to_string(node->key), node->key);
        return false;
    }
    if (trace) {
        std::string lo = hasMin ? std::to_string(minVal) : "-inf";
        std::string hi = hasMax ? std::to_string(maxVal) : "+inf";
        trace->add("CHECK", "Node #" + std::to_string(node->key) + " satisfies (" + lo + ", " + hi + ")", node->key);
    }
    return validateHelper(node->left, hasMin, minVal, true, node->key, trace) &&
           validateHelper(node->right, true, node->key, hasMax, maxVal, trace);
}

bool EmployeeBST::validate(SimTrace* trace) const {
    return validateHelper(root_, false, 0, false, 0, trace);
}

JsonValue EmployeeBST::leftView(SimTrace* trace) const {
    JsonValue arr = JsonValue::array();
    if (!root_) return arr;
    BSTQueue q;
    q.push(root_);
    int lvl = 0;
    while (!q.empty()) {
        int sz = q.size();
        for (int i = 0; i < sz; ++i) {
            Node* cur = q.pop();
            if (i == 0) {
                arr.push(cur->key);
                if (trace) trace->add("LEFT_VIEW", "Level " + std::to_string(lvl) + ": leftmost node is #" + std::to_string(cur->key), cur->key);
            }
            if (cur->left) q.push(cur->left);
            if (cur->right) q.push(cur->right);
        }
        ++lvl;
    }
    return arr;
}

JsonValue EmployeeBST::rightView(SimTrace* trace) const {
    JsonValue arr = JsonValue::array();
    if (!root_) return arr;
    BSTQueue q;
    q.push(root_);
    int lvl = 0;
    while (!q.empty()) {
        int sz = q.size();
        for (int i = 0; i < sz; ++i) {
            Node* cur = q.pop();
            if (i == sz - 1) {
                arr.push(cur->key);
                if (trace) trace->add("RIGHT_VIEW", "Level " + std::to_string(lvl) + ": rightmost node is #" + std::to_string(cur->key), cur->key);
            }
            if (cur->left) q.push(cur->left);
            if (cur->right) q.push(cur->right);
        }
        ++lvl;
    }
    return arr;
}

int EmployeeBST::heightHelper(Node* node) const {
    if (!node) return 0;
    int l = heightHelper(node->left), r = heightHelper(node->right);
    return 1 + (l > r ? l : r);
}

int EmployeeBST::countHelper(Node* node) const {
    if (!node) return 0;
    return 1 + countHelper(node->left) + countHelper(node->right);
}

int EmployeeBST::height() const { return heightHelper(root_); }
int EmployeeBST::nodeCount() const { return countHelper(root_); }

void EmployeeBST::inorderHelper(Node* node, JsonValue& arr) const {
    if (!node) return;
    inorderHelper(node->left, arr);
    arr.push(node->key);
    inorderHelper(node->right, arr);
}

JsonValue EmployeeBST::nodeToJson(Node* node) const {
    if (!node) return JsonValue(nullptr);
    JsonValue obj = JsonValue::object();
    obj.set("key", node->key);
    obj.set("label", node->data.name);
    obj.set("department", node->data.department);
    obj.set("left", nodeToJson(node->left));
    obj.set("right", nodeToJson(node->right));
    return obj;
}

JsonValue EmployeeBST::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("height", height());
    obj.set("nodeCount", nodeCount());
    obj.set("valid", validate());
    JsonValue inArr = JsonValue::array();
    inorderHelper(root_, inArr);
    obj.set("inorder", inArr);
    obj.set("root", nodeToJson(root_));
    return obj;
}
