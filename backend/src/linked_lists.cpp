#include "../include/linked_lists.hpp"

// ==================== SinglyLinkedList ====================
SinglyLinkedList::SinglyLinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}

SinglyLinkedList::~SinglyLinkedList() { clear(); }

void SinglyLinkedList::clear() {
    Node* cur = head_;
    while (cur) {
        Node* nxt = cur->next;
        delete cur;
        cur = nxt;
    }
    head_ = tail_ = nullptr;
    size_ = 0;
}

bool SinglyLinkedList::insert(const Employee& emp, const std::string& where, int position, SimTrace* trace) {
    Node* node = new Node(emp);
    if (!head_) {
        head_ = tail_ = node;
        ++size_;
        if (trace) trace->add("INSERT", "List was empty. Set head = tail = Employee #" + std::to_string(emp.id), emp.id);
        return true;
    }

    if (where == "head" || (position <= 0 && where == "position")) {
        node->next = head_;
        head_ = node;
        ++size_;
        if (trace) trace->add("INSERT_HEAD", "Inserted Employee #" + std::to_string(emp.id) + " at head (O(1)).", emp.id);
        return true;
    }

    if (where == "tail" || (where == "position" && position >= size_)) {
        tail_->next = node;
        tail_ = node;
        ++size_;
        if (trace) trace->add("INSERT_TAIL", "Inserted Employee #" + std::to_string(emp.id) + " at tail (O(1) with tail pointer).", emp.id);
        return true;
    }

    Node* cur = head_;
    for (int i = 0; i < position - 1 && cur->next; ++i) {
        if (trace) trace->add("TRAVERSE", "Skipping Employee #" + std::to_string(cur->data.id), cur->data.id);
        cur = cur->next;
    }
    node->next = cur->next;
    cur->next = node;
    if (node->next == nullptr) tail_ = node;
    ++size_;
    if (trace) trace->add("INSERT_POS", "Inserted Employee #" + std::to_string(emp.id) + " at index " + std::to_string(position), emp.id);
    return true;
}

bool SinglyLinkedList::removeById(int id, SimTrace* trace) {
    if (!head_) {
        if (trace) trace->add("EMPTY", "Singly linked list is empty.");
        return false;
    }
    if (head_->data.id == id) {
        Node* tmp = head_;
        head_ = head_->next;
        if (!head_) tail_ = nullptr;
        delete tmp;
        --size_;
        if (trace) trace->add("DELETE_HEAD", "Deleted head node Employee #" + std::to_string(id), id);
        return true;
    }
    Node* prev = head_;
    Node* cur = head_->next;
    while (cur) {
        if (cur->data.id == id) {
            prev->next = cur->next;
            if (cur == tail_) tail_ = prev;
            delete cur;
            --size_;
            if (trace) trace->add("DELETE", "Unlinked and freed Employee #" + std::to_string(id), id);
            return true;
        }
        if (trace) trace->add("TRAVERSE", "Checked #" + std::to_string(cur->data.id) + " != #" + std::to_string(id), cur->data.id);
        prev = cur;
        cur = cur->next;
    }
    if (trace) trace->add("NOT_FOUND", "Employee #" + std::to_string(id) + " not found.");
    return false;
}

const Employee* SinglyLinkedList::search(int id, SimTrace* trace) const {
    Node* cur = head_;
    int idx = 0;
    while (cur) {
        if (cur->data.id == id) {
            if (trace) trace->add("FOUND", "Found Employee #" + std::to_string(id) + " at index " + std::to_string(idx), id);
            return &cur->data;
        }
        if (trace) trace->add("VISIT", "Index " + std::to_string(idx) + ": #" + std::to_string(cur->data.id) + " != #" + std::to_string(id), cur->data.id);
        cur = cur->next;
        ++idx;
    }
    if (trace) trace->add("NOT_FOUND", "Employee #" + std::to_string(id) + " not found in list.");
    return nullptr;
}

bool SinglyLinkedList::updateById(int id, const Employee& updated, SimTrace* trace) {
    Node* cur = head_;
    while (cur) {
        if (cur->data.id == id) {
            cur->data = updated;
            if (trace) trace->add("UPDATE", "Updated Employee #" + std::to_string(id) + " in place.", id);
            return true;
        }
        cur = cur->next;
    }
    if (trace) trace->add("NOT_FOUND", "Employee #" + std::to_string(id) + " not found for update.");
    return false;
}

void SinglyLinkedList::reverse(SimTrace* trace) {
    if (!head_ || !head_->next) {
        if (trace) trace->add("DONE", "List has fewer than 2 nodes; already reversed.");
        return;
    }
    Node* prev = nullptr;
    Node* cur = head_;
    tail_ = head_;
    while (cur) {
        Node* nxt = cur->next;
        cur->next = prev;
        if (trace) trace->add("RELINK", "Reversed pointer of Employee #" + std::to_string(cur->data.id), cur->data.id);
        prev = cur;
        cur = nxt;
    }
    head_ = prev;
    if (trace) trace->add("DONE", "New head is Employee #" + std::to_string(head_->data.id), head_->data.id);
}

