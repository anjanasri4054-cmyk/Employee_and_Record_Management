#include "../include/employee_system.hpp"
#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

EmployeeSystem::EmployeeSystem(const std::string& dataFilePath, const std::string& sampleFilePath)
    : dataFilePath_(dataFilePath),
      sampleFilePath_(sampleFilePath),
      hashTable_(11),
      arrayStack_(8),
      arrayQueue_(8),
      minHeap_(true),
      maxHeap_(false) {
    int loaded = 0;
    std::string err;
    if (!loadFromCsv(dataFilePath_, false, loaded, err) || employees_.empty()) {
        // Fallback to sample_data.csv on first launch
        loadFromCsv(sampleFilePath_, false, loaded, err);
        if (!employees_.empty()) {
            saveToCsv(dataFilePath_, err);
        }
    }

    // Seed interactive sandboxes with meaningful starter values
    std::string sErr;
    arrayStack_.push(101, sErr);
    arrayStack_.push(104, sErr);
    arrayStack_.push(108, sErr);
    linkedStack_.push(101);
    linkedStack_.push(104);
    linkedStack_.push(108);
    minStack_.push(75);
    minStack_.push(52);
    minStack_.push(88);
    minStack_.push(41);

    arrayQueue_.enqueue(201, sErr);
    arrayQueue_.enqueue(202, sErr);
    arrayQueue_.enqueue(203, sErr);
    linkedQueue_.enqueue(201);
    linkedQueue_.enqueue(202);
    linkedQueue_.enqueue(203);
    stackViaQueues_.push(10);
    stackViaQueues_.push(20);
    queueViaStacks_.enqueue(10);
    queueViaStacks_.enqueue(20);

    DynamicArray<int> heapSeed;
    int seedVals[] = {45, 22, 68, 15, 31, 90, 54};
    for (int v : seedVals) heapSeed.pushBack(v);
    minHeap_.heapifyFrom(heapSeed);
    maxHeap_.heapifyFrom(heapSeed);

    logActivity("SYSTEM", "Initialized Employee Index System with " + std::to_string(employees_.size()) + " employee records.");
}

