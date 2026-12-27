#include "../include/balanced_trees.hpp"
#include <algorithm>

// ==================== AVLTree ====================
AVLTree::AVLTree() : root_(nullptr) {}
AVLTree::~AVLTree() { clear(); }

void AVLTree::freeTree(Node* node) {
    if (!node) return;
    freeTree(node->left);
    freeTree(node->right);
    delete node;
}

void AVLTree::clear() {
    freeTree(root_);
    root_ = nullptr;
    rotations_.clear();
}

void AVLTree::updateHeight(Node* n) {
    if (!n) return;
    int lh = getHeight(n->left);
    int rh = getHeight(n->right);
    n->height = 1 + (lh > rh ? lh : rh);
}

AVLTree::Node* AVLTree::rotateRight(Node* y, SimTrace* trace, const std::string& reason) {
    Node* x = y->left;
    Node* T2 = x->right;
    x->right = y;
    y->left = T2;
    updateHeight(y);
    updateHeight(x);
    if (trace) trace->add("ROTATE_RIGHT", reason + " — Right rotation around node " + std::to_string(y->key) + "; new subtree root is " + std::to_string(x->key), x->key);
    return x;
}

AVLTree::Node* AVLTree::rotateLeft(Node* x, SimTrace* trace, const std::string& reason) {
    Node* y = x->right;
    Node* T2 = y->left;
    y->left = x;
    x->right = T2;
    updateHeight(x);
    updateHeight(y);
    if (trace) trace->add("ROTATE_LEFT", reason + " — Left rotation around node " + std::to_string(x->key) + "; new subtree root is " + std::to_string(y->key), y->key);
    return y;
}

AVLTree::Node* AVLTree::rebalance(Node* node, int key, bool isDelete, SimTrace* trace) {
    updateHeight(node);
    int bf = getBalance(node);

    // Left heavy
    if (bf > 1) {
        bool leftRightCase = isDelete ? (getBalance(node->left) < 0) : (key > node->left->key);
        if (!leftRightCase) {
            rotations_.pushBack("LL Rotation at " + std::to_string(node->key));
            if (trace) trace->add("IMBALANCE_LL", "Node " + std::to_string(node->key) + " has balance factor " + std::to_string(bf) + " (LL case).", node->key);
            return rotateRight(node, trace, "LL Case");
        } else {
            rotations_.pushBack("LR Rotation at " + std::to_string(node->key));
            if (trace) trace->add("IMBALANCE_LR", "Node " + std::to_string(node->key) + " has balance factor " + std::to_string(bf) + " (LR case).", node->key);
            node->left = rotateLeft(node->left, trace, "LR Step 1");
            return rotateRight(node, trace, "LR Step 2");
        }
    }

    // Right heavy
    if (bf < -1) {
        bool rightLeftCase = isDelete ? (getBalance(node->right) > 0) : (key < node->right->key);
        if (!rightLeftCase) {
            rotations_.pushBack("RR Rotation at " + std::to_string(node->key));
            if (trace) trace->add("IMBALANCE_RR", "Node " + std::to_string(node->key) + " has balance factor " + std::to_string(bf) + " (RR case).", node->key);
            return rotateLeft(node, trace, "RR Case");
        } else {
            rotations_.pushBack("RL Rotation at " + std::to_string(node->key));
            if (trace) trace->add("IMBALANCE_RL", "Node " + std::to_string(node->key) + " has balance factor " + std::to_string(bf) + " (RL case).", node->key);
            node->right = rotateRight(node->right, trace, "RL Step 1");
            return rotateLeft(node, trace, "RL Step 2");
        }
    }
    return node;
}

AVLTree::Node* AVLTree::insertHelper(Node* node, int key, const std::string& label, bool& inserted, SimTrace* trace) {
    if (!node) {
        inserted = true;
        if (trace) trace->add("INSERT", "Inserted key " + std::to_string(key) + " as new leaf (height=1, bf=0).", key);
        return new Node(key, label);
    }
    if (key < node->key) {
        if (trace) trace->add("GO_LEFT", std::to_string(key) + " < " + std::to_string(node->key), node->key);
        node->left = insertHelper(node->left, key, label, inserted, trace);
    } else if (key > node->key) {
        if (trace) trace->add("GO_RIGHT", std::to_string(key) + " > " + std::to_string(node->key), node->key);
        node->right = insertHelper(node->right, key, label, inserted, trace);
    } else {
        inserted = false;
        if (!label.empty()) node->label = label;
        if (trace) trace->add("DUPLICATE", "Key " + std::to_string(key) + " already exists in AVL tree.", key);
        return node;
    }
    return rebalance(node, key, false, trace);
}