JsonValue SinglyLinkedList::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "singly");
    obj.set("size", size_);
    JsonValue nodes = JsonValue::array();
    Node* cur = head_;
    while (cur) {
        JsonValue n = JsonValue::object();
        n.set("id", cur->data.id);
        n.set("name", cur->data.name);
        n.set("department", cur->data.department);
        n.set("salary", cur->data.salary);
        nodes.push(n);
        cur = cur->next;
    }
    obj.set("nodes", nodes);
    return obj;
}

// ==================== DoublyLinkedList ====================
DoublyLinkedList::DoublyLinkedList() : head_(nullptr), tail_(nullptr), size_(0) {}

DoublyLinkedList::~DoublyLinkedList() { clear(); }

void DoublyLinkedList::clear() {
    Node* cur = head_;
    while (cur) {
        Node* nxt = cur->next;
        delete cur;
        cur = nxt;
    }
    head_ = tail_ = nullptr;
    size_ = 0;
}

bool DoublyLinkedList::insert(const Employee& emp, const std::string& where, int position, SimTrace* trace) {
    Node* node = new Node(emp);
    if (!head_) {
        head_ = tail_ = node;
        ++size_;
        if (trace) trace->add("INSERT", "List was empty. Set head = tail = Employee #" + std::to_string(emp.id), emp.id);
        return true;
    }
    if (where == "head" || (where == "position" && position <= 0)) {
        node->next = head_;
        head_->prev = node;
        head_ = node;
        ++size_;
        if (trace) trace->add("INSERT_HEAD", "Inserted Employee #" + std::to_string(emp.id) + " at head with prev/next links.", emp.id);
        return true;
    }
    if (where == "tail" || (where == "position" && position >= size_)) {
        tail_->next = node;
        node->prev = tail_;
        tail_ = node;
        ++size_;
        if (trace) trace->add("INSERT_TAIL", "Inserted Employee #" + std::to_string(emp.id) + " at tail with prev/next links.", emp.id);
        return true;
    }
    Node* cur = head_;
    for (int i = 0; i < position - 1 && cur->next; ++i) cur = cur->next;
    node->next = cur->next;
    node->prev = cur;
    if (cur->next) cur->next->prev = node;
    else tail_ = node;
    cur->next = node;
    ++size_;
    if (trace) trace->add("INSERT_POS", "Inserted Employee #" + std::to_string(emp.id) + " at index " + std::to_string(position), emp.id);
    return true;
}

bool DoublyLinkedList::removeById(int id, SimTrace* trace) {
    Node* cur = head_;
    while (cur) {
        if (cur->data.id == id) {
            if (cur->prev) cur->prev->next = cur->next;
            else head_ = cur->next;
            if (cur->next) cur->next->prev = cur->prev;
            else tail_ = cur->prev;
            delete cur;
            --size_;
            if (trace) trace->add("DELETE", "Updated both prev & next pointers and deleted Employee #" + std::to_string(id), id);
            return true;
        }
        cur = cur->next;
    }
    if (trace) trace->add("NOT_FOUND", "Employee #" + std::to_string(id) + " not found.");
    return false;
}

const Employee* DoublyLinkedList::search(int id, SimTrace* trace) const {
    Node* cur = head_;
    int idx = 0;
    while (cur) {
        if (cur->data.id == id) {
            if (trace) trace->add("FOUND", "Found Employee #" + std::to_string(id) + " at index " + std::to_string(idx), id);
            return &cur->data;
        }
        if (trace) trace->add("VISIT", "Index " + std::to_string(idx) + ": #" + std::to_string(cur->data.id), cur->data.id);
        cur = cur->next;
        ++idx;
    }
    if (trace) trace->add("NOT_FOUND", "Employee #" + std::to_string(id) + " not found.");
    return nullptr;
}

bool DoublyLinkedList::updateById(int id, const Employee& updated, SimTrace* trace) {
    Node* cur = head_;
    while (cur) {
        if (cur->data.id == id) {
            cur->data = updated;
            if (trace) trace->add("UPDATE", "Updated Employee #" + std::to_string(id), id);
            return true;
        }
        cur = cur->next;
    }
    return false;
}

void DoublyLinkedList::reverse(SimTrace* trace) {
    Node* cur = head_;
    Node* tmp = nullptr;
    tail_ = head_;
    while (cur) {
        tmp = cur->prev;
        cur->prev = cur->next;
        cur->next = tmp;
        if (trace) trace->add("SWAP_LINKS", "Swapped prev/next for Employee #" + std::to_string(cur->data.id), cur->data.id);
        cur = cur->prev;
    }
    if (tmp) head_ = tmp->prev;
}

