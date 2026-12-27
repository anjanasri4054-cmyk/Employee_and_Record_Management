#include "../include/EmployeeManager.h"
#include <algorithm>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <random>
#include <sstream>

namespace ads {

EmployeeManager::EmployeeManager() : hash_(17) {
    loadSampleDataset(true);
}

std::string EmployeeManager::nowString() {
    std::time_t now = std::time(nullptr);
    std::tm buf{};
#ifdef _WIN32
    localtime_s(&buf, &now);
#else
    localtime_r(&now, &buf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&buf, "%Y-%m-%d %H:%M:%S");
    return oss.str();
}

std::string EmployeeManager::describeEmployee(const Employee& e) {
    std::ostringstream oss;
    oss << "#" << e.id << " " << e.name << " (" << e.department << ", " << e.designation
        << ", $" << std::fixed << std::setprecision(0) << e.salary
        << ", age " << e.age << ", " << e.experience << "y)";
    return oss.str();
}

void EmployeeManager::logHistory(const std::string& op, int id, const std::string& summary,
                                 const std::string& prev, const std::string& next) {
    HistoryRecord r;
    r.timestamp = nowString();
    r.operation = op;
    r.employeeId = id;
    r.summary = summary;
    r.previousState = prev;
    r.newState = next;
    history_.addRecord(r);
}

void EmployeeManager::resetAll() {
    avl_.clear();
    rbt_.clear();
    bst_.clear();
    hash_.clear();
    avl_.resetStats();
    rbt_.resetStats();
    queue_.clear();
    history_.clear();
    nextBatchOpId_ = 1;
    lastAvlInsertUs_ = lastRbtInsertUs_ = 0.0;
    lastAvlSearchUs_ = lastRbtSearchUs_ = lastHashSearchUs_ = 0.0;
    lastAvlDeleteUs_ = lastRbtDeleteUs_ = 0.0;
}

void EmployeeManager::loadSampleDataset(bool clearFirst) {
    if (clearFirst) resetAll();

    std::vector<Employee> samples = {
        {108, "Aarav Sharma",   "Engineering",  "Principal Engineer",     168000, 38, 13.0},
        {104, "Ananya Iyer",    "Product",      "Senior Product Manager", 142000, 34, 9.5},
        {115, "Kabir Mehta",    "Design",       "Staff UX Designer",      126000, 32, 7.5},
        {102, "Diya Patel",     "Engineering",  "Backend Engineer",       118000, 29, 5.5},
        {106, "Vikram Rao",     "Engineering",  "DevOps Architect",       149000, 36, 11.0},
        {112, "Meera Nair",     "Finance",      "Financial Controller",   136000, 39, 14.0},
        {120, "Rohan Verma",    "Data Science", "Lead ML Engineer",       158000, 33, 8.5},
        {101, "Sneha Kapoor",   "Marketing",    "Growth Lead",            105000, 28, 5.0},
        {110, "Arjun Reddy",    "Data Science", "Senior Data Analyst",    114000, 30, 6.0},
        {118, "Priya Menon",    "HR",           "HR Manager",             102000, 35, 10.0},
        {125, "Siddharth Joshi","Engineering",  "Frontend Engineer",      109000, 27, 4.0},
        {132, "Neha Kulkarni",  "Product",      "Associate PM",            94000, 25, 2.5}
    };

    for (const auto& e : samples) {
        avl_.insert(e);
        rbt_.insert(e);
        bst_.insert(e);
        hash_.insert(e);
    }

    logHistory("RESET", 0, "Loaded 12 deterministic sample employee records across AVL, Red-Black, BST, and Hash Table.");
}

JsonValue EmployeeManager::addEmployee(const Employee& e, bool recordSnapshots) {
    JsonValue res = JsonValue::object();
    std::string err;
    if (!e.validate(err)) {
        res.set("success", false);
        res.set("error", err);
        return res;
    }

    if (hash_.search(e.id) != nullptr) {
        res.set("success", false);
        res.set("error", "Duplicate Employee ID #" + std::to_string(e.id) + " is not allowed.");
        return res;
    }

    JsonValue avlBefore = recordSnapshots ? avl_.toJson() : JsonValue(nullptr);
    JsonValue rbtBefore = recordSnapshots ? rbt_.toJson() : JsonValue(nullptr);
    OperationMetrics avlM, rbtM, bstM, hashM;
    avl_.insert(e, &avlM, recordSnapshots);
    rbt_.insert(e, &rbtM, recordSnapshots);
    bst_.insert(e, &bstM);
    hash_.insert(e, &hashM);

    lastAvlInsertUs_ = avlM.elapsedMicros;
    lastRbtInsertUs_ = rbtM.elapsedMicros;

    logHistory("INSERT", e.id, "Added " + describeEmployee(e), "", describeEmployee(e));

    res.set("success", true);
    res.set("employee", e.toJson());
    res.set("avlBefore", avlBefore);
    res.set("rbtBefore", rbtBefore);
    res.set("avlMetrics", avlM.toJson());
    res.set("rbtMetrics", rbtM.toJson());
    res.set("bstMetrics", bstM.toJson());
    res.set("hashMetrics", hashM.toJson());
    res.set("avl", avl_.toJson());
    res.set("redblack", rbt_.toJson());
    res.set("hash", hash_.toJson());
    return res;
}

JsonValue EmployeeManager::searchEmployee(int id) {
    JsonValue res = JsonValue::object();
    if (id <= 0) {
        res.set("success", false);
        res.set("error", "Employee ID must be a positive integer.");
        return res;
    }

    JsonValue avlBefore = avl_.toJson();
    JsonValue rbtBefore = rbt_.toJson();
    OperationMetrics avlM, rbtM, bstM, hashM;
    const Employee* foundAvl = avl_.search(id, &avlM);
    const Employee* foundRbt = rbt_.search(id, &rbtM);
    bst_.search(id, &bstM);
    hash_.search(id, &hashM);

    lastAvlSearchUs_ = avlM.elapsedMicros;
    lastRbtSearchUs_ = rbtM.elapsedMicros;
    lastHashSearchUs_ = hashM.elapsedMicros;

    res.set("success", true);
    res.set("found", foundAvl != nullptr && foundRbt != nullptr);
    if (foundAvl) res.set("employee", foundAvl->toJson());
    else res.set("employee", JsonValue(nullptr));
    res.set("avlBefore", avlBefore);
    res.set("rbtBefore", rbtBefore);
    res.set("avlMetrics", avlM.toJson());
    res.set("rbtMetrics", rbtM.toJson());
    res.set("bstMetrics", bstM.toJson());
    res.set("hashMetrics", hashM.toJson());
    return res;
}

JsonValue EmployeeManager::updateEmployee(int existingId, const Employee& updated, bool recordSnapshots) {
    JsonValue res = JsonValue::object();
    std::string err;
    if (!updated.validate(err)) {
        res.set("success", false);
        res.set("error", err);
        return res;
    }

    const Employee* prevPtr = avl_.search(existingId);
    if (!prevPtr) {
        res.set("success", false);
        res.set("error", "Employee #" + std::to_string(existingId) + " does not exist.");
        return res;
    }
    Employee prev = *prevPtr;

    JsonValue avlBefore = recordSnapshots ? avl_.toJson() : JsonValue(nullptr);
    JsonValue rbtBefore = recordSnapshots ? rbt_.toJson() : JsonValue(nullptr);
    OperationMetrics avlM, rbtM, bstM, hashM;
    if (updated.id != existingId) {
        // Key changed: ensure new key is unused, then delete old & reinsert new across ALL indexes
        if (hash_.search(updated.id) != nullptr) {
            res.set("success", false);
            res.set("error", "Cannot rename ID to #" + std::to_string(updated.id) + ": that ID already exists.");
            return res;
        }
        avl_.remove(existingId, &avlM, recordSnapshots);
        avl_.insert(updated, &avlM, recordSnapshots);
        rbt_.remove(existingId, &rbtM, recordSnapshots);
        rbt_.insert(updated, &rbtM, recordSnapshots);
        bst_.remove(existingId, &bstM);
        bst_.insert(updated, &bstM);
        hash_.remove(existingId, &hashM);
        hash_.insert(updated, &hashM);
        logHistory("UPDATE", updated.id, "Changed ID #" + std::to_string(existingId) + " -> #" + std::to_string(updated.id),
                   describeEmployee(prev), describeEmployee(updated));
    } else {
        avl_.update(updated, &avlM);
        rbt_.update(updated, &rbtM);
        bst_.update(updated, &bstM);
        hash_.update(updated, &hashM);
        logHistory("UPDATE", updated.id, "Updated " + updated.name,
                   describeEmployee(prev), describeEmployee(updated));
    }

    res.set("success", true);
    res.set("employee", updated.toJson());
    res.set("avlBefore", avlBefore);
    res.set("rbtBefore", rbtBefore);
    res.set("avlMetrics", avlM.toJson());
    res.set("rbtMetrics", rbtM.toJson());
    res.set("hashMetrics", hashM.toJson());
    res.set("avl", avl_.toJson());
    res.set("redblack", rbt_.toJson());
    res.set("hash", hash_.toJson());
    return res;
}

JsonValue EmployeeManager::deleteEmployee(int id, bool recordSnapshots) {
    JsonValue res = JsonValue::object();
    const Employee* existing = avl_.search(id);
    if (!existing) {
        res.set("success", false);
        res.set("error", "Employee #" + std::to_string(id) + " does not exist.");
        return res;
    }
    std::string prevDesc = describeEmployee(*existing);

    JsonValue avlBefore = recordSnapshots ? avl_.toJson() : JsonValue(nullptr);
    JsonValue rbtBefore = recordSnapshots ? rbt_.toJson() : JsonValue(nullptr);
    OperationMetrics avlM, rbtM, bstM, hashM;
    avl_.remove(id, &avlM, recordSnapshots);
    rbt_.remove(id, &rbtM, recordSnapshots);
    bst_.remove(id, &bstM);
    hash_.remove(id, &hashM);

    lastAvlDeleteUs_ = avlM.elapsedMicros;
    lastRbtDeleteUs_ = rbtM.elapsedMicros;

    logHistory("DELETE", id, "Deleted " + prevDesc, prevDesc, "");

    res.set("success", true);
    res.set("deletedId", id);
    res.set("avlBefore", avlBefore);
    res.set("rbtBefore", rbtBefore);
    res.set("avlMetrics", avlM.toJson());
    res.set("rbtMetrics", rbtM.toJson());
    res.set("hashMetrics", hashM.toJson());
    res.set("avl", avl_.toJson());
    res.set("redblack", rbt_.toJson());
    res.set("hash", hash_.toJson());
    return res;
}

JsonValue EmployeeManager::getEmployees(const std::string& order, const std::string& department) const {
    std::vector<Employee> list = (order == "desc") ? avl_.getDescending() : avl_.getAscending();
    JsonValue arr = JsonValue::array();
    for (const auto& e : list) {
        if (!department.empty() && department != "All" && e.department != department) continue;
        arr.push(e.toJson());
    }
    return arr;
}

JsonValue EmployeeManager::rangeQuery(int minId, int maxId) const {
    JsonValue res = JsonValue::object();
    if (minId > maxId) {
        res.set("success", false);
        res.set("error", "Minimum ID cannot be greater than Maximum ID.");
        return res;
    }
    int avlCmp = 0, rbtCmp = 0;
    auto t0 = std::chrono::steady_clock::now();
    std::vector<Employee> rows = avl_.rangeQuery(minId, maxId, &avlCmp);
    auto t1 = std::chrono::steady_clock::now();
    rbt_.rangeQuery(minId, maxId, &rbtCmp);
    auto t2 = std::chrono::steady_clock::now();

    JsonValue arr = JsonValue::array();
    for (const auto& e : rows) arr.push(e.toJson());
    res.set("success", true);
    res.set("minId", minId);
    res.set("maxId", maxId);
    res.set("count", rows.size());
    res.set("avlComparisons", avlCmp);
    res.set("rbtComparisons", rbtCmp);
    res.set("avlMicros", std::chrono::duration<double, std::micro>(t1 - t0).count());
    res.set("rbtMicros", std::chrono::duration<double, std::micro>(t2 - t1).count());
    res.set("employees", arr);
    return res;
}

JsonValue EmployeeManager::getDepartmentReport() const {
    auto list = avl_.getAscending();
    struct Agg {
        std::string dept;
        int count = 0;
        double totalSalary = 0.0;
        double totalExp = 0.0;
        std::vector<Employee> members;
    };
    std::vector<Agg> groups;
    for (const auto& e : list) {
        int idx = -1;
        for (size_t i = 0; i < groups.size(); ++i) {
            if (groups[i].dept == e.department) { idx = static_cast<int>(i); break; }
        }
        if (idx < 0) { groups.push_back({e.department, 0, 0.0, 0.0, {}}); idx = static_cast<int>(groups.size()) - 1; }
        groups[idx].count++;
        groups[idx].totalSalary += e.salary;
        groups[idx].totalExp += e.experience;
        groups[idx].members.push_back(e);
    }

    JsonValue arr = JsonValue::array();
    for (const auto& g : groups) {
        JsonValue o = JsonValue::object();
        o.set("department", g.dept);
        o.set("count", g.count);
        o.set("totalSalary", g.totalSalary);
        o.set("averageSalary", g.count > 0 ? g.totalSalary / g.count : 0.0);
        o.set("averageExperience", g.count > 0 ? g.totalExp / g.count : 0.0);
        JsonValue ms = JsonValue::array();
        for (const auto& e : g.members) ms.push(e.toJson());
        o.set("employees", ms);
        arr.push(o);
    }
    return arr;
}

JsonValue EmployeeManager::getMetrics() const {
    JsonValue obj = JsonValue::object();
    auto list = avl_.getAscending();
    double totalSal = 0.0;
    for (const auto& e : list) totalSal += e.salary;

    obj.set("totalEmployees", list.size());
    obj.set("averageSalary", list.empty() ? 0.0 : totalSal / list.size());

    JsonValue avl = avl_.statsJson();
    avl.set("lastInsertMicros", lastAvlInsertUs_);
    avl.set("lastSearchMicros", lastAvlSearchUs_);
    avl.set("lastDeleteMicros", lastAvlDeleteUs_);
    obj.set("avl", avl);

    JsonValue rbt = rbt_.statsJson();
    rbt.set("lastInsertMicros", lastRbtInsertUs_);
    rbt.set("lastSearchMicros", lastRbtSearchUs_);
    rbt.set("lastDeleteMicros", lastRbtDeleteUs_);
    obj.set("redblack", rbt);

    JsonValue bst = JsonValue::object();
    bst.set("size", bst_.size());
    bst.set("height", bst_.height());
    bst.set("valid", bst_.validate().valid);
    obj.set("bst", bst);

    JsonValue ht = JsonValue::object();
    ht.set("size", hash_.size());
    ht.set("capacity", hash_.capacity());
    ht.set("collisions", hash_.bucketCollisions());
    ht.set("loadFactor", hash_.loadFactor());
    ht.set("maxChainLength", hash_.maxChainLength());
    ht.set("lastSearchMicros", lastHashSearchUs_);
    obj.set("hash", ht);

    obj.set("queueSize", queue_.size());
    obj.set("historySize", history_.size());
    return obj;
}

JsonValue EmployeeManager::getValidation() const {
    JsonValue obj = JsonValue::object();
    ValidationResult av = avl_.validate();
    ValidationResult rb = rbt_.validate();
    ValidationResult bs = bst_.validate();

    // Cross-structure consistency check against reference ascending sequences
    auto avlList = avl_.getAscending();
    auto rbtList = rbt_.getAscending();
    bool consistent = (avlList.size() == rbtList.size()) && (static_cast<int>(avlList.size()) == hash_.size());
    if (consistent) {
        for (size_t i = 0; i < avlList.size(); ++i) {
            if (avlList[i].id != rbtList[i].id || hash_.search(avlList[i].id) == nullptr) {
                consistent = false;
                break;
            }
        }
    }

    obj.set("avl", av.toJson());
    obj.set("redblack", rb.toJson());
    obj.set("bst", bs.toJson());
    obj.set("consistent", consistent);
    obj.set("allValid", av.valid && rb.valid && bs.valid && consistent);
    return obj;
}

JsonValue EmployeeManager::runAvlPreset(const std::string& presetName) {
    resetAll();
    std::vector<int> seq;
    std::string title, desc;

    if (presetName == "LL") {
        seq = {30, 20, 10};
        title = "LL Rotation Demo (30 -> 20 -> 10)";
        desc = "Inserting strictly descending keys creates a Left-Left imbalance (bf=+2 at 30). One Right Rotation restores balance.";
    } else if (presetName == "RR") {
        seq = {10, 20, 30};
        title = "RR Rotation Demo (10 -> 20 -> 30)";
        desc = "Inserting strictly ascending keys creates a Right-Right imbalance (bf=-2 at 10). One Left Rotation restores balance.";
    } else if (presetName == "LR") {
        seq = {30, 10, 20};
        title = "LR Rotation Demo (30 -> 10 -> 20)";
        desc = "Left child is right-heavy (bf=+2 at 30, bf=-1 at 10). Requires Left Rotate on 10, then Right Rotate on 30.";
    } else if (presetName == "RL") {
        seq = {10, 30, 20};
        title = "RL Rotation Demo (10 -> 30 -> 20)";
        desc = "Right child is left-heavy (bf=-2 at 10, bf=+1 at 30). Requires Right Rotate on 30, then Left Rotate on 10.";
    } else {
        loadSampleDataset(true);
        JsonValue r = JsonValue::object();
        r.set("success", true);
        r.set("title", "Sample Dataset Loaded");
        r.set("description", "Loaded 12 realistic employees.");
        r.set("avl", avl_.toJson());
        r.set("redblack", rbt_.toJson());
        r.set("hash", hash_.toJson());
        return r;
    }

    JsonValue avlBefore = avl_.toJson();
    JsonValue rbtBefore = rbt_.toJson();
    JsonValue events = JsonValue::array();
    int step = 1;
    for (int id : seq) {
        Employee e(id, "Demo " + std::to_string(id), "Engineering", "Analyst", 80000 + id * 500, 28, 4.0);
        OperationMetrics am, rm;
        avl_.insert(e, &am, true);
        rbt_.insert(e, &rm, true);
        bst_.insert(e);
        hash_.insert(e);
        for (const auto& ev : am.events) {
            JsonValue ej = ev.toJson();
            ej.set("step", step++);
            ej.set("insertedKey", id);
            events.push(ej);
        }
    }

    logHistory("RESET", 0, "Ran AVL preset: " + title);
    JsonValue res = JsonValue::object();
    res.set("success", true);
    res.set("preset", presetName);
    res.set("title", title);
    res.set("description", desc);
    res.set("avlBefore", avlBefore);
    res.set("rbtBefore", rbtBefore);
    res.set("events", events);
    res.set("avl", avl_.toJson());
    res.set("redblack", rbt_.toJson());
    res.set("hash", hash_.toJson());
    return res;
}

JsonValue EmployeeManager::runRbtPreset(const std::string& presetName) {
    resetAll();
    std::vector<int> seq;
    std::string title, desc;

    if (presetName == "RED_UNCLE") {
        seq = {20, 10, 30, 5};
        title = "Red-Black Case 1: Red Uncle Recoloring";
        desc = "Inserting 5 under RED 10 while uncle 30 is RED triggers pure recoloring without any rotation!";
    } else if (presetName == "LINE_ROTATE") {
        seq = {30, 20, 10};
        title = "Red-Black Case 3: Black Uncle Line Rotation";
        desc = "Inserting 10 forms a left-left red line. Recolor parent BLACK, grandparent RED, then Right Rotate.";
    } else if (presetName == "TRIANGLE_ROTATE") {
        seq = {30, 10, 20};
        title = "Red-Black Case 2+3: Triangle Rotation";
        desc = "Inserting 20 creates a left-right triangle. First Left Rotate around 10, then recolor and Right Rotate around 30.";
    } else if (presetName == "DELETE_FIXUP") {
        seq = {10, 5, 15, 1, 6};
        title = "Red-Black Deletion & Fixup Demo";
        desc = "Build a five-node Red-Black tree, then delete BLACK leaf #15 to show sibling recoloring, rotation, and preserved black-height.";
    } else {
        seq = {10, 20, 30, 15, 25, 5, 1, 35, 40};
        title = "Red-Black Multi-Case Stress Sequence";
        desc = "Demonstrates repeated recoloring, left/right rotations, and constant black-height across 9 insertions.";
    }

    JsonValue avlBefore = avl_.toJson();
    JsonValue rbtBefore = rbt_.toJson();
    JsonValue events = JsonValue::array();
    int step = 1;
    for (int id : seq) {
        Employee e(id, "RB Demo " + std::to_string(id), "Data Science", "Engineer", 90000 + id * 400, 30, 5.0);
        OperationMetrics am, rm;
        avl_.insert(e, &am, true);
        rbt_.insert(e, &rm, true);
        bst_.insert(e);
        hash_.insert(e);
        for (const auto& ev : rm.events) {
            JsonValue ej = ev.toJson();
            ej.set("step", step++);
            events.push(ej);
        }
    }

    if (presetName == "DELETE_FIXUP") {
        OperationMetrics rm;
        avl_.remove(15);
        bst_.remove(15);
        hash_.remove(15);
        rbt_.remove(15, &rm, true);
        for (const auto& ev : rm.events) {
            JsonValue ej = ev.toJson();
            ej.set("step", step++);
            events.push(ej);
        }
    }

    logHistory("RESET", 0, "Ran Red-Black preset: " + title);
    JsonValue res = JsonValue::object();
    res.set("success", true);
    res.set("preset", presetName);
    res.set("title", title);
    res.set("description", desc);
    res.set("avlBefore", avlBefore);
    res.set("rbtBefore", rbtBefore);
    res.set("events", events);
    res.set("avl", avl_.toJson());
    res.set("redblack", rbt_.toJson());
    res.set("hash", hash_.toJson());
    return res;
}

JsonValue EmployeeManager::enqueueBatchOp(const std::string& type, int targetId, const Employee& emp) {
    JsonValue res = JsonValue::object();
    std::string upper = type;
    for (char& c : upper) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    if (upper != "INSERT" && upper != "UPDATE" && upper != "DELETE") {
        res.set("success", false);
        res.set("error", "Operation type must be INSERT, UPDATE, or DELETE.");
        return res;
    }

    if (upper != "DELETE") {
        std::string err;
        if (!emp.validate(err)) {
            res.set("success", false);
            res.set("error", err);
            return res;
        }
    } else if (targetId <= 0) {
        res.set("success", false);
        res.set("error", "Delete target ID must be positive.");
        return res;
    }

    BatchOperation op;
    op.opId = nextBatchOpId_++;
    op.type = upper;
    op.targetId = (upper == "DELETE") ? targetId : (targetId > 0 ? targetId : emp.id);
    op.payload = emp;
    queue_.enqueue(op);

    res.set("success", true);
    res.set("enqueued", op.toJson());
    res.set("queue", queue_.toJson());
    return res;
}

JsonValue EmployeeManager::clearBatchQueue() {
    queue_.clear();
    JsonValue res = JsonValue::object();
    res.set("success", true);
    res.set("queue", queue_.toJson());
    return res;
}

JsonValue EmployeeManager::processBatchQueue() {
    JsonValue res = JsonValue::object();
    JsonValue results = JsonValue::array();
    int processed = 0, succeeded = 0, failed = 0;

    BatchOperation op;
    while (queue_.dequeue(op)) {
        ++processed;
        JsonValue outcome;
        if (op.type == "INSERT") outcome = addEmployee(op.payload, false);
        else if (op.type == "UPDATE") outcome = updateEmployee(op.targetId, op.payload, false);
        else outcome = deleteEmployee(op.targetId, false);

        bool ok = outcome.getBool("success", false);
        if (ok) ++succeeded;
        else ++failed;

        JsonValue row = JsonValue::object();
        row.set("opId", op.opId);
        row.set("type", op.type);
        row.set("targetId", op.targetId);
        row.set("success", ok);
        row.set("message", ok ? "Completed in FIFO order." : outcome.getString("error", "Failed"));
        results.push(row);
    }

    res.set("success", true);
    res.set("processed", processed);
    res.set("succeeded", succeeded);
    res.set("failed", failed);
    res.set("results", results);
    res.set("queue", queue_.toJson());
    res.set("metrics", getMetrics());
    return res;
}

JsonValue EmployeeManager::runBenchmark(int count, const std::string& pattern) const {
    if (count < 10) count = 10;
    if (count > 50000) count = 50000;

    std::vector<int> ids;
    ids.reserve(count);
    std::mt19937 rng(2026018);

    if (pattern == "sorted") {
        for (int i = 1; i <= count; ++i) ids.push_back(i);
    } else if (pattern == "reverse") {
        for (int i = count; i >= 1; --i) ids.push_back(i);
    } else if (pattern == "duplicates") {
        std::uniform_int_distribution<int> dist(1, std::max(10, count / 4));
        for (int i = 0; i < count; ++i) ids.push_back(dist(rng));
    } else {
        for (int i = 1; i <= count; ++i) ids.push_back(i);
        std::shuffle(ids.begin(), ids.end(), rng);
    }

    // Choose a prime-ish bucket count for fair hash table load factor <= 1
    int hashCap = std::max(101, count * 2 + 1);
    AVLTree avl;
    RedBlackTree rbt;
    HashTable ht(hashCap);
    // Avoid pathological stack overflow on 50,000 sorted keys in unbalanced BST baseline
    bool runBst = (count <= 5000 || (pattern != "sorted" && pattern != "reverse"));
    BST bst;

    std::vector<Employee> emps;
    emps.reserve(count);
    for (int id : ids) emps.emplace_back(id, "Bench", "Eng", "Dev", 70000, 30, 5.0);

    // INSERT benchmark
    auto t0 = std::chrono::steady_clock::now();
    for (const auto& e : emps) avl.insert(e);
    auto t1 = std::chrono::steady_clock::now();
    for (const auto& e : emps) rbt.insert(e);
    auto t2 = std::chrono::steady_clock::now();
    for (const auto& e : emps) ht.insert(e);
    auto t3 = std::chrono::steady_clock::now();
    double bstInsertMs = -1.0;
    if (runBst) {
        auto tb0 = std::chrono::steady_clock::now();
        for (const auto& e : emps) bst.insert(e);
        auto tb1 = std::chrono::steady_clock::now();
        bstInsertMs = std::chrono::duration<double, std::milli>(tb1 - tb0).count();
    }

    double avlInsertMs = std::chrono::duration<double, std::milli>(t1 - t0).count();
    double rbtInsertMs = std::chrono::duration<double, std::milli>(t2 - t1).count();
    double hashInsertMs = std::chrono::duration<double, std::milli>(t3 - t2).count();
    int avlInsertHeight = avl.height();
    int rbtInsertHeight = rbt.height();
    bool avlInsertValid = avl.validate().valid;
    bool rbtInsertValid = rbt.validate().valid;

    // SEARCH benchmark (sample up to 2000 lookups)
    int searchN = std::min(count, 2000);
    std::vector<int> queries(ids.begin(), ids.begin() + searchN);
    long long avlSearchCmp = 0, rbtSearchCmp = 0, hashSearchCmp = 0;

    auto s0 = std::chrono::steady_clock::now();
    for (int q : queries) { OperationMetrics m; avl.search(q, &m); avlSearchCmp += m.comparisons; }
    auto s1 = std::chrono::steady_clock::now();
    for (int q : queries) { OperationMetrics m; rbt.search(q, &m); rbtSearchCmp += m.comparisons; }
    auto s2 = std::chrono::steady_clock::now();
    for (int q : queries) { OperationMetrics m; ht.search(q, &m); hashSearchCmp += m.comparisons; }
    auto s3 = std::chrono::steady_clock::now();

    // DELETE benchmark (delete half of unique inserted keys)
    int deleteN = std::min(avl.size(), 2000);
    std::vector<int> uniqueSample;
    auto allUnique = avl.getAscending();
    for (int i = 0; i < deleteN; ++i) uniqueSample.push_back(allUnique[i].id);

    auto d0 = std::chrono::steady_clock::now();
    for (int q : uniqueSample) avl.remove(q);
    auto d1 = std::chrono::steady_clock::now();
    for (int q : uniqueSample) rbt.remove(q);
    auto d2 = std::chrono::steady_clock::now();
    for (int q : uniqueSample) ht.remove(q);
    auto d3 = std::chrono::steady_clock::now();

    if (pattern == "mixed") {
        // Re-insert half to exercise repeated insert/delete churn
        for (int i = 0; i < deleteN / 2; ++i) {
            Employee e(uniqueSample[i], "Churn", "Eng", "Dev", 75000, 31, 6.0);
            avl.insert(e);
            rbt.insert(e);
            ht.insert(e);
        }
    }

    JsonValue res = JsonValue::object();
    res.set("count", count);
    res.set("pattern", pattern);
    res.set("uniqueInserted", static_cast<int>(allUnique.size()));
    res.set("searchQueries", searchN);
    res.set("deleteQueries", deleteN);

    JsonValue avlOut = JsonValue::object();
    avlOut.set("insertMs", avlInsertMs);
    avlOut.set("searchMs", std::chrono::duration<double, std::milli>(s1 - s0).count());
    avlOut.set("deleteMs", std::chrono::duration<double, std::milli>(d1 - d0).count());
    avlOut.set("height", avlInsertHeight);
    avlOut.set("rotations", static_cast<double>(avl.totalRotations()));
    avlOut.set("comparisons", static_cast<double>(avlSearchCmp));
    avlOut.set("valid", avlInsertValid && avl.validate().valid);

    JsonValue rbtOut = JsonValue::object();
    rbtOut.set("insertMs", rbtInsertMs);
    rbtOut.set("searchMs", std::chrono::duration<double, std::milli>(s2 - s1).count());
    rbtOut.set("deleteMs", std::chrono::duration<double, std::milli>(d2 - d1).count());
    rbtOut.set("height", rbtInsertHeight);
    rbtOut.set("rotations", static_cast<double>(rbt.totalRotations()));
    rbtOut.set("recolorings", static_cast<double>(rbt.totalRecolorings()));
    rbtOut.set("comparisons", static_cast<double>(rbtSearchCmp));
    rbtOut.set("valid", rbtInsertValid && rbt.validate().valid);

    JsonValue htOut = JsonValue::object();
    htOut.set("insertMs", hashInsertMs);
    htOut.set("searchMs", std::chrono::duration<double, std::milli>(s3 - s2).count());
    htOut.set("deleteMs", std::chrono::duration<double, std::milli>(d3 - d2).count());
    htOut.set("collisions", static_cast<double>(ht.totalCollisions()));
    htOut.set("comparisons", static_cast<double>(hashSearchCmp));
    htOut.set("loadFactor", static_cast<double>(allUnique.size()) / hashCap);

    JsonValue bstOut = JsonValue::object();
    bstOut.set("ran", runBst);
    bstOut.set("insertMs", bstInsertMs);
    bstOut.set("height", runBst ? bst.height() : -1);

    res.set("avl", avlOut);
    res.set("redblack", rbtOut);
    res.set("hash", htOut);
    res.set("bst", bstOut);
    return res;
}

JsonValue EmployeeManager::runTestSuite() const {
    JsonValue results = JsonValue::array();
    int passed = 0, failed = 0;

    auto addResult = [&](const std::string& name, bool ok, const std::string& detail) {
        if (ok) ++passed; else ++failed;
        JsonValue r = JsonValue::object();
        r.set("name", name);
        r.set("status", ok ? "Passed" : "Failed");
        r.set("passed", ok);
        r.set("detail", detail);
        results.push(r);
    };

    auto mk = [](int id) {
        return Employee(id, "Test " + std::to_string(id), "Eng", "Dev", 70000, 30, 5.0);
    };

    // 1. Empty tree
    { AVLTree a; RedBlackTree r; addResult("Empty Tree Validation", a.validate().valid && r.validate().valid, "Both empty AVL and RBT report valid with height 0."); }
    // 2. Single employee
    { AVLTree a; RedBlackTree r; a.insert(mk(42)); r.insert(mk(42)); addResult("Single Employee Insert", a.size() == 1 && r.size() == 1 && a.validate().valid && r.validate().valid, "Height 1, RBT root BLACK."); }
    // 3. Duplicate ID rejection
    { AVLTree a; RedBlackTree r; HashTable h(17); a.insert(mk(10)); r.insert(mk(10)); h.insert(mk(10)); addResult("Duplicate Employee ID Rejected", !a.insert(mk(10)) && !r.insert(mk(10)) && !h.insert(mk(10)), "All 3 structures rejected duplicate #10."); }
    // 4. Increasing sequence
    { AVLTree a; RedBlackTree r; for (int i = 1; i <= 200; ++i) { a.insert(mk(i)); r.insert(mk(i)); } addResult("Increasing IDs (200)", a.validate().valid && r.validate().valid && a.height() <= 9, "AVL h=" + std::to_string(a.height()) + ", RBT h=" + std::to_string(r.height())); }
    // 5. Decreasing sequence
    { AVLTree a; RedBlackTree r; for (int i = 200; i >= 1; --i) { a.insert(mk(i)); r.insert(mk(i)); } addResult("Decreasing IDs (200)", a.validate().valid && r.validate().valid && a.height() <= 9, "AVL h=" + std::to_string(a.height()) + ", RBT h=" + std::to_string(r.height())); }
    // 6. Random IDs
    { std::vector<int> ids; for (int i = 1; i <= 300; ++i) ids.push_back(i * 2); std::mt19937 g(99); std::shuffle(ids.begin(), ids.end(), g); AVLTree a; RedBlackTree r; for (int id : ids) { a.insert(mk(id)); r.insert(mk(id)); } addResult("Random IDs (300)", a.validate().valid && r.validate().valid, "All invariants passed after shuffled insertions."); }
    // 7. Delete root
    { AVLTree a; RedBlackTree r; for (int k : {20, 10, 30}) { a.insert(mk(k)); r.insert(mk(k)); } addResult("Delete Root Node", a.remove(20) && r.remove(20) && a.validate().valid && r.validate().valid, "Deleted root #20 cleanly in both trees."); }
    // 8. Delete leaf
    { AVLTree a; RedBlackTree r; for (int k : {20, 10, 30}) { a.insert(mk(k)); r.insert(mk(k)); } addResult("Delete Leaf Node", a.remove(10) && r.remove(10) && a.validate().valid && r.validate().valid, "Deleted leaf #10 cleanly."); }
    // 9. Delete node with one child
    { AVLTree a; RedBlackTree r; for (int k : {20, 10, 30, 5}) { a.insert(mk(k)); r.insert(mk(k)); } addResult("Delete Node (1 Child)", a.remove(10) && r.remove(10) && a.validate().valid && r.validate().valid, "Promoted child #5 cleanly."); }
    // 10. Delete node with two children
    { AVLTree a; RedBlackTree r; for (int k : {40, 20, 60, 10, 30, 50, 70}) { a.insert(mk(k)); r.insert(mk(k)); } addResult("Delete Node (2 Children)", a.remove(20) && r.remove(20) && a.validate().valid && r.validate().valid, "Replaced with inorder successor #30 cleanly."); }
    // 11. Search missing employee
    { AVLTree a; RedBlackTree r; HashTable h(17); a.insert(mk(1)); r.insert(mk(1)); h.insert(mk(1)); addResult("Search Missing Employee", !a.search(999) && !r.search(999) && !h.search(999), "Returned not-found safely across all structures."); }
    // 12. Invalid employee details
    { Employee bad(-5, "", "Eng", "Dev", -100, 12, 40); std::string err; addResult("Invalid Employee Rejected", !bad.validate(err), err); }
    // 13. Repeated insert/delete churn
    { AVLTree a; RedBlackTree r; bool ok = true; for (int round = 0; round < 5; ++round) { for (int i = 1; i <= 50; ++i) { a.insert(mk(i + round * 100)); r.insert(mk(i + round * 100)); } for (int i = 1; i <= 50; i += 2) { a.remove(i + round * 100); r.remove(i + round * 100); } if (!a.validate().valid || !r.validate().valid) ok = false; } addResult("Repeated Insert/Delete Churn", ok, "5 rounds of mixed insertions & deletions validated."); }
    // 14. Large dataset stress (5000)
    { AVLTree a; RedBlackTree r; for (int i = 1; i <= 5000; ++i) { a.insert(mk(i)); r.insert(mk(i)); } addResult("Large Dataset (5,000 Sorted)", a.validate().valid && r.validate().valid && a.height() <= 14, "AVL h=" + std::to_string(a.height()) + ", RBT h=" + std::to_string(r.height())); }

    JsonValue out = JsonValue::object();
    out.set("passed", passed);
    out.set("failed", failed);
    out.set("total", passed + failed);
    out.set("tests", results);
    return out;
}

} // namespace ads
