#ifndef ADS_LINKED_LIST_H
#define ADS_LINKED_LIST_H

#include <string>
#include <vector>
#include "Json.h"

namespace ads {

// Module 2: Custom singly linked list storing employee update history records.
struct HistoryRecord {
    std::string timestamp;
    std::string operation; // INSERT, UPDATE, DELETE, BATCH, RESET
    int employeeId = 0;
    std::string summary;
    std::string previousState;
    std::string newState;

    JsonValue toJson() const {
        JsonValue o = JsonValue::object();
        o.set("timestamp", timestamp);
        o.set("operation", operation);
        o.set("employeeId", employeeId);
        o.set("summary", summary);
        o.set("previousState", previousState);
        o.set("newState", newState);
        return o;
    }
};

class HistoryLinkedList {
private:
    struct Node {
        HistoryRecord data;
        Node* next;
        explicit Node(const HistoryRecord& r, Node* n = nullptr) : data(r), next(n) {}
    };

    Node* head_ = nullptr;
    size_t size_ = 0;
    size_t maxEntries_ = 120;

    void trimTail();

public:
    HistoryLinkedList() = default;
    ~HistoryLinkedList();
    HistoryLinkedList(const HistoryLinkedList&) = delete;
    HistoryLinkedList& operator=(const HistoryLinkedList&) = delete;

    void addRecord(const HistoryRecord& rec);
    void clear();
    size_t size() const { return size_; }
    std::vector<HistoryRecord> traverse() const;
    std::vector<HistoryRecord> findByEmployeeId(int id) const;
    JsonValue toJson() const;
};

} // namespace ads

#endif // ADS_LINKED_LIST_H
