#include "../include/RedBlackTree.h"
#include <chrono>

namespace ads {

RedBlackTree::RedBlackTree() {
    Employee dummy;
    nil_ = new Node(0, dummy, BLACK, nullptr);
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
    size_ = 0;
}

void RedBlackTree::resetStats() {
    totalRotations_ = 0;
    totalRecolorings_ = 0;
    totalComparisons_ = 0;
}

void RedBlackTree::leftRotate(Node* x, OperationMetrics* m, bool recordSnapshots) {
    Node* y = x->right;
    x->right = y->left;
    if (y->left != nil_) y->left->parent = x;
    y->parent = x->parent;
    if (x->parent == nil_) root_ = y;
    else if (x == x->parent->left) x->parent->left = y;
    else x->parent->right = y;
    y->left = x;
    x->parent = y;

    ++totalRotations_;
    if (m) {
        m->rotations++;
        std::string msg = "Left Rotation around node #" + std::to_string(x->key) + " -> #" + std::to_string(y->key) + " moves up.";
        m->balancingEvents.push_back(msg);
        m->addEvent("ROTATE_LEFT", msg, y->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
    }
}

void RedBlackTree::rightRotate(Node* y, OperationMetrics* m, bool recordSnapshots) {
    Node* x = y->left;
    y->left = x->right;
    if (x->right != nil_) x->right->parent = y;
    x->parent = y->parent;
    if (y->parent == nil_) root_ = x;
    else if (y == y->parent->right) y->parent->right = x;
    else y->parent->left = x;
    x->right = y;
    y->parent = x;

    ++totalRotations_;
    if (m) {
        m->rotations++;
        std::string msg = "Right Rotation around node #" + std::to_string(y->key) + " -> #" + std::to_string(x->key) + " moves up.";
        m->balancingEvents.push_back(msg);
        m->addEvent("ROTATE_RIGHT", msg, x->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
    }
}

void RedBlackTree::insertFixup(Node* z, OperationMetrics* m, bool recordSnapshots) {
    while (z->parent->color == RED) {
        if (m) m->addEvent("VIOLATION", "Double-RED violation between #" + std::to_string(z->key) + " and parent #" + std::to_string(z->parent->key), z->key,
                           recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));

        if (z->parent == z->parent->parent->left) {
            Node* uncle = z->parent->parent->right;
            if (m) m->addEvent("UNCLE_CHECK", "Uncle #" + std::to_string(uncle->key) +
                               (uncle->color == RED ? " is RED." : " is BLACK."), uncle->key,
                               recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
            if (uncle->color == RED) {
                // Case 1: Red uncle -> recolor parent, uncle, grandparent
                z->parent->color = BLACK;
                uncle->color = BLACK;
                z->parent->parent->color = RED;
                totalRecolorings_ += 3;
                if (m) {
                    m->recolorings += 3;
                    std::string msg = "Case 1 (Red Uncle #" + std::to_string(uncle->key) + "): Recolored parent #" +
                                      std::to_string(z->parent->key) + " & uncle BLACK, grandparent #" +
                                      std::to_string(z->parent->parent->key) + " RED.";
                    m->balancingEvents.push_back(msg);
                    m->addEvent("RECOLOR", msg, z->parent->parent->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
                }
                z = z->parent->parent;
            } else {
                if (z == z->parent->right) {
                    // Case 2: Triangle -> left rotate to form line
                    z = z->parent;
                    leftRotate(z, m, recordSnapshots);
                }
                // Case 3: Line -> recolor + right rotate
                z->parent->color = BLACK;
                z->parent->parent->color = RED;
                totalRecolorings_ += 2;
                if (m) {
                    m->recolorings += 2;
                    std::string msg = "Case 3 (Black Uncle): Recolored parent #" + std::to_string(z->parent->key) +
                                      " BLACK and grandparent #" + std::to_string(z->parent->parent->key) + " RED.";
                    m->balancingEvents.push_back(msg);
                    m->addEvent("RECOLOR", msg, z->parent->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
                }
                rightRotate(z->parent->parent, m, recordSnapshots);
            }
        } else {
            Node* uncle = z->parent->parent->left;
            if (m) m->addEvent("UNCLE_CHECK", "Uncle #" + std::to_string(uncle->key) +
                               (uncle->color == RED ? " is RED." : " is BLACK."), uncle->key,
                               recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
            if (uncle->color == RED) {
                z->parent->color = BLACK;
                uncle->color = BLACK;
                z->parent->parent->color = RED;
                totalRecolorings_ += 3;
                if (m) {
                    m->recolorings += 3;
                    std::string msg = "Case 1 (Red Uncle #" + std::to_string(uncle->key) + "): Recolored parent #" +
                                      std::to_string(z->parent->key) + " & uncle BLACK, grandparent #" +
                                      std::to_string(z->parent->parent->key) + " RED.";
                    m->balancingEvents.push_back(msg);
                    m->addEvent("RECOLOR", msg, z->parent->parent->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
                }
                z = z->parent->parent;
            } else {
                if (z == z->parent->left) {
                    z = z->parent;
                    rightRotate(z, m, recordSnapshots);
                }
                z->parent->color = BLACK;
                z->parent->parent->color = RED;
                totalRecolorings_ += 2;
                if (m) {
                    m->recolorings += 2;
                    std::string msg = "Case 3 (Black Uncle): Recolored parent #" + std::to_string(z->parent->key) +
                                      " BLACK and grandparent #" + std::to_string(z->parent->parent->key) + " RED.";
                    m->balancingEvents.push_back(msg);
                    m->addEvent("RECOLOR", msg, z->parent->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
                }
                leftRotate(z->parent->parent, m, recordSnapshots);
            }
        }
    }

    if (root_->color != BLACK) {
        root_->color = BLACK;
        ++totalRecolorings_;
        if (m) {
            m->recolorings++;
            m->addEvent("ROOT_BLACK", "Enforced root property: colored root #" + std::to_string(root_->key) + " BLACK.", root_->key,
                        recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
        }
    }
}

bool RedBlackTree::insert(const Employee& e, OperationMetrics* m, bool recordSnapshots) {
    auto t0 = std::chrono::steady_clock::now();
    if (m) m->heightBefore = height();

    Node* y = nil_;
    Node* x = root_;
    while (x != nil_) {
        y = x;
        ++totalComparisons_;
        if (m) { m->comparisons++; m->nodesVisited++; m->searchPath.push_back(x->key); }
        if (e.id == x->key) {
            auto t1 = std::chrono::steady_clock::now();
            if (m) {
                m->success = false;
                m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
                m->message = "Duplicate Employee ID #" + std::to_string(e.id) + " rejected in Red-Black Tree.";
                m->addEvent("DUPLICATE", m->message, e.id, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
            }
            return false;
        }
        if (m) m->addEvent(e.id < x->key ? "GO_LEFT" : "GO_RIGHT",
                           std::to_string(e.id) + (e.id < x->key ? " < " : " > ") + std::to_string(x->key),
                           x->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
        x = (e.id < x->key) ? x->left : x->right;
    }

    Node* z = new Node(e.id, e, RED, nil_);
    z->parent = y;
    if (y == nil_) root_ = z;
    else if (z->key < y->key) y->left = z;
    else y->right = z;
    ++size_;

    if (m) m->addEvent("INSERT", "Inserted Employee #" + std::to_string(e.id) + " colored RED.", e.id, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
    insertFixup(z, m, recordSnapshots);

    auto t1 = std::chrono::steady_clock::now();
    if (m) {
        m->success = true;
        m->heightAfter = height();
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
        m->message = "Inserted #" + std::to_string(e.id) + " into Red-Black Tree (" +
                     std::to_string(m->rotations) + " rotation(s), " +
                     std::to_string(m->recolorings) + " recoloring(s)).";
        if (recordSnapshots) {
            ValidationResult vr = validate();
            m->addEvent("VALIDATE", vr.valid ? "Red-Black properties passed." : "Red-Black validation failed.", e.id, nodeToJson(root_));
            m->addEvent("FINAL", m->message, e.id, nodeToJson(root_));
        }
    }
    return true;
}

RedBlackTree::Node* RedBlackTree::searchNode(int key, OperationMetrics* m) const {
    Node* cur = root_;
    while (cur != nil_) {
        if (m) { m->comparisons++; m->nodesVisited++; m->searchPath.push_back(cur->key); }
        if (key == cur->key) return cur;
        if (m) m->addEvent(key < cur->key ? "GO_LEFT" : "GO_RIGHT",
                           std::to_string(key) + (key < cur->key ? " < " : " > ") + std::to_string(cur->key),
                           cur->key);
        cur = (key < cur->key) ? cur->left : cur->right;
    }
    return nil_;
}

const Employee* RedBlackTree::search(int key, OperationMetrics* m) const {
    auto t0 = std::chrono::steady_clock::now();
    Node* n = searchNode(key, m);
    auto t1 = std::chrono::steady_clock::now();
    if (n != nil_) {
        if (m) {
            m->found = true; m->success = true;
            m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
            m->message = "Found #" + std::to_string(key) + " (" + (n->color == RED ? "RED" : "BLACK") + ") in Red-Black Tree after " + std::to_string(m->comparisons) + " comparison(s).";
            m->addEvent("FOUND", m->message, key);
        }
        return &n->data;
    }
    if (m) {
        m->found = false;
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
        m->message = "Employee #" + std::to_string(key) + " not found in Red-Black Tree.";
        m->addEvent("NOT_FOUND", m->message, key);
    }
    return nullptr;
}

bool RedBlackTree::update(const Employee& e, OperationMetrics* m) {
    auto t0 = std::chrono::steady_clock::now();
    Node* n = searchNode(e.id, m);
    auto t1 = std::chrono::steady_clock::now();
    if (n != nil_) {
        n->data = e;
        if (m) {
            m->found = true; m->success = true;
            m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
            m->message = "Updated Employee #" + std::to_string(e.id) + " in Red-Black Tree.";
        }
        return true;
    }
    if (m) {
        m->found = false; m->success = false;
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
        m->message = "Employee #" + std::to_string(e.id) + " not found in Red-Black Tree.";
    }
    return false;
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

void RedBlackTree::deleteFixup(Node* x, OperationMetrics* m, bool recordSnapshots) {
    while (x != root_ && x->color == BLACK) {
        if (x == x->parent->left) {
            Node* w = x->parent->right;
            if (w->color == RED) {
                w->color = BLACK;
                x->parent->color = RED;
                totalRecolorings_ += 2;
                if (m) { m->recolorings += 2; m->addEvent("RECOLOR", "Delete Case 1: Red sibling #" + std::to_string(w->key) + " recolored BLACK.", w->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr)); }
                leftRotate(x->parent, m, recordSnapshots);
                w = x->parent->right;
            }
            if (w->left->color == BLACK && w->right->color == BLACK) {
                w->color = RED;
                totalRecolorings_++;
                if (m) { m->recolorings++; m->addEvent("RECOLOR", "Delete Case 2: Both sibling children BLACK; recolored sibling #" + std::to_string(w->key) + " RED.", w->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr)); }
                x = x->parent;
            } else {
                if (w->right->color == BLACK) {
                    w->left->color = BLACK;
                    w->color = RED;
                    totalRecolorings_ += 2;
                    if (m) { m->recolorings += 2; m->addEvent("RECOLOR", "Delete Case 3: Near nephew RED; recoloring and rotating right at sibling.", w->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr)); }
                    rightRotate(w, m, recordSnapshots);
                    w = x->parent->right;
                }
                w->color = x->parent->color;
                x->parent->color = BLACK;
                w->right->color = BLACK;
                totalRecolorings_ += 3;
                if (m) { m->recolorings += 3; m->addEvent("RECOLOR", "Delete Case 4: Far nephew RED; recoloring and rotating left at parent.", x->parent->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr)); }
                leftRotate(x->parent, m, recordSnapshots);
                x = root_;
            }
        } else {
            Node* w = x->parent->left;
            if (w->color == RED) {
                w->color = BLACK;
                x->parent->color = RED;
                totalRecolorings_ += 2;
                if (m) { m->recolorings += 2; m->addEvent("RECOLOR", "Delete Case 1: Red sibling #" + std::to_string(w->key) + " recolored BLACK.", w->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr)); }
                rightRotate(x->parent, m, recordSnapshots);
                w = x->parent->left;
            }
            if (w->right->color == BLACK && w->left->color == BLACK) {
                w->color = RED;
                totalRecolorings_++;
                if (m) { m->recolorings++; m->addEvent("RECOLOR", "Delete Case 2: Both sibling children BLACK; recolored sibling #" + std::to_string(w->key) + " RED.", w->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr)); }
                x = x->parent;
            } else {
                if (w->left->color == BLACK) {
                    w->right->color = BLACK;
                    w->color = RED;
                    totalRecolorings_ += 2;
                    if (m) { m->recolorings += 2; m->addEvent("RECOLOR", "Delete Case 3: Near nephew RED; recoloring and rotating left at sibling.", w->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr)); }
                    leftRotate(w, m, recordSnapshots);
                    w = x->parent->left;
                }
                w->color = x->parent->color;
                x->parent->color = BLACK;
                w->left->color = BLACK;
                totalRecolorings_ += 3;
                if (m) { m->recolorings += 3; m->addEvent("RECOLOR", "Delete Case 4: Far nephew RED; recoloring and rotating right at parent.", x->parent->key, recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr)); }
                rightRotate(x->parent, m, recordSnapshots);
                x = root_;
            }
        }
    }
    if (x->color != BLACK) {
        x->color = BLACK;
        totalRecolorings_++;
        if (m) {
            m->recolorings++;
            m->addEvent("RECOLOR", "Delete fixup colored node #" + std::to_string(x->key) + " BLACK.", x->key,
                        recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
        }
    }
    if (recordSnapshots && m) {
        m->addEvent("FIXUP_DONE", "Red-Black deletion fixup complete.", -1, nodeToJson(root_));
    }
}

bool RedBlackTree::remove(int key, OperationMetrics* m, bool recordSnapshots) {
    auto t0 = std::chrono::steady_clock::now();
    if (m) m->heightBefore = height();

    Node* z = searchNode(key, m);
    if (z == nil_) {
        auto t1 = std::chrono::steady_clock::now();
        if (m) {
            m->success = false; m->found = false;
            m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
            m->message = "Employee #" + std::to_string(key) + " does not exist.";
            m->addEvent("NOT_FOUND", m->message, key);
        }
        return false;
    }

    Node* y = z;
    Color yOrig = y->color;
    Node* x = nil_;

    if (z->left == nil_) {
        x = z->right;
        transplant(z, z->right);
    } else if (z->right == nil_) {
        x = z->left;
        transplant(z, z->left);
    } else {
        y = minimum(z->right);
        yOrig = y->color;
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
    --size_;

    if (m) m->addEvent("DELETE", "Removed #" + std::to_string(key) + (yOrig == BLACK ? " (BLACK node removed — running fixup)." : " (RED node removed — black-height preserved)."), key,
                       recordSnapshots ? nodeToJson(root_) : JsonValue(nullptr));
    if (yOrig == BLACK) {
        deleteFixup(x, m, recordSnapshots);
    }

    auto t1 = std::chrono::steady_clock::now();
    if (m) {
        m->success = true; m->found = true;
        m->heightAfter = height();
        m->elapsedMicros = std::chrono::duration<double, std::micro>(t1 - t0).count();
        m->message = "Deleted #" + std::to_string(key) + " from Red-Black Tree (" +
                     std::to_string(m->rotations) + " rotation(s), " +
                     std::to_string(m->recolorings) + " recoloring(s)).";
        if (recordSnapshots) {
            ValidationResult vr = validate();
            m->addEvent("VALIDATE", vr.valid ? "Red-Black properties passed." : "Red-Black validation failed.", key, nodeToJson(root_));
            m->addEvent("FINAL", m->message, key, nodeToJson(root_));
        }
    }
    return true;
}

int RedBlackTree::heightRec(Node* n) const {
    if (n == nil_) return 0;
    int l = heightRec(n->left), r = heightRec(n->right);
    return 1 + (l > r ? l : r);
}

void RedBlackTree::inorderRec(Node* n, std::vector<Employee>& out) const {
    if (n == nil_) return;
    inorderRec(n->left, out);
    out.push_back(n->data);
    inorderRec(n->right, out);
}

void RedBlackTree::reverseInorderRec(Node* n, std::vector<Employee>& out) const {
    if (n == nil_) return;
    reverseInorderRec(n->right, out);
    out.push_back(n->data);
    reverseInorderRec(n->left, out);
}

void RedBlackTree::rangeRec(Node* n, int minId, int maxId, std::vector<Employee>& out, int& cmp) const {
    if (n == nil_) return;
    ++cmp;
    if (n->key > minId) rangeRec(n->left, minId, maxId, out, cmp);
    if (n->key >= minId && n->key <= maxId) out.push_back(n->data);
    if (n->key < maxId) rangeRec(n->right, minId, maxId, out, cmp);
}

std::vector<Employee> RedBlackTree::rangeQuery(int minId, int maxId, int* comparisons) const {
    std::vector<Employee> out;
    int cmp = 0;
    rangeRec(root_, minId, maxId, out, cmp);
    if (comparisons) *comparisons = cmp;
    return out;
}

std::vector<Employee> RedBlackTree::getAscending() const {
    std::vector<Employee> out;
    out.reserve(size_);
    inorderRec(root_, out);
    return out;
}

std::vector<Employee> RedBlackTree::getDescending() const {
    std::vector<Employee> out;
    out.reserve(size_);
    reverseInorderRec(root_, out);
    return out;
}

bool RedBlackTree::validateRec(Node* n, bool hasLo, int lo, bool hasHi, int hi,
                               int curBlack, int& expectedBlack, ValidationResult& vr) const {
    if (n == nil_) {
        if (expectedBlack < 0) expectedBlack = curBlack;
        else if (curBlack != expectedBlack) {
            vr.valid = false;
            vr.errors.push_back("Black-height mismatch: path has " + std::to_string(curBlack) +
                                " vs expected " + std::to_string(expectedBlack));
            return false;
        }
        return true;
    }
    if ((hasLo && n->key <= lo) || (hasHi && n->key >= hi)) {
        vr.valid = false;
        vr.errors.push_back("BST ordering violated at RB node #" + std::to_string(n->key));
        return false;
    }
    if (n->left != nil_ && n->left->parent != n) {
        vr.valid = false;
        vr.errors.push_back("Invalid left parent pointer at RB node #" + std::to_string(n->key));
        return false;
    }
    if (n->right != nil_ && n->right->parent != n) {
        vr.valid = false;
        vr.errors.push_back("Invalid right parent pointer at RB node #" + std::to_string(n->key));
        return false;
    }
    if (n->color == RED && (n->left->color == RED || n->right->color == RED)) {
        vr.valid = false;
        vr.errors.push_back("Red-Red violation at RB node #" + std::to_string(n->key));
        return false;
    }
    int nextBlack = curBlack + (n->color == BLACK ? 1 : 0);
    return validateRec(n->left, hasLo, lo, true, n->key, nextBlack, expectedBlack, vr) &&
           validateRec(n->right, true, n->key, hasHi, hi, nextBlack, expectedBlack, vr);
}

ValidationResult RedBlackTree::validate() const {
    ValidationResult vr;
    vr.structure = "Red-Black Tree";
    vr.nodeCount = size_;
    vr.height = height();
    if (root_ != nil_ && root_->color != BLACK) {
        vr.valid = false;
        vr.errors.push_back("Root property violated: root is not BLACK.");
        return vr;
    }
    int expectedBlack = -1;
    bool ok = validateRec(root_, false, 0, false, 0, 0, expectedBlack, vr);
    vr.blackHeight = (expectedBlack < 0) ? 0 : expectedBlack;
    if (ok) {
        vr.checks.push_back("BST ordering property holds.");
        vr.checks.push_back("Root node is BLACK (or tree is empty).");
        vr.checks.push_back("No RED node has a RED child.");
        vr.checks.push_back("Equal black-height (" + std::to_string(vr.blackHeight) + ") on all root-to-NIL paths.");
        vr.checks.push_back("All parent-child pointers are consistent.");
    }
    return vr;
}

JsonValue RedBlackTree::nodeToJson(Node* n) const {
    if (n == nil_) return JsonValue(nullptr);
    JsonValue o = JsonValue::object();
    o.set("key", n->key);
    o.set("name", n->data.name);
    o.set("department", n->data.department);
    o.set("color", n->color == RED ? "RED" : "BLACK");
    o.set("left", nodeToJson(n->left));
    o.set("right", nodeToJson(n->right));
    return o;
}

JsonValue RedBlackTree::statsJson() const {
    ValidationResult vr = validate();
    JsonValue o = JsonValue::object();
    o.set("size", size_);
    o.set("height", height());
    o.set("blackHeight", vr.blackHeight);
    o.set("rotations", static_cast<double>(totalRotations_));
    o.set("recolorings", static_cast<double>(totalRecolorings_));
    o.set("comparisons", static_cast<double>(totalComparisons_));
    o.set("valid", vr.valid);
    return o;
}

JsonValue RedBlackTree::toJson() const {
    JsonValue o = statsJson();
    o.set("type", "redblack");
    o.set("validation", validate().toJson());
    o.set("root", nodeToJson(root_));
    return o;
}

} // namespace ads