JsonValue DoublyLinkedList::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "doubly");
    obj.set("size", size_);
    JsonValue nodes = JsonValue::array();
    Node* cur = head_;
    while (cur) {
        JsonValue n = JsonValue::object();
        n.set("id", cur->data.id);
        n.set("name", cur->data.name);
        n.set("department", cur->data.department);
        n.set("salary", cur->data.salary);
        nodes.push(n);
        cur = cur->next;
    }
    obj.set("nodes", nodes);
    return obj;
}

// ==================== CircularLinkedList ====================
CircularLinkedList::CircularLinkedList() : tail_(nullptr), size_(0) {}

CircularLinkedList::~CircularLinkedList() { clear(); }

void CircularLinkedList::clear() {
    if (!tail_) return;
    Node* head = tail_->next;
    tail_->next = nullptr;
    Node* cur = head;
    while (cur) {
        Node* nxt = cur->next;
        delete cur;
        cur = nxt;
    }
    tail_ = nullptr;
    size_ = 0;
}

bool CircularLinkedList::insert(const Employee& emp, const std::string& where, int position, SimTrace* trace) {
    Node* node = new Node(emp);
    if (!tail_) {
        tail_ = node;
        node->next = node;
        ++size_;
        if (trace) trace->add("INSERT", "Inserted Employee #" + std::to_string(emp.id) + " pointing to itself.", emp.id);
        return true;
    }
    if (where == "head" || (where == "position" && position <= 0)) {
        node->next = tail_->next;
        tail_->next = node;
        ++size_;
        if (trace) trace->add("INSERT_HEAD", "Inserted Employee #" + std::to_string(emp.id) + " after tail (new head).", emp.id);
        return true;
    }
    if (where == "tail" || (where == "position" && position >= size_)) {
        node->next = tail_->next;
        tail_->next = node;
        tail_ = node;
        ++size_;
        if (trace) trace->add("INSERT_TAIL", "Inserted Employee #" + std::to_string(emp.id) + " at tail; tail->next wraps to head.", emp.id);
        return true;
    }
    Node* cur = tail_->next;
    for (int i = 0; i < position - 1 && cur != tail_; ++i) cur = cur->next;
    node->next = cur->next;
    cur->next = node;
    if (cur == tail_) tail_ = node;
    ++size_;
    if (trace) trace->add("INSERT_POS", "Inserted Employee #" + std::to_string(emp.id) + " at index " + std::to_string(position), emp.id);
    return true;
}

bool CircularLinkedList::removeById(int id, SimTrace* trace) {
    if (!tail_) return false;
    Node* prev = tail_;
    Node* cur = tail_->next;
    for (int i = 0; i < size_; ++i) {
        if (cur->data.id == id) {
            if (size_ == 1) {
                delete cur;
                tail_ = nullptr;
            } else {
                prev->next = cur->next;
                if (cur == tail_) tail_ = prev;
                delete cur;
            }
            --size_;
            if (trace) trace->add("DELETE", "Deleted Employee #" + std::to_string(id) + " while maintaining circular link.", id);
            return true;
        }
        prev = cur;
        cur = cur->next;
    }
    if (trace) trace->add("NOT_FOUND", "Employee #" + std::to_string(id) + " not found.");
    return false;
}

const Employee* CircularLinkedList::search(int id, SimTrace* trace) const {
    if (!tail_) return nullptr;
    Node* cur = tail_->next;
    for (int i = 0; i < size_; ++i) {
        if (cur->data.id == id) {
            if (trace) trace->add("FOUND", "Found Employee #" + std::to_string(id) + " at ring index " + std::to_string(i), id);
            return &cur->data;
        }
        if (trace) trace->add("VISIT", "Ring index " + std::to_string(i) + ": #" + std::to_string(cur->data.id), cur->data.id);
        cur = cur->next;
    }
    if (trace) trace->add("NOT_FOUND", "Completed full cycle; Employee #" + std::to_string(id) + " not found.");
    return nullptr;
}

bool CircularLinkedList::updateById(int id, const Employee& updated, SimTrace* trace) {
    if (!tail_) return false;
    Node* cur = tail_->next;
    for (int i = 0; i < size_; ++i) {
        if (cur->data.id == id) {
            cur->data = updated;
            if (trace) trace->add("UPDATE", "Updated Employee #" + std::to_string(id), id);
            return true;
        }
        cur = cur->next;
    }
    return false;
}

JsonValue CircularLinkedList::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "circular");
    obj.set("size", size_);
    obj.set("circular", size_ > 0);
    JsonValue nodes = JsonValue::array();
    if (tail_) {
        Node* cur = tail_->next;
        for (int i = 0; i < size_; ++i) {
            JsonValue n = JsonValue::object();
            n.set("id", cur->data.id);
            n.set("name", cur->data.name);
            n.set("department", cur->data.department);
            n.set("salary", cur->data.salary);
            nodes.push(n);
            cur = cur->next;
        }
    }
    obj.set("nodes", nodes);
    return obj;
}
