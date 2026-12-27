#ifndef ADS_EMPLOYEE_MANAGER_H
#define ADS_EMPLOYEE_MANAGER_H

#include <mutex>
#include <string>
#include <vector>
#include "AVLTree.h"
#include "BST.h"
#include "Employee.h"
#include "HashTable.h"
#include "LinkedList.h"
#include "Queue.h"
#include "RedBlackTree.h"

namespace ads {

// Coordinates all manual data structures consistently across CRUD, range queries,
// department reports, FIFO batch queue processing, benchmarking, and validation tests.
class EmployeeManager {
private:
    AVLTree avl_;
    RedBlackTree rbt_;
    BST bst_;
    HashTable hash_;
    HistoryLinkedList history_;
    OperationQueue queue_;
    int nextBatchOpId_ = 1;

    // Cumulative operation timing stats (measured with std::chrono)
    double lastAvlInsertUs_ = 0.0;
    double lastRbtInsertUs_ = 0.0;
    double lastAvlSearchUs_ = 0.0;
    double lastRbtSearchUs_ = 0.0;
    double lastHashSearchUs_ = 0.0;
    double lastAvlDeleteUs_ = 0.0;
    double lastRbtDeleteUs_ = 0.0;

    static std::string nowString();
    static std::string describeEmployee(const Employee& e);
    void logHistory(const std::string& op, int id, const std::string& summary,
                    const std::string& prev = "", const std::string& next = "");

public:
    std::mutex mtx;

    EmployeeManager();

    void loadSampleDataset(bool clearFirst = true);
    void resetAll();

    // Core consistent employee operations
    JsonValue addEmployee(const Employee& e, bool recordSnapshots = true);
    JsonValue searchEmployee(int id);
    JsonValue updateEmployee(int existingId, const Employee& updated, bool recordSnapshots = true);
    JsonValue deleteEmployee(int id, bool recordSnapshots = true);

    // Queries & reports
    JsonValue getEmployees(const std::string& order = "asc", const std::string& department = "") const;
    JsonValue rangeQuery(int minId, int maxId) const;
    JsonValue getDepartmentReport() const;
    JsonValue getMetrics() const;
    JsonValue getValidation() const;

    // Tree & Hash state accessors
    JsonValue getAvlState() const { return avl_.toJson(); }
    JsonValue getRbtState() const { return rbt_.toJson(); }
    JsonValue getBstState() const { return bst_.toJson(); }
    JsonValue getHashState() const { return hash_.toJson(); }
    JsonValue getHistoryState() const { return history_.toJson(); }
    JsonValue getQueueState() const { return queue_.toJson(); }

    // Rotation / balancing preset demos (repeatable & deterministic)
    JsonValue runAvlPreset(const std::string& presetName);
    JsonValue runRbtPreset(const std::string& presetName);

    // FIFO Batch Queue operations
    JsonValue enqueueBatchOp(const std::string& type, int targetId, const Employee& emp);
    JsonValue clearBatchQueue();
    JsonValue processBatchQueue();

    // Standalone performance benchmarking (does not corrupt live employee index)
    JsonValue runBenchmark(int count, const std::string& pattern) const;

    // Comprehensive automated test suite verifying correctness & edge cases
    JsonValue runTestSuite() const;
};

} // namespace ads

#endif // ADS_EMPLOYEE_MANAGER_H
