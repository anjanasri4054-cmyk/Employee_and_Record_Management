#ifndef ADS_QUEUE_H
#define ADS_QUEUE_H

#include <string>
#include <vector>
#include "Employee.h"
#include "Json.h"

namespace ads {

// Module 5: Custom FIFO linked-list Queue for pending batch employee operations.
struct BatchOperation {
    int opId = 0;
    std::string type; // "INSERT", "UPDATE", "DELETE"
    int targetId = 0;
    Employee payload;

    JsonValue toJson() const {
        JsonValue o = JsonValue::object();
        o.set("opId", opId);
        o.set("type", type);
        o.set("targetId", targetId);
        if (type != "DELETE") o.set("employee", payload.toJson());
        return o;
    }
};

class OperationQueue {
private:
    struct Node {
        BatchOperation op;
        Node* next;
        explicit Node(const BatchOperation& o) : op(o), next(nullptr) {}
    };

    Node* front_ = nullptr;
    Node* rear_ = nullptr;
    size_t size_ = 0;

public:
    OperationQueue() = default;
    ~OperationQueue();
    OperationQueue(const OperationQueue&) = delete;
    OperationQueue& operator=(const OperationQueue&) = delete;

    void enqueue(const BatchOperation& op);
    bool dequeue(BatchOperation& outOp);
    bool peekFront(BatchOperation& outOp) const;
    bool peekRear(BatchOperation& outOp) const;
    void clear();
    bool isEmpty() const { return front_ == nullptr; }
    size_t size() const { return size_; }
    std::vector<BatchOperation> listAll() const;
    JsonValue toJson() const;
};

} // namespace ads

#endif // ADS_QUEUE_H
