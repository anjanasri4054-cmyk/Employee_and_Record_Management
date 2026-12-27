#include "../include/AVLTree.h"
#include <chrono>

namespace ads {

AVLTree::~AVLTree() { clear(); }

void AVLTree::freeSubtree(Node* n) {
    if (!n) return;
    freeSubtree(n->left);
    freeSubtree(n->right);
    delete n;
}

void AVLTree::clear() {
    freeSubtree(root_);
    root_ = nullptr;
    size_ = 0;
}

void AVLTree::resetStats() {
    totalRotations_ = 0;
    totalComparisons_ = 0;
    llCount_ = rrCount_ = lrCount_ = rlCount_ = 0;
}

void AVLTree::updateHeight(Node* n) {
    if (!n) return;
    int lh = nodeHeight(n->left);
    int rh = nodeHeight(n->right);
    n->height = 1 + (lh > rh ? lh : rh);
}

// Right rotation (used for LL and step 2 of LR)
AVLTree::Node* AVLTree::rotateRight(Node* y, OperationMetrics* m, const std::string& label) {
    Node* x = y->left;
    Node* T2 = x->right;
    int rotatedRootKey = y->key;

    // Perform rotation
    x->right = y;
    y->left = T2;

    // Update heights bottom-up
    updateHeight(y);
    updateHeight(x);

    ++totalRotations_;
    if (m) {
        m->rotations++;
        std::string msg = label + ": Right Rotation around node #" + std::to_string(y->key) +
                          " -> new subtree root #" + std::to_string(x->key);
        m->balancingEvents.push_back(msg);
        m->addEvent("ROTATE_RIGHT", msg, x->key,
                    m->recordSnapshots ? nodeToJson(x) : JsonValue(nullptr), "subtree", rotatedRootKey);
    }
    return x;
}

// Left rotation (used for RR and step 2 of RL)
AVLTree::Node* AVLTree::rotateLeft(Node* x, OperationMetrics* m, const std::string& label) {
    Node* y = x->right;
    Node* T2 = y->left;
    int rotatedRootKey = x->key;

    // Perform rotation
    y->left = x;
    x->right = T2;

    // Update heights bottom-up
    updateHeight(x);
    updateHeight(y);

    ++totalRotations_;
    if (m) {
        m->rotations++;
        std::string msg = label + ": Left Rotation around node #" + std::to_string(x->key) +
                          " -> new subtree root #" + std::to_string(y->key);
        m->balancingEvents.push_back(msg);
        m->addEvent("ROTATE_LEFT", msg, y->key,
                    m->recordSnapshots ? nodeToJson(y) : JsonValue(nullptr), "subtree", rotatedRootKey);
    }
    return y;
}

// Checks balance factor after insert/delete and applies LL, RR, LR, or RL rotation.
AVLTree::Node* AVLTree::rebalance(Node* n, OperationMetrics* m, bool isDelete, int keyHint) {
    int previousHeight = n->height;
    updateHeight(n);
    int bf = balanceFactor(n);

    if (m) {
        m->addEvent("UPDATE_HEIGHT", "Updated height of node #" + std::to_string(n->key) +
                    " from " + std::to_string(previousHeight) + " to " + std::to_string(n->height) + ".", n->key,
                    m->recordSnapshots ? nodeToJson(n) : JsonValue(nullptr), "subtree", n->key);
        m->addEvent("CHECK_BF", "Node #" + std::to_string(n->key) +
                    " height=" + std::to_string(n->height) +
                    ", balanceFactor=" + std::to_string(bf), n->key,
                    m->recordSnapshots ? nodeToJson(n) : JsonValue(nullptr), "subtree", n->key);
    }

    // Left-heavy subtree (bf > 1)
    if (bf > 1) {
        bool isLR = isDelete ? (balanceFactor(n->left) < 0) : (keyHint > n->left->key);
        if (!isLR) {
            ++llCount_;
            if (m) m->addEvent("IMBALANCE_LL", "LL imbalance detected at #" + std::to_string(n->key) + " (bf=" + std::to_string(bf) + ").", n->key,
                               m->recordSnapshots ? nodeToJson(n) : JsonValue(nullptr), "subtree", n->key);
            return rotateRight(n, m, "LL Rotation");
        } else {
            ++lrCount_;
            if (m) m->addEvent("IMBALANCE_LR", "LR imbalance detected at #" + std::to_string(n->key) + " (bf=" + std::to_string(bf) + "). Performing Left then Right rotation.", n->key,
                               m->recordSnapshots ? nodeToJson(n) : JsonValue(nullptr), "subtree", n->key);
            n->left = rotateLeft(n->left, m, "LR Step 1");
            return rotateRight(n, m, "LR Step 2");
        }
    }

    // Right-heavy subtree (bf < -1)
    if (bf < -1) {
        bool isRL = isDelete ? (balanceFactor(n->right) > 0) : (keyHint < n->right->key);
        if (!isRL) {
            ++rrCount_;
            if (m) m->addEvent("IMBALANCE_RR", "RR imbalance detected at #" + std::to_string(n->key) + " (bf=" + std::to_string(bf) + ").", n->key,
                               m->recordSnapshots ? nodeToJson(n) : JsonValue(nullptr), "subtree", n->key);
            return rotateLeft(n, m, "RR Rotation");
        } else {
            ++rlCount_;
            if (m) m->addEvent("IMBALANCE_RL", "RL imbalance detected at #" + std::to_string(n->key) + " (bf=" + std::to_string(bf) + "). Performing Right then Left rotation.", n->key,
                               m->recordSnapshots ? nodeToJson(n) : JsonValue(nullptr), "subtree", n->key);
            n->right = rotateRight(n->right, m, "RL Step 1");
            return rotateLeft(n, m, "RL Step 2");
        }
    }
    return n;
}

AVLTree::Node* AVLTree::insertRec(Node* n, const Employee& e, bool& inserted, OperationMetrics* m) {
    if (!n) {
        inserted = true;
        ++size_;
        Node* leaf = new Node(e);
        if (m) m->addEvent("INSERT", "Inserted Employee #" + std::to_string(e.id) + " (" + e.name + ") as new leaf.", e.id,
                           m->recordSnapshots && size_ == 1 ? nodeToJson(leaf) : JsonValue(nullptr),
                           m->recordSnapshots && size_ == 1 ? "root" : "");
        return leaf;
    }

    ++totalComparisons_;
    if (m) {
        m->comparisons++;
        m->nodesVisited++;
        m->searchPath.push_back(n->key);
    }

    if (e.id < n->key) {
        if (m) m->addEvent("GO_LEFT", std::to_string(e.id) + " < " + std::to_string(n->key) + " -> traverse left.", n->key);
        n->left = insertRec(n->left, e, inserted, m);
        if (inserted && m) m->addEvent("ATTACH", "Attached Employee #" + std::to_string(e.id) +
                                        " as the left child of #" + std::to_string(n->key) + ".", n->key,
                                        m->recordSnapshots ? nodeToJson(n) : JsonValue(nullptr), "subtree", n->key);
    } else if (e.id > n->key) {
        if (m) m->addEvent("GO_RIGHT", std::to_string(e.id) + " > " + std::to_string(n->key) + " -> traverse right.", n->key);
        n->right = insertRec(n->right, e, inserted, m);
        if (inserted && m) m->addEvent("ATTACH", "Attached Employee #" + std::to_string(e.id) +
                                        " as the right child of #" + std::to_string(n->key) + ".", n->key,
                                        m->recordSnapshots ? nodeToJson(n) : JsonValue(nullptr), "subtree", n->key);
    } else {
        inserted = false;
        if (m) m->addEvent("DUPLICATE", "Duplicate Employee ID #" + std::to_string(e.id) + " rejected.", n->key);
        return n;
    }

    if (!inserted) return n;
    return rebalance(n, m, false, e.id);
}

bool AVLTree::insert(const Employee& e, OperationMetrics* m, bool recordSnapshots) {
    auto t0 = std::chrono::steady_clock::now();
    if (m) m->recordSnapshots = recordSnapshots;
    if (m) m->heightBefore = height();
    bool inserted = false;
    root_ = insertRec(root_, e, inserted, m);
    auto t1 = std::chrono::steady_clock::now();

    if (m) {
        m->success = inserted;
        m->heightAfter = height();
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
        m->message = inserted
            ? ("Inserted Employee #" + std::to_string(e.id) + " into AVL Tree (" + std::to_string(m->rotations) + " rotation(s)).")
            : ("Duplicate Employee ID #" + std::to_string(e.id) + " already exists.");
        if (recordSnapshots) {
            ValidationResult vr = validate();
            m->addEvent("VALIDATE", vr.valid ? "AVL ordering and balance properties passed." : "AVL validation failed.", e.id, nodeToJson(root_));
            m->addEvent("FINAL", m->message, e.id, nodeToJson(root_));
        }
    }
    return inserted;
}

bool AVLTree::update(const Employee& e, OperationMetrics* m) {
    auto t0 = std::chrono::steady_clock::now();
    Node* cur = root_;
    while (cur) {
        ++totalComparisons_;
        if (m) { m->comparisons++; m->nodesVisited++; m->searchPath.push_back(cur->key); }
        if (e.id == cur->key) {
            cur->data = e;
            auto t1 = std::chrono::steady_clock::now();
            if (m) {
                m->found = true; m->success = true;
                m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
                m->message = "Updated Employee #" + std::to_string(e.id) + " in AVL Tree.";
                m->addEvent("UPDATE", m->message, e.id);
            }
            return true;
        }
        cur = (e.id < cur->key) ? cur->left : cur->right;
    }
    auto t1 = std::chrono::steady_clock::now();
    if (m) {
        m->found = false; m->success = false;
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
        m->message = "Employee #" + std::to_string(e.id) + " not found for update.";
    }
    return false;
}

AVLTree::Node* AVLTree::findMin(Node* n) const {
    while (n && n->left) n = n->left;
    return n;
}

AVLTree::Node* AVLTree::deleteRec(Node* n, int key, bool& deleted, OperationMetrics* m) {
    if (!n) {
        if (m) m->addEvent("NOT_FOUND", "Employee #" + std::to_string(key) + " not found in AVL Tree.");
        return nullptr;
    }

    const int originalSubtreeRootKey = n->key;
    ++totalComparisons_;
    if (m) {
        m->comparisons++;
        m->nodesVisited++;
        m->searchPath.push_back(n->key);
    }

    if (key < n->key) {
        if (m) m->addEvent("GO_LEFT", std::to_string(key) + " < " + std::to_string(n->key), n->key);
        n->left = deleteRec(n->left, key, deleted, m);
    } else if (key > n->key) {
        if (m) m->addEvent("GO_RIGHT", std::to_string(key) + " > " + std::to_string(n->key), n->key);
        n->right = deleteRec(n->right, key, deleted, m);
    } else {
        deleted = true;
        if (!n->left || !n->right) {
            Node* child = n->left ? n->left : n->right;
            if (m) m->addEvent("DELETE", "Deleted node #" + std::to_string(key) + (child ? " (promoted single child #" + std::to_string(child->key) + ")." : " (leaf node)."), key);
            delete n;
            --size_;
            return child;
        }
        Node* succ = findMin(n->right);
        if (m) m->addEvent("REPLACE", "Node #" + std::to_string(key) + " has 2 children. Replacing with inorder successor #" + std::to_string(succ->key) + ".", succ->key);
        n->key = succ->key;
        n->data = succ->data;
        bool dummy = false;
        n->right = deleteRec(n->right, succ->key, dummy, m);
    }

    if (!deleted) return n;
    if (m) m->addEvent("ATTACH", "Updated the subtree rooted at #" + std::to_string(originalSubtreeRootKey) +
                       " after deleting #" + std::to_string(key) + ".", originalSubtreeRootKey,
                       m->recordSnapshots ? nodeToJson(n) : JsonValue(nullptr), "subtree", originalSubtreeRootKey);
    return rebalance(n, m, true, key);
}

bool AVLTree::remove(int key, OperationMetrics* m, bool recordSnapshots) {
    auto t0 = std::chrono::steady_clock::now();
    if (m) m->recordSnapshots = recordSnapshots;
    if (m) m->heightBefore = height();
    bool deleted = false;
    root_ = deleteRec(root_, key, deleted, m);
    auto t1 = std::chrono::steady_clock::now();

    if (m) {
        m->success = deleted;
        m->found = deleted;
        m->heightAfter = height();
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
        m->message = deleted
            ? ("Deleted Employee #" + std::to_string(key) + " from AVL Tree (" + std::to_string(m->rotations) + " rotation(s)).")
            : ("Employee #" + std::to_string(key) + " does not exist.");
        if (recordSnapshots) {
            ValidationResult vr = validate();
            m->addEvent("VALIDATE", vr.valid ? "AVL ordering and balance properties passed." : "AVL validation failed.", key, nodeToJson(root_));
            m->addEvent("FINAL", m->message, key, nodeToJson(root_));
        }
    }
    return deleted;
}

const Employee* AVLTree::search(int key, OperationMetrics* m) const {
    auto t0 = std::chrono::steady_clock::now();
    Node* cur = root_;
    while (cur) {
        if (m) { m->comparisons++; m->nodesVisited++; m->searchPath.push_back(cur->key); }
        if (key == cur->key) {
            auto t1 = std::chrono::steady_clock::now();
            if (m) {
                m->found = true; m->success = true;
                m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
                m->message = "Found #" + std::to_string(key) + " in AVL Tree after " + std::to_string(m->comparisons) + " comparison(s).";
                m->addEvent("FOUND", m->message, key);
            }
            return &cur->data;
        }
        if (m) m->addEvent(key < cur->key ? "GO_LEFT" : "GO_RIGHT",
                           std::to_string(key) + (key < cur->key ? " < " : " > ") + std::to_string(cur->key),
                           cur->key);
        cur = (key < cur->key) ? cur->left : cur->right;
    }
    auto t1 = std::chrono::steady_clock::now();
    if (m) {
        m->found = false;
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
        m->message = "Employee #" + std::to_string(key) + " not found in AVL Tree.";
        m->addEvent("NOT_FOUND", m->message, key);
    }
    return nullptr;
}

void AVLTree::inorderRec(Node* n, std::vector<Employee>& out) const {
    if (!n) return;
    inorderRec(n->left, out);
    out.push_back(n->data);
    inorderRec(n->right, out);
}

void AVLTree::reverseInorderRec(Node* n, std::vector<Employee>& out) const {
    if (!n) return;
    reverseInorderRec(n->right, out);
    out.push_back(n->data);
    reverseInorderRec(n->left, out);
}

void AVLTree::rangeRec(Node* n, int minId, int maxId, std::vector<Employee>& out, int& cmp) const {
    if (!n) return;
    ++cmp;
    if (n->key > minId) rangeRec(n->left, minId, maxId, out, cmp);
    if (n->key >= minId && n->key <= maxId) out.push_back(n->data);
    if (n->key < maxId) rangeRec(n->right, minId, maxId, out, cmp);
}

std::vector<Employee> AVLTree::rangeQuery(int minId, int maxId, int* comparisons) const {
    std::vector<Employee> out;
    int cmp = 0;
    rangeRec(root_, minId, maxId, out, cmp);
    if (comparisons) *comparisons = cmp;
    return out;
}

std::vector<Employee> AVLTree::getAscending() const {
    std::vector<Employee> out;
    out.reserve(size_);
    inorderRec(root_, out);
    return out;
}

std::vector<Employee> AVLTree::getDescending() const {
    std::vector<Employee> out;
    out.reserve(size_);
    reverseInorderRec(root_, out);
    return out;
}

bool AVLTree::validateRec(Node* n, bool hasLo, int lo, bool hasHi, int hi, ValidationResult& vr) const {
    if (!n) return true;
    if ((hasLo && n->key <= lo) || (hasHi && n->key >= hi)) {
        vr.valid = false;
        vr.errors.push_back("BST ordering violated at AVL node #" + std::to_string(n->key));
        return false;
    }
    bool leftOk = validateRec(n->left, hasLo, lo, true, n->key, vr);
    bool rightOk = validateRec(n->right, true, n->key, hasHi, hi, vr);
    int expectedH = 1 + (nodeHeight(n->left) > nodeHeight(n->right) ? nodeHeight(n->left) : nodeHeight(n->right));
    if (n->height != expectedH) {
        vr.valid = false;
        vr.errors.push_back("Height mismatch at AVL node #" + std::to_string(n->key) +
                            ": stored=" + std::to_string(n->height) + ", expected=" + std::to_string(expectedH));
        return false;
    }
    int bf = balanceFactor(n);
    if (bf < -1 || bf > 1) {
        vr.valid = false;
        vr.errors.push_back("Balance factor violation at AVL node #" + std::to_string(n->key) +
                            ": bf=" + std::to_string(bf));
        return false;
    }
    return leftOk && rightOk;
}

ValidationResult AVLTree::validate() const {
    ValidationResult vr;
    vr.structure = "AVL Tree";
    vr.nodeCount = size_;
    vr.height = height();
    bool ok = validateRec(root_, false, 0, false, 0, vr);
    if (ok) {
        vr.checks.push_back("BST ordering verified across all nodes.");
        vr.checks.push_back("Stored node heights match actual subtree heights.");
        vr.checks.push_back("Every node balance factor is in {-1, 0, +1}.");
    }
    return vr;
}

JsonValue AVLTree::nodeToJson(Node* n) const {
    if (!n) return JsonValue(nullptr);
    JsonValue o = JsonValue::object();
    o.set("key", n->key);
    o.set("name", n->data.name);
    o.set("department", n->data.department);
    o.set("height", n->height);
    o.set("bf", balanceFactor(n));
    o.set("left", nodeToJson(n->left));
    o.set("right", nodeToJson(n->right));
    return o;
}

JsonValue AVLTree::statsJson() const {
    JsonValue o = JsonValue::object();
    o.set("size", size_);
    o.set("height", height());
    o.set("rotations", static_cast<double>(totalRotations_));
    o.set("comparisons", static_cast<double>(totalComparisons_));
    o.set("ll", static_cast<double>(llCount_));
    o.set("rr", static_cast<double>(rrCount_));
    o.set("lr", static_cast<double>(lrCount_));
    o.set("rl", static_cast<double>(rlCount_));
    o.set("valid", validate().valid);
    return o;
}

JsonValue AVLTree::toJson() const {
    JsonValue o = statsJson();
    o.set("type", "avl");
    o.set("validation", validate().toJson());
    o.set("root", nodeToJson(root_));
    return o;
}

} // namespace ads