bool AVLTree::insert(int key, const std::string& label, SimTrace* trace) {
    rotations_.clear();
    bool inserted = false;
    root_ = insertHelper(root_, key, label, inserted, trace);
    return inserted;
}

AVLTree::Node* AVLTree::minValueNode(Node* node) const {
    Node* cur = node;
    while (cur && cur->left) cur = cur->left;
    return cur;
}

AVLTree::Node* AVLTree::deleteHelper(Node* node, int key, bool& deleted, SimTrace* trace) {
    if (!node) {
        if (trace) trace->add("NOT_FOUND", "Key " + std::to_string(key) + " not found.");
        return nullptr;
    }
    if (key < node->key) {
        node->left = deleteHelper(node->left, key, deleted, trace);
    } else if (key > node->key) {
        node->right = deleteHelper(node->right, key, deleted, trace);
    } else {
        deleted = true;
        if (!node->left || !node->right) {
            Node* child = node->left ? node->left : node->right;
            if (trace) trace->add("DELETE", "Deleted node " + std::to_string(key) + ".", key);
            delete node;
            return child;
        } else {
            Node* succ = minValueNode(node->right);
            if (trace) trace->add("REPLACE", "Replaced node " + std::to_string(key) + " with inorder successor " + std::to_string(succ->key), succ->key);
            node->key = succ->key;
            node->label = succ->label;
            bool dummy = false;
            node->right = deleteHelper(node->right, succ->key, dummy, trace);
        }
    }
    return rebalance(node, key, true, trace);
}

bool AVLTree::remove(int key, SimTrace* trace) {
    rotations_.clear();
    bool deleted = false;
    root_ = deleteHelper(root_, key, deleted, trace);
    return deleted;
}

bool AVLTree::search(int key, SimTrace* trace) const {
    Node* cur = root_;
    while (cur) {
        if (key == cur->key) {
            if (trace) trace->add("FOUND", "Found key " + std::to_string(key) + " (bf=" + std::to_string(getBalance(cur)) + ").", key);
            return true;
        }
        cur = (key < cur->key) ? cur->left : cur->right;
    }
    if (trace) trace->add("NOT_FOUND", "Key " + std::to_string(key) + " not found in AVL tree.");
    return false;
}

int AVLTree::countHelper(Node* node) const {
    if (!node) return 0;
    return 1 + countHelper(node->left) + countHelper(node->right);
}

JsonValue AVLTree::nodeToJson(Node* node) const {
    if (!node) return JsonValue(nullptr);
    JsonValue obj = JsonValue::object();
    obj.set("key", node->key);
    obj.set("label", node->label);
    obj.set("height", node->height);
    obj.set("bf", getBalance(node));
    obj.set("left", nodeToJson(node->left));
    obj.set("right", nodeToJson(node->right));
    return obj;
}

JsonValue AVLTree::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "avl");
    obj.set("height", height());
    obj.set("nodeCount", nodeCount());
    JsonValue rots = JsonValue::array();
    for (size_t i = 0; i < rotations_.size(); ++i) rots.push(rotations_[i]);
    obj.set("lastRotations", rots);
    obj.set("root", nodeToJson(root_));
    return obj;
}

// ==================== RedBlackTree ====================
RedBlackTree::RedBlackTree() {
    nil_ = new Node(0, "", BLACK, nullptr);
    nil_->left = nil_->right = nil_->parent = nil_;
    root_ = nil_;
}

RedBlackTree::~RedBlackTree() {
    clear();
    delete nil_;
}

void RedBlackTree::freeSubtree(Node* n) {
    if (n == nil_) return;
    freeSubtree(n->left);
    freeSubtree(n->right);
    delete n;
}

void RedBlackTree::clear() {
    freeSubtree(root_);
    root_ = nil_;
    events_.clear();
}

void RedBlackTree::leftRotate(Node* x, SimTrace* trace) {
    Node* y = x->right;
    x->right = y->left;
    if (y->left != nil_) y->left->parent = x;
    y->parent = x->parent;
    if (x->parent == nil_) root_ = y;
    else if (x == x->parent->left) x->parent->left = y;
    else x->parent->right = y;
    y->left = x;
    x->parent = y;
    events_.pushBack("Left Rotate at " + std::to_string(x->key));
    if (trace) trace->add("ROTATE_LEFT", "Left rotated around node " + std::to_string(x->key) + ".", x->key);
}