std::string EmployeeSystem::currentTimestamp() {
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

void EmployeeSystem::logActivity(const std::string& type, const std::string& message) {
    ActivityEntry e;
    e.timestamp = currentTimestamp();
    e.type = type;
    e.message = message;
    activityLog_.pushBack(e);
    if (activityLog_.size() > 60) {
        activityLog_.removeAt(0);
    }
}

void EmployeeSystem::rebuildIndexes() {
    hashTable_.clear();
    sll_.clear();
    dll_.clear();
    cll_.clear();
    bst_.clear();
    avl_.clear();
    rbt_.clear();
    btree_.clear();
    priorityQueue_.clear();

    for (size_t i = 0; i < employees_.size(); ++i) {
        const Employee& emp = employees_[i];
        hashTable_.insert(emp);
        sll_.insert(emp, "tail");
        dll_.insert(emp, "tail");
        cll_.insert(emp, "tail");
        bst_.insert(emp);
        avl_.insert(emp.id, emp.name);
        rbt_.insert(emp.id, emp.name);
        btree_.insertLevelOrder(emp.id, emp.name);
        priorityQueue_.enqueue(EmployeePriorityQueue::Item(
            emp.id, emp.name, emp.department, emp.performanceScore, "Performance Score"));
    }
}

bool EmployeeSystem::loadFromCsv(const std::string& path, bool append, int& loadedCount, std::string& error) {
    loadedCount = 0;
    std::ifstream ifs(path);
    if (!ifs.is_open()) {
        error = "Could not open CSV file: " + path;
        return false;
    }

    DynamicArray<Employee> temp = append ? employees_ : DynamicArray<Employee>();
    std::string line;
    bool firstLine = true;
    while (std::getline(ifs, line)) {
        if (Employee::trim(line).empty()) continue;
        if (firstLine) {
            firstLine = false;
            std::string lower = line;
            for (char& c : lower) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            if (lower.find("id") != std::string::npos && lower.find("name") != std::string::npos) {
                continue; // skip header row
            }
        }
        Employee emp;
        std::string rowErr;
        if (!Employee::fromCsvRow(line, emp, rowErr)) continue;

        bool duplicate = false;
        for (size_t i = 0; i < temp.size(); ++i) {
            if (temp[i].id == emp.id) { duplicate = true; break; }
        }
        if (!duplicate) {
            temp.pushBack(emp);
            ++loadedCount;
        }
    }

    employees_ = temp;
    rebuildIndexes();
    return true;
}

bool EmployeeSystem::saveToCsv(const std::string& path, std::string& error) const {
    std::ofstream ofs(path, std::ios::trunc);
    if (!ofs.is_open()) {
        error = "Could not write CSV file: " + path;
        return false;
    }
    ofs << exportCsvString();
    return ofs.good();
}

std::string EmployeeSystem::exportCsvString() const {
    std::ostringstream oss;
    oss << "id,name,department,role,salary,experience,performanceScore,joiningDate\n";
    for (size_t i = 0; i < employees_.size(); ++i) {
        oss << employees_[i].toCsvRow() << '\n';
    }
    return oss.str();
}

bool EmployeeSystem::importSampleData(int& loadedCount, std::string& error) {
    if (!loadFromCsv(sampleFilePath_, true, loadedCount, error)) {
        return false;
    }
    saveToCsv(dataFilePath_, error);
    logActivity("IMPORT", "Imported " + std::to_string(loadedCount) + " new sample employee record(s).");
    return true;
}

int EmployeeSystem::compareEmployees(const Employee& a, const Employee& b, const std::string& sortBy) {
    if (sortBy == "salary") {
        if (a.salary < b.salary) return -1;
        if (a.salary > b.salary) return 1;
    } else if (sortBy == "experience") {
        if (a.experience < b.experience) return -1;
        if (a.experience > b.experience) return 1;
    } else if (sortBy == "performance") {
        if (a.performanceScore < b.performanceScore) return -1;
        if (a.performanceScore > b.performanceScore) return 1;
    } else if (sortBy == "name") {
        if (a.name < b.name) return -1;
        if (a.name > b.name) return 1;
    }
    if (a.id < b.id) return -1;
    if (a.id > b.id) return 1;
    return 0;
}

void EmployeeSystem::mergeSortEmployees(DynamicArray<Employee>& arr, int left, int right,
                                        const std::string& sortBy, bool ascending) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSortEmployees(arr, left, mid, sortBy, ascending);
    mergeSortEmployees(arr, mid + 1, right, sortBy, ascending);

    int n1 = mid - left + 1;
    int n2 = right - mid;
    Employee* L = new Employee[n1];
    Employee* R = new Employee[n2];
    for (int i = 0; i < n1; ++i) L[i] = arr[left + i];
    for (int j = 0; j < n2; ++j) R[j] = arr[mid + 1 + j];

    int i = 0, j = 0, k = left;
    while (i < n1 && j < n2) {
        int cmp = compareEmployees(L[i], R[j], sortBy);
        bool pickLeft = ascending ? (cmp <= 0) : (cmp >= 0);
        arr[k++] = pickLeft ? L[i++] : R[j++];
    }
    while (i < n1) arr[k++] = L[i++];
    while (j < n2) arr[k++] = R[j++];
    delete[] L;
    delete[] R;
}

