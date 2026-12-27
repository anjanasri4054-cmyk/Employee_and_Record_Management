#include "../include/Queue.h"

namespace ads {

OperationQueue::~OperationQueue() {
    clear();
}

void OperationQueue::clear() {
    Node* cur = front_;
    while (cur) {
        Node* nxt = cur->next;
        delete cur;
        cur = nxt;
    }
    front_ = nullptr;
    rear_ = nullptr;
    size_ = 0;
}

void OperationQueue::enqueue(const BatchOperation& op) {
    Node* node = new Node(op);
    if (!rear_) {
        front_ = rear_ = node;
    } else {
        rear_->next = node;
        rear_ = node;
    }
    ++size_;
}

bool OperationQueue::dequeue(BatchOperation& outOp) {
    if (!front_) return false;
    Node* tmp = front_;
    outOp = tmp->op;
    front_ = front_->next;
    if (!front_) rear_ = nullptr;
    delete tmp;
    --size_;
    return true;
}

bool OperationQueue::peekFront(BatchOperation& outOp) const {
    if (!front_) return false;
    outOp = front_->op;
    return true;
}

bool OperationQueue::peekRear(BatchOperation& outOp) const {
    if (!rear_) return false;
    outOp = rear_->op;
    return true;
}

std::vector<BatchOperation> OperationQueue::listAll() const {
    std::vector<BatchOperation> out;
    out.reserve(size_);
    for (Node* cur = front_; cur; cur = cur->next) {
        out.push_back(cur->op);
    }
    return out;
}

JsonValue OperationQueue::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("size", size_);
    obj.set("isEmpty", isEmpty());
    if (front_) obj.set("front", front_->op.toJson());
    else obj.set("front", JsonValue(nullptr));
    if (rear_) obj.set("rear", rear_->op.toJson());
    else obj.set("rear", JsonValue(nullptr));

    JsonValue items = JsonValue::array();
    for (Node* cur = front_; cur; cur = cur->next) {
        items.push(cur->op.toJson());
    }
    obj.set("items", items);
    return obj;
}

} // namespace ads