void RedBlackTree::rightRotate(Node* y, SimTrace* trace) {
    Node* x = y->left;
    y->left = x->right;
    if (x->right != nil_) x->right->parent = y;
    x->parent = y->parent;
    if (y->parent == nil_) root_ = x;
    else if (y == y->parent->right) y->parent->right = x;
    else y->parent->left = x;
    x->right = y;
    y->parent = x;
    events_.pushBack("Right Rotate at " + std::to_string(y->key));
    if (trace) trace->add("ROTATE_RIGHT", "Right rotated around node " + std::to_string(y->key) + ".", y->key);
}

void RedBlackTree::insertFixup(Node* z, SimTrace* trace) {
    while (z->parent->color == RED) {
        if (z->parent == z->parent->parent->left) {
            Node* uncle = z->parent->parent->right;
            if (uncle->color == RED) {
                z->parent->color = BLACK;
                uncle->color = BLACK;
                z->parent->parent->color = RED;
                events_.pushBack("Recolor parent/uncle/grandparent near " + std::to_string(z->key));
                if (trace) trace->add("RECOLOR", "Red uncle case: recolored parent " + std::to_string(z->parent->key) + " & uncle " + std::to_string(uncle->key) + " BLACK, grandparent " + std::to_string(z->parent->parent->key) + " RED.", z->parent->parent->key);
                z = z->parent->parent;
            } else {
                if (z == z->parent->right) {
                    z = z->parent;
                    leftRotate(z, trace);
                }
                z->parent->color = BLACK;
                z->parent->parent->color = RED;
                if (trace) trace->add("RECOLOR", "Black uncle case: recolored parent " + std::to_string(z->parent->key) + " BLACK and grandparent " + std::to_string(z->parent->parent->key) + " RED.", z->parent->key);
                rightRotate(z->parent->parent, trace);
            }
        } else {
            Node* uncle = z->parent->parent->left;
            if (uncle->color == RED) {
                z->parent->color = BLACK;
                uncle->color = BLACK;
                z->parent->parent->color = RED;
                events_.pushBack("Recolor parent/uncle/grandparent near " + std::to_string(z->key));
                if (trace) trace->add("RECOLOR", "Red uncle case: recolored parent " + std::to_string(z->parent->key) + " & uncle " + std::to_string(uncle->key) + " BLACK, grandparent " + std::to_string(z->parent->parent->key) + " RED.", z->parent->parent->key);
                z = z->parent->parent;
            } else {
                if (z == z->parent->left) {
                    z = z->parent;
                    rightRotate(z, trace);
                }
                z->parent->color = BLACK;
                z->parent->parent->color = RED;
                if (trace) trace->add("RECOLOR", "Black uncle case: recolored parent " + std::to_string(z->parent->key) + " BLACK and grandparent " + std::to_string(z->parent->parent->key) + " RED.", z->parent->key);
                leftRotate(z->parent->parent, trace);
            }
        }
    }
    if (root_->color != BLACK) {
        root_->color = BLACK;
        if (trace) trace->add("ROOT_BLACK", "Ensured root node " + std::to_string(root_->key) + " is BLACK.", root_->key);
    }
}

bool RedBlackTree::insert(int key, const std::string& label, SimTrace* trace) {
    events_.clear();
    Node* y = nil_;
    Node* x = root_;
    while (x != nil_) {
        y = x;
        if (key == x->key) {
            if (!label.empty()) x->label = label;
            if (trace) trace->add("DUPLICATE", "Key " + std::to_string(key) + " already exists in Red-Black tree.", key);
            return false;
        }
        x = (key < x->key) ? x->left : x->right;
    }

    Node* z = new Node(key, label, RED, nil_);
    z->parent = y;
    if (y == nil_) root_ = z;
    else if (key < y->key) y->left = z;
    else y->right = z;

    if (trace) trace->add("INSERT", "Inserted key " + std::to_string(key) + " colored RED.", key);
    insertFixup(z, trace);
    return true;
}

void RedBlackTree::transplant(Node* u, Node* v) {
    if (u->parent == nil_) root_ = v;
    else if (u == u->parent->left) u->parent->left = v;
    else u->parent->right = v;
    v->parent = u->parent;
}

RedBlackTree::Node* RedBlackTree::minimum(Node* n) const {
    while (n->left != nil_) n = n->left;
    return n;
}

RedBlackTree::Node* RedBlackTree::searchNode(int key, SimTrace* trace) const {
    Node* cur = root_;
    while (cur != nil_) {
        if (key == cur->key) {
            if (trace) trace->add("FOUND", "Found key " + std::to_string(key) + " (" + (cur->color == RED ? "RED" : "BLACK") + ").", key);
            return cur;
        }
        cur = (key < cur->key) ? cur->left : cur->right;
    }
    if (trace) trace->add("NOT_FOUND", "Key " + std::to_string(key) + " not found in Red-Black tree.");
    return nil_;
}