JsonValue EmployeeSystem::listEmployees(const std::string& search, const std::string& department,
                                        const std::string& sortBy, const std::string& order) const {
    auto toLower = [](std::string s) {
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    };

    std::string q = toLower(Employee::trim(search));
    std::string dept = toLower(Employee::trim(department));

    DynamicArray<Employee> filtered;
    for (size_t i = 0; i < employees_.size(); ++i) {
        const Employee& e = employees_[i];
        if (!dept.empty() && dept != "all" && toLower(e.department) != dept) continue;
        if (!q.empty()) {
            std::string idStr = std::to_string(e.id);
            if (idStr.find(q) == std::string::npos &&
                toLower(e.name).find(q) == std::string::npos &&
                toLower(e.department).find(q) == std::string::npos &&
                toLower(e.role).find(q) == std::string::npos) {
                continue;
            }
        }
        filtered.pushBack(e);
    }

    if (!filtered.empty()) {
        bool asc = (toLower(order) != "desc");
        std::string field = toLower(sortBy);
        if (field.empty()) field = "id";
        mergeSortEmployees(filtered, 0, static_cast<int>(filtered.size()) - 1, field, asc);
    }

    JsonValue arr = JsonValue::array();
    for (size_t i = 0; i < filtered.size(); ++i) arr.push(filtered[i].toJson());
    return arr;
}

bool EmployeeSystem::addEmployee(const Employee& emp, std::string& error, JsonValue& outResult) {
    if (!emp.validate(error)) return false;
    if (hashTable_.search(emp.id) != nullptr) {
        error = "Duplicate Employee ID #" + std::to_string(emp.id) + " already exists.";
        return false;
    }

    employees_.pushBack(emp);
    SimTrace hashTrace, avlTrace;
    bool updated = false, collided = false;
    hashTable_.insert(emp, &hashTrace, &updated, &collided);
    sll_.insert(emp, "tail");
    dll_.insert(emp, "tail");
    cll_.insert(emp, "tail");
    bst_.insert(emp);
    avl_.insert(emp.id, emp.name, &avlTrace);
    rbt_.insert(emp.id, emp.name);
    btree_.insertLevelOrder(emp.id, emp.name);
    priorityQueue_.enqueue(EmployeePriorityQueue::Item(
        emp.id, emp.name, emp.department, emp.performanceScore, "Performance Score"));

    std::string saveErr;
    saveToCsv(dataFilePath_, saveErr);
    logActivity("ADD", "Added Employee #" + std::to_string(emp.id) + " (" + emp.name + ", " + emp.department + ")" + (collided ? " [hash collision handled]" : ""));

    outResult = JsonValue::object();
    outResult.set("employee", emp.toJson());
    outResult.set("hashCollision", collided);
    outResult.set("hashTrace", hashTrace.toJson());
    outResult.set("avlTrace", avlTrace.toJson());
    return true;
}

bool EmployeeSystem::getEmployeeById(int id, Employee& out, SimTrace& hashTrace, SimTrace& bstTrace) const {
    const Employee* foundHash = hashTable_.search(id, &hashTrace);
    bst_.search(id, &bstTrace);
    if (!foundHash) return false;
    out = *foundHash;
    return true;
}

bool EmployeeSystem::updateEmployee(int id, const Employee& updated, std::string& error) {
    Employee copy = updated;
    copy.id = id; // keep route ID authoritative
    if (!copy.validate(error)) return false;

    bool found = false;
    for (size_t i = 0; i < employees_.size(); ++i) {
        if (employees_[i].id == id) {
            employees_[i] = copy;
            found = true;
            break;
        }
    }
    if (!found) {
        error = "Employee #" + std::to_string(id) + " not found.";
        return false;
    }

    rebuildIndexes();
    std::string saveErr;
    saveToCsv(dataFilePath_, saveErr);
    logActivity("UPDATE", "Updated Employee #" + std::to_string(id) + " (" + copy.name + ").");
    return true;
}

bool EmployeeSystem::deleteEmployee(int id, std::string& error) {
    int idx = -1;
    std::string removedName;
    for (size_t i = 0; i < employees_.size(); ++i) {
        if (employees_[i].id == id) {
            idx = static_cast<int>(i);
            removedName = employees_[i].name;
            break;
        }
    }
    if (idx < 0) {
        error = "Employee #" + std::to_string(id) + " not found.";
        return false;
    }
    employees_.removeAt(static_cast<size_t>(idx));
    rebuildIndexes();
    std::string saveErr;
    saveToCsv(dataFilePath_, saveErr);
    logActivity("DELETE", "Deleted Employee #" + std::to_string(id) + " (" + removedName + ") from all data structures.");
    return true;
}

