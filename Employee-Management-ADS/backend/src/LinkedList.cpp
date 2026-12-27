#include "../include/LinkedList.h"

namespace ads {

HistoryLinkedList::~HistoryLinkedList() {
    clear();
}

void HistoryLinkedList::clear() {
    Node* cur = head_;
    while (cur) {
        Node* nxt = cur->next;
        delete cur;
        cur = nxt;
    }
    head_ = nullptr;
    size_ = 0;
}

void HistoryLinkedList::trimTail() {
    if (!head_) return;
    Node* cur = head_;
    size_t count = 1;
    while (cur->next && count < maxEntries_) {
        cur = cur->next;
        ++count;
    }
    Node* toDelete = cur->next;
    cur->next = nullptr;
    while (toDelete) {
        Node* nxt = toDelete->next;
        delete toDelete;
        toDelete = nxt;
        --size_;
    }
}

void HistoryLinkedList::addRecord(const HistoryRecord& rec) {
    // Insert at head so newest update appears first in O(1)
    head_ = new Node(rec, head_);
    ++size_;
    if (size_ > maxEntries_) {
        trimTail();
    }
}

std::vector<HistoryRecord> HistoryLinkedList::traverse() const {
    std::vector<HistoryRecord> out;
    out.reserve(size_);
    for (Node* cur = head_; cur; cur = cur->next) {
        out.push_back(cur->data);
    }
    return out;
}

std::vector<HistoryRecord> HistoryLinkedList::findByEmployeeId(int id) const {
    std::vector<HistoryRecord> out;
    for (Node* cur = head_; cur; cur = cur->next) {
        if (cur->data.employeeId == id) out.push_back(cur->data);
    }
    return out;
}

JsonValue HistoryLinkedList::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("size", size_);
    JsonValue arr = JsonValue::array();
    for (Node* cur = head_; cur; cur = cur->next) {
        arr.push(cur->data.toJson());
    }
    obj.set("records", arr);
    return obj;
}

} // namespace ads