bool RedBlackTree::search(int key, SimTrace* trace) const {
    return searchNode(key, trace) != nil_;
}

void RedBlackTree::deleteFixup(Node* x, SimTrace* trace) {
    while (x != root_ && x->color == BLACK) {
        if (x == x->parent->left) {
            Node* w = x->parent->right;
            if (w->color == RED) {
                w->color = BLACK;
                x->parent->color = RED;
                if (trace) trace->add("RECOLOR", "Delete fixup Case 1: recolored sibling " + std::to_string(w->key) + " BLACK.");
                leftRotate(x->parent, trace);
                w = x->parent->right;
            }
            if (w->left->color == BLACK && w->right->color == BLACK) {
                w->color = RED;
                if (trace) trace->add("RECOLOR", "Delete fixup Case 2: sibling " + std::to_string(w->key) + " colored RED.");
                x = x->parent;
            } else {
                if (w->right->color == BLACK) {
                    w->left->color = BLACK;
                    w->color = RED;
                    rightRotate(w, trace);
                    w = x->parent->right;
                }
                w->color = x->parent->color;
                x->parent->color = BLACK;
                w->right->color = BLACK;
                leftRotate(x->parent, trace);
                x = root_;
            }
        } else {
            Node* w = x->parent->left;
            if (w->color == RED) {
                w->color = BLACK;
                x->parent->color = RED;
                if (trace) trace->add("RECOLOR", "Delete fixup Case 1: recolored sibling " + std::to_string(w->key) + " BLACK.");
                rightRotate(x->parent, trace);
                w = x->parent->left;
            }
            if (w->right->color == BLACK && w->left->color == BLACK) {
                w->color = RED;
                if (trace) trace->add("RECOLOR", "Delete fixup Case 2: sibling " + std::to_string(w->key) + " colored RED.");
                x = x->parent;
            } else {
                if (w->left->color == BLACK) {
                    w->right->color = BLACK;
                    w->color = RED;
                    leftRotate(w, trace);
                    w = x->parent->left;
                }
                w->color = x->parent->color;
                x->parent->color = BLACK;
                w->left->color = BLACK;
                rightRotate(x->parent, trace);
                x = root_;
            }
        }
    }
    x->color = BLACK;
}

bool RedBlackTree::remove(int key, SimTrace* trace) {
    events_.clear();
    Node* z = searchNode(key, nullptr);
    if (z == nil_) {
        if (trace) trace->add("NOT_FOUND", "Key " + std::to_string(key) + " not found in Red-Black tree.");
        return false;
    }

    Node* y = z;
    Color yOrigColor = y->color;
    Node* x = nil_;

    if (z->left == nil_) {
        x = z->right;
        transplant(z, z->right);
    } else if (z->right == nil_) {
        x = z->left;
        transplant(z, z->left);
    } else {
        y = minimum(z->right);
        yOrigColor = y->color;
        x = y->right;
        if (y->parent == z) {
            x->parent = y;
        } else {
            transplant(y, y->right);
            y->right = z->right;
            y->right->parent = y;
        }
        transplant(z, y);
        y->left = z->left;
        y->left->parent = y;
        y->color = z->color;
    }

    delete z;
    if (trace) trace->add("DELETE", "Removed key " + std::to_string(key) + (yOrigColor == BLACK ? " (black node removed — running fixup)." : " (red node removed — no black-height violation)."), key);
    if (yOrigColor == BLACK) {
        deleteFixup(x, trace);
    }
    return true;
}

int RedBlackTree::countHelper(Node* n) const {
    if (n == nil_) return 0;
    return 1 + countHelper(n->left) + countHelper(n->right);
}

int RedBlackTree::heightHelper(Node* n) const {
    if (n == nil_) return 0;
    int l = heightHelper(n->left), r = heightHelper(n->right);
    return 1 + (l > r ? l : r);
}

JsonValue RedBlackTree::nodeToJson(Node* n) const {
    if (n == nil_) return JsonValue(nullptr);
    JsonValue obj = JsonValue::object();
    obj.set("key", n->key);
    obj.set("label", n->label);
    obj.set("color", n->color == RED ? "RED" : "BLACK");
    obj.set("left", nodeToJson(n->left));
    obj.set("right", nodeToJson(n->right));
    return obj;
}

JsonValue RedBlackTree::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "rbt");
    obj.set("height", height());
    obj.set("nodeCount", nodeCount());
    JsonValue evs = JsonValue::array();
    for (size_t i = 0; i < events_.size(); ++i) evs.push(events_[i]);
    obj.set("lastEvents", evs);
    obj.set("root", nodeToJson(root_));
    return obj;
}