JsonValue EmployeeSystem::getStats() const {
    JsonValue obj = JsonValue::object();
    int total = static_cast<int>(employees_.size());
    obj.set("totalEmployees", total);

    struct DeptAgg {
        std::string name;
        int count = 0;
        double salarySum = 0.0;
        double expSum = 0.0;
        double perfSum = 0.0;
        double maxSalary = 0.0;
    };
    DynamicArray<DeptAgg> depts;

    double totalSalary = 0.0;
    double totalExp = 0.0;
    double totalPerf = 0.0;
    int highestIdx = 0;
    int lowestIdx = 0;

    for (int i = 0; i < total; ++i) {
        const Employee& e = employees_[i];
        totalSalary += e.salary;
        totalExp += e.experience;
        totalPerf += e.performanceScore;
        if (e.salary > employees_[highestIdx].salary) highestIdx = i;
        if (e.salary < employees_[lowestIdx].salary) lowestIdx = i;

        int foundDept = -1;
        for (size_t d = 0; d < depts.size(); ++d) {
            if (depts[d].name == e.department) { foundDept = static_cast<int>(d); break; }
        }
        if (foundDept < 0) {
            DeptAgg da;
            da.name = e.department;
            da.maxSalary = e.salary;
            depts.pushBack(da);
            foundDept = static_cast<int>(depts.size()) - 1;
        }
        DeptAgg& d = depts[foundDept];
        d.count += 1;
        d.salarySum += e.salary;
        d.expSum += e.experience;
        d.perfSum += e.performanceScore;
        if (e.salary > d.maxSalary) d.maxSalary = e.salary;
    }

    obj.set("departmentCount", static_cast<int>(depts.size()));
    obj.set("averageSalary", total > 0 ? totalSalary / total : 0.0);
    obj.set("averageExperience", total > 0 ? totalExp / total : 0.0);
    obj.set("averagePerformance", total > 0 ? totalPerf / total : 0.0);
    obj.set("totalPayroll", totalSalary);

    if (total > 0) {
        obj.set("highestPaid", employees_[highestIdx].toJson());
        obj.set("lowestPaid", employees_[lowestIdx].toJson());
    } else {
        obj.set("highestPaid", JsonValue(nullptr));
        obj.set("lowestPaid", JsonValue(nullptr));
    }

    JsonValue deptArr = JsonValue::array();
    for (size_t d = 0; d < depts.size(); ++d) {
        JsonValue dj = JsonValue::object();
        dj.set("department", depts[d].name);
        dj.set("count", depts[d].count);
        dj.set("totalSalary", depts[d].salarySum);
        dj.set("averageSalary", depts[d].count > 0 ? depts[d].salarySum / depts[d].count : 0.0);
        dj.set("averageExperience", depts[d].count > 0 ? depts[d].expSum / depts[d].count : 0.0);
        dj.set("averagePerformance", depts[d].count > 0 ? depts[d].perfSum / depts[d].count : 0.0);
        dj.set("maxSalary", depts[d].maxSalary);
        deptArr.push(dj);
    }
    obj.set("departments", deptArr);

    // Health summary of synchronized custom data structures
    JsonValue dsSummary = JsonValue::object();
    dsSummary.set("hashSize", hashTable_.size());
    dsSummary.set("hashCollisions", hashTable_.collisionCount());
    dsSummary.set("hashLoadFactor", hashTable_.loadFactor());
    dsSummary.set("sllSize", sll_.size());
    dsSummary.set("bstHeight", bst_.height());
    dsSummary.set("avlHeight", avl_.height());
    dsSummary.set("rbtHeight", rbt_.height());
    dsSummary.set("pqSize", priorityQueue_.size());
    obj.set("dataStructures", dsSummary);
    return obj;
}

JsonValue EmployeeSystem::getActivityLog() const {
    JsonValue arr = JsonValue::array();
    for (int i = static_cast<int>(activityLog_.size()) - 1; i >= 0; --i) {
        arr.push(activityLog_[i].toJson());
    }
    return arr;
}
