#include <cstdlib>
#include <fstream>
#include <iostream>
#include <mutex>
#include <sstream>
#include <string>
#include "include/employee_system.hpp"
#include "include/http_server.hpp"

// Helper to parse comma/space-separated numbers from JSON array or string
static DynamicArray<int> parseIntArray(const JsonValue& body, const std::string& key) {
    DynamicArray<int> out;
    const JsonValue& v = body.get(key);
    if (v.isArray()) {
        for (size_t i = 0; i < v.size(); ++i) {
            if (v.at(i).isNumber()) out.pushBack(v.at(i).asInt());
            else if (v.at(i).isString()) {
                try { out.pushBack(std::stoi(v.at(i).asString())); } catch (...) {}
            }
        }
    } else if (v.isString()) {
        std::string s = v.asString();
        for (char& c : s) if (c == ',' || c == ';') c = ' ';
        std::istringstream iss(s);
        int x = 0;
        while (iss >> x) out.pushBack(x);
    }
    return out;
}

static DynamicArray<double> parseDoubleArray(const JsonValue& body, const std::string& key) {
    DynamicArray<double> out;
    const JsonValue& v = body.get(key);
    if (v.isArray()) {
        for (size_t i = 0; i < v.size(); ++i) {
            if (v.at(i).isNumber()) out.pushBack(v.at(i).asDouble());
            else if (v.at(i).isString()) {
                try { out.pushBack(std::stod(v.at(i).asString())); } catch (...) {}
            }
        }
    } else if (v.isString()) {
        std::string s = v.asString();
        for (char& c : s) if (c == ',' || c == ';') c = ' ';
        std::istringstream iss(s);
        double x = 0.0;
        while (iss >> x) out.pushBack(x);
    }
    return out;
}

static bool parsePositiveInt(const std::string& s, int& out) {
    try {
        size_t idx = 0;
        int v = std::stoi(s, &idx);
        if (idx != s.size()) return false;
        out = v;
        return true;
    } catch (...) {
        return false;
    }
}

static Employee buildEmployeeFromSimBody(const JsonValue& body) {
    Employee e;
    e.id = body.getInt("id", 0);
    e.name = Employee::trim(body.getString("name", "Employee " + std::to_string(e.id)));
    e.department = Employee::trim(body.getString("department", "Engineering"));
    e.role = Employee::trim(body.getString("role", "Specialist"));
    e.salary = body.getDouble("salary", 75000.0);
    e.experience = body.getDouble("experience", 3.0);
    e.performanceScore = body.getDouble("performanceScore", 82.0);
    e.joiningDate = Employee::trim(body.getString("joiningDate", "2024-01-15"));
    return e;
}

int main() {
    // Support running either from project root or from backend/ directory
    std::string dataPath = "backend/data/employees.csv";
    std::string samplePath = "sample_data.csv";
    std::string frontendPath = "frontend";

    {
        std::ifstream test("frontend/index.html");
        if (!test.is_open()) {
            dataPath = "data/employees.csv";
            samplePath = "../sample_data.csv";
            frontendPath = "../frontend";
        }
    }

    EmployeeSystem sys(dataPath, samplePath);
    HttpServer server;
    server.setStaticDir(frontendPath);

    // ==================== Health & Core Employee APIs ====================
    server.get("/api/health", [](const HttpServer::Request&, HttpServer::Response& res) {
        JsonValue d = JsonValue::object();
        d.set("status", "online");
        d.set("engine", "C++17 Custom Data Structures");
        res.setOk(d);
    });

    server.get("/api/employees", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(sys.mtx);
        res.setOk(sys.listEmployees(
            req.getQuery("search"),
            req.getQuery("department"),
            req.getQuery("sortBy", "id"),
            req.getQuery("order", "asc")));
    });

    server.get("/api/employees/:id", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        int id = 0;
        if (!parsePositiveInt(req.getParam("id"), id) || id <= 0) {
            res.setError("Invalid employee ID.", 400);
            return;
        }
        std::lock_guard<std::mutex> lock(sys.mtx);
        Employee emp;
        SimTrace ht, bt;
        if (!sys.getEmployeeById(id, emp, ht, bt)) {
            res.setError("Employee #" + std::to_string(id) + " not found.", 404);
            return;
        }
        JsonValue data = JsonValue::object();
        data.set("employee", emp.toJson());
        data.set("hashTrace", ht.toJson());
        data.set("bstTrace", bt.toJson());
        res.setOk(data);
    });

    server.post("/api/employees", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body;
        std::string err;
        if (!req.parseJson(body, err)) { res.setError("Invalid JSON: " + err, 400); return; }
        Employee emp = Employee::fromJson(body);
        std::lock_guard<std::mutex> lock(sys.mtx);
        JsonValue result;
        if (!sys.addEmployee(emp, err, result)) { res.setError(err, 409); return; }
        res.setOk(result, 201);
    });

    server.put("/api/employees/:id", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        int id = 0;
        if (!parsePositiveInt(req.getParam("id"), id) || id <= 0) { res.setError("Invalid employee ID.", 400); return; }
        JsonValue body;
        std::string err;
        if (!req.parseJson(body, err)) { res.setError("Invalid JSON: " + err, 400); return; }
        Employee emp = Employee::fromJson(body);
        std::lock_guard<std::mutex> lock(sys.mtx);
        if (!sys.updateEmployee(id, emp, err)) { res.setError(err, 400); return; }
        emp.id = id;
        res.setOk(emp.toJson());
    });

    server.del("/api/employees/:id", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        int id = 0;
        if (!parsePositiveInt(req.getParam("id"), id) || id <= 0) { res.setError("Invalid employee ID.", 400); return; }
        std::string err;
        std::lock_guard<std::mutex> lock(sys.mtx);
        if (!sys.deleteEmployee(id, err)) { res.setError(err, 404); return; }
        JsonValue d = JsonValue::object();
        d.set("deletedId", id);
        res.setOk(d);
    });

    server.get("/api/stats", [&sys](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(sys.mtx);
        res.setOk(sys.getStats());
    });

    server.get("/api/activity", [&sys](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(sys.mtx);
        res.setOk(sys.getActivityLog());
    });

    server.get("/api/export/csv", [&sys](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(sys.mtx);
        res.status = 200;
        res.contentType = "text/csv; charset=utf-8";
        res.setHeader("Content-Disposition", "attachment; filename=\"employees_export.csv\"");
        res.body = sys.exportCsvString();
    });

    server.post("/api/import/sample", [&sys](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(sys.mtx);
        int loaded = 0;
        std::string err;
        if (!sys.importSampleData(loaded, err)) { res.setError(err, 500); return; }
        JsonValue d = JsonValue::object();
        d.set("loadedCount", loaded);
        d.set("totalEmployees", static_cast<int>(sys.employees().size()));
        res.setOk(d);
    });

    // ==================== Module 1: Hash Table & Array Algorithms ====================
    server.get("/api/ds/hash", [&sys](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(sys.mtx);
        res.setOk(sys.hashTable().toJson());
    });

    server.post("/api/ds/hash", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError("Invalid JSON: " + err); return; }
        std::string op = body.getString("op", "search");
        std::lock_guard<std::mutex> lock(sys.mtx);
        SimTrace trace;
        JsonValue out = JsonValue::object();

        if (op == "insert") {
            Employee e = buildEmployeeFromSimBody(body);
            if (!e.validate(err)) { res.setError(err); return; }
            bool updated = false, collided = false;
            sys.hashTable().insert(e, &trace, &updated, &collided);
            out.set("operation", updated ? "update" : "insert");
            out.set("collision", collided);
            out.set("hashIndex", sys.hashTable().computeHash(e.id));
            sys.record("HASH", "Hash table " + std::string(updated ? "updated" : "inserted") + " ID #" + std::to_string(e.id) + " at bucket " + std::to_string(sys.hashTable().computeHash(e.id)));
        } else if (op == "delete") {
            int id = body.getInt("id", 0);
            bool removed = sys.hashTable().remove(id, &trace);
            out.set("removed", removed);
        } else if (op == "reset") {
            sys.syncEmployeeIndexes();
            trace.add("RESET", "Resynchronized hash table from current employee records.");
        } else {
            int id = body.getInt("id", 0);
            const Employee* found = sys.hashTable().search(id, &trace);
            out.set("found", found != nullptr);
            out.set("hashIndex", sys.hashTable().computeHash(id));
            if (found) out.set("employee", found->toJson());
        }
        out.set("table", sys.hashTable().toJson());
        out.set("steps", trace.toJson());
        res.setOk(out);
    });

    server.post("/api/algo/array/sliding-window", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError("Invalid JSON: " + err); return; }
        DynamicArray<double> arr = parseDoubleArray(body, "array");
        int k = body.getInt("k", 3);
        std::string mode = body.getString("mode", "max_sum");
        JsonValue out = ArrayAlgorithms::slidingWindow(arr, k, mode);
        if (out.has("error")) { res.setError(out.getString("error")); return; }
        res.setOk(out);
    });

    server.post("/api/algo/array/two-pointer", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError("Invalid JSON: " + err); return; }
        DynamicArray<double> arr = parseDoubleArray(body, "array");
        double target = body.getDouble("target", 0.0);
        JsonValue out = ArrayAlgorithms::twoPointer(arr, target);
        if (out.has("error")) { res.setError(out.getString("error")); return; }
        res.setOk(out);
    });

    server.post("/api/algo/array/kadane", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError("Invalid JSON: " + err); return; }
        DynamicArray<double> arr = parseDoubleArray(body, "array");
        JsonValue out = ArrayAlgorithms::kadane(arr);
        if (out.has("error")) { res.setError(out.getString("error")); return; }
        res.setOk(out);
    });

    // ==================== Module 2: Linked Lists ====================
    server.get("/api/ds/list/:type", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        std::string t = req.getParam("type");
        std::lock_guard<std::mutex> lock(sys.mtx);
        if (t == "doubly") res.setOk(sys.dll().toJson());
        else if (t == "circular") res.setOk(sys.cll().toJson());
        else res.setOk(sys.sll().toJson());
    });

    server.post("/api/ds/list/:type", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        std::string t = req.getParam("type");
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError("Invalid JSON: " + err); return; }
        std::string op = body.getString("op", "insert");
        std::string where = body.getString("where", "tail");
        int pos = body.getInt("position", 0);
        SimTrace trace;
        JsonValue out = JsonValue::object();

        std::lock_guard<std::mutex> lock(sys.mtx);
        auto runOp = [&](auto& list) {
            if (op == "insert") {
                Employee e = buildEmployeeFromSimBody(body);
                if (e.id <= 0) { err = "Employee ID must be positive."; return false; }
                list.insert(e, where, pos, &trace);
                sys.record("LINKED_LIST", "Inserted #" + std::to_string(e.id) + " into " + t + " list (" + where + ").");
            } else if (op == "delete") {
                int id = body.getInt("id", 0);
                out.set("removed", list.removeById(id, &trace));
            } else if (op == "search") {
                int id = body.getInt("id", 0);
                const Employee* f = list.search(id, &trace);
                out.set("found", f != nullptr);
                if (f) out.set("employee", f->toJson());
            } else if (op == "update") {
                int id = body.getInt("id", 0);
                Employee e = buildEmployeeFromSimBody(body);
                e.id = id;
                out.set("updated", list.updateById(id, e, &trace));
            } else if (op == "reset") {
                sys.syncEmployeeIndexes();
                trace.add("RESET", "Resynchronized linked list with employee records.");
            }
            out.set("list", list.toJson());
            return true;
        };

        bool ok = true;
        if (t == "doubly") {
            if (op == "reverse") { sys.dll().reverse(&trace); out.set("list", sys.dll().toJson()); }
            else ok = runOp(sys.dll());
        } else if (t == "circular") {
            if (op == "reverse") { err = "Reversal simulation is shown on Singly/Doubly lists."; ok = false; }
            else ok = runOp(sys.cll());
        } else {
            if (op == "reverse") { sys.sll().reverse(&trace); out.set("list", sys.sll().toJson()); }
            else ok = runOp(sys.sll());
        }

        if (!ok) { res.setError(err); return; }
        out.set("steps", trace.toJson());
        res.setOk(out);
    });

    // ==================== Module 3: Linked List Algorithms ====================
    server.post("/api/algo/list/reverse", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        res.setOk(LinkedListAlgorithms::reverseList(parseIntArray(body, "values")));
    });
    server.post("/api/algo/list/cycle", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        JsonValue out = LinkedListAlgorithms::floydCycleDetection(parseIntArray(body, "values"), body.getInt("cycleIndex", -1));
        if (out.has("error")) { res.setError(out.getString("error")); return; }
        res.setOk(out);
    });
    server.post("/api/algo/list/merge", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        res.setOk(LinkedListAlgorithms::mergeTwoSorted(parseIntArray(body, "listA"), parseIntArray(body, "listB")));
    });
    server.post("/api/algo/list/intersection", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        res.setOk(LinkedListAlgorithms::findIntersection(
            parseIntArray(body, "prefixA"), parseIntArray(body, "prefixB"), parseIntArray(body, "shared")));
    });
    server.post("/api/algo/list/add-numbers", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        res.setOk(LinkedListAlgorithms::addTwoNumbers(parseIntArray(body, "digitsA"), parseIntArray(body, "digitsB")));
    });
    server.post("/api/algo/list/flatten", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        JsonValue out = LinkedListAlgorithms::flattenMultilevel(body.getString("spec"));
        if (out.has("error")) { res.setError(out.getString("error")); return; }
        res.setOk(out);
    });

    // ==================== Module 4: Stacks & Expressions ====================
    server.get("/api/ds/stack/:kind", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        std::string kind = req.getParam("kind");
        std::lock_guard<std::mutex> lock(sys.mtx);
        if (kind == "linked") res.setOk(sys.linkedStack().toJson());
        else if (kind == "min") res.setOk(sys.minStack().toJson());
        else res.setOk(sys.arrayStack().toJson());
    });

    server.post("/api/ds/stack/:kind", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        std::string kind = req.getParam("kind");
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        std::string op = body.getString("op", "push");
        int val = body.getInt("value", 0);
        SimTrace trace;
        JsonValue out = JsonValue::object();
        std::lock_guard<std::mutex> lock(sys.mtx);

        if (kind == "linked") {
            if (op == "push") sys.linkedStack().push(val, &trace);
            else if (op == "pop") { int p = 0; if (!sys.linkedStack().pop(p, err, &trace)) { out.set("error", err); } else out.set("popped", p); }
            else if (op == "clear") { sys.linkedStack().clear(); trace.add("CLEAR", "Cleared linked stack."); }
            out.set("stack", sys.linkedStack().toJson());
        } else if (kind == "min") {
            if (op == "push") sys.minStack().push(val, &trace);
            else if (op == "pop") { int p = 0; if (!sys.minStack().pop(p, err, &trace)) { out.set("error", err); } else out.set("popped", p); }
            else if (op == "min") { int m = 0; if (sys.minStack().getMin(m, err)) { out.set("min", m); trace.add("GET_MIN", "O(1) minimum element = " + std::to_string(m)); } else out.set("error", err); }
            else if (op == "clear") { sys.minStack().clear(); trace.add("CLEAR", "Cleared min stack."); }
            out.set("stack", sys.minStack().toJson());
        } else {
            if (op == "push") { if (!sys.arrayStack().push(val, err, &trace)) out.set("error", err); }
            else if (op == "pop") { int p = 0; if (!sys.arrayStack().pop(p, err, &trace)) out.set("error", err); else out.set("popped", p); }
            else if (op == "clear") { sys.arrayStack().clear(); trace.add("CLEAR", "Cleared array stack."); }
            out.set("stack", sys.arrayStack().toJson());
        }
        out.set("steps", trace.toJson());
        res.setOk(out);
    });

    server.post("/api/algo/stack/infix-to-postfix", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        JsonValue out = StackAlgorithms::infixToPostfix(body.getString("expression"));
        if (out.has("error")) { res.setError(out.getString("error")); return; }
        res.setOk(out);
    });
    server.post("/api/algo/stack/infix-to-prefix", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        JsonValue out = StackAlgorithms::infixToPrefix(body.getString("expression"));
        if (out.has("error")) { res.setError(out.getString("error")); return; }
        res.setOk(out);
    });
    server.post("/api/algo/stack/eval-postfix", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        JsonValue out = StackAlgorithms::evaluatePostfix(body.getString("expression"));
        if (out.has("error")) { res.setError(out.getString("error")); return; }
        res.setOk(out);
    });
    server.post("/api/algo/stack/balanced", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        res.setOk(StackAlgorithms::checkBalancedParentheses(body.getString("expression")));
    });

    // ==================== Module 5: Monotonic Stacks & Queues ====================
    server.post("/api/algo/monotonic/nge", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        JsonValue out = MonotonicAlgorithms::nextGreaterElement(parseIntArray(body, "values"));
        if (out.has("error")) { res.setError(out.getString("error")); return; }
        res.setOk(out);
    });
    server.post("/api/algo/monotonic/nse", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        JsonValue out = MonotonicAlgorithms::nextSmallerElement(parseIntArray(body, "values"));
        if (out.has("error")) { res.setError(out.getString("error")); return; }
        res.setOk(out);
    });

    server.get("/api/ds/queue/:kind", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        std::string kind = req.getParam("kind");
        std::lock_guard<std::mutex> lock(sys.mtx);
        if (kind == "linked") res.setOk(sys.linkedQueue().toJson());
        else if (kind == "stack-via-queues") res.setOk(sys.stackViaQueues().toJson());
        else if (kind == "queue-via-stacks") res.setOk(sys.queueViaStacks().toJson());
        else res.setOk(sys.arrayQueue().toJson());
    });

    server.post("/api/ds/queue/:kind", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        std::string kind = req.getParam("kind");
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        std::string op = body.getString("op", "enqueue");
        int val = body.getInt("value", 0);
        SimTrace trace;
        JsonValue out = JsonValue::object();
        std::lock_guard<std::mutex> lock(sys.mtx);

        if (kind == "linked") {
            if (op == "enqueue") sys.linkedQueue().enqueue(val, &trace);
            else if (op == "dequeue") { int d = 0; if (!sys.linkedQueue().dequeue(d, err, &trace)) out.set("error", err); else out.set("dequeued", d); }
            else if (op == "clear") { sys.linkedQueue().clear(); trace.add("CLEAR", "Cleared linked queue."); }
            out.set("queue", sys.linkedQueue().toJson());
        } else if (kind == "stack-via-queues") {
            if (op == "push" || op == "enqueue") sys.stackViaQueues().push(val, &trace);
            else if (op == "pop" || op == "dequeue") { int d = 0; if (!sys.stackViaQueues().pop(d, err, &trace)) out.set("error", err); else out.set("popped", d); }
            else if (op == "clear") { sys.stackViaQueues().clear(); trace.add("CLEAR", "Cleared Stack-via-Queues."); }
            out.set("queue", sys.stackViaQueues().toJson());
        } else if (kind == "queue-via-stacks") {
            if (op == "enqueue" || op == "push") sys.queueViaStacks().enqueue(val, &trace);
            else if (op == "dequeue" || op == "pop") { int d = 0; if (!sys.queueViaStacks().dequeue(d, err, &trace)) out.set("error", err); else out.set("dequeued", d); }
            else if (op == "clear") { sys.queueViaStacks().clear(); trace.add("CLEAR", "Cleared Queue-via-Stacks."); }
            out.set("queue", sys.queueViaStacks().toJson());
        } else {
            if (op == "enqueue") { if (!sys.arrayQueue().enqueue(val, err, &trace)) out.set("error", err); }
            else if (op == "dequeue") { int d = 0; if (!sys.arrayQueue().dequeue(d, err, &trace)) out.set("error", err); else out.set("dequeued", d); }
            else if (op == "clear") { sys.arrayQueue().clear(); trace.add("CLEAR", "Cleared circular array queue."); }
            out.set("queue", sys.arrayQueue().toJson());
        }
        out.set("steps", trace.toJson());
        res.setOk(out);
    });

    // ==================== Module 6: Binary Tree ====================
    server.get("/api/ds/btree", [&sys](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(sys.mtx);
        res.setOk(sys.btree().toJson());
    });
    server.post("/api/ds/btree", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        std::string op = body.getString("op", "insert");
        SimTrace trace;
        JsonValue out = JsonValue::object();
        std::lock_guard<std::mutex> lock(sys.mtx);

        if (op == "insert") {
            int k = body.getInt("value", 0);
            sys.btree().insertLevelOrder(k, body.getString("label", ""), &trace);
        } else if (op == "build") {
            sys.btree().buildFromArray(parseIntArray(body, "values"), &trace);
        } else if (op == "clear") {
            sys.btree().clear();
            trace.add("CLEAR", "Cleared binary tree.");
        } else if (op == "inorder") {
            out.set("traversal", sys.btree().inorder(&trace));
        } else if (op == "preorder") {
            out.set("traversal", sys.btree().preorder(&trace));
        } else if (op == "postorder") {
            out.set("traversal", sys.btree().postorder(&trace));
        } else if (op == "levelorder") {
            out.set("traversal", sys.btree().levelOrder(&trace));
        } else if (op == "reset") {
            sys.syncEmployeeIndexes();
            trace.add("RESET", "Rebuilt binary tree from employee IDs.");
        }
        out.set("tree", sys.btree().toJson());
        out.set("steps", trace.toJson());
        res.setOk(out);
    });

    // ==================== Module 7: Binary Search Tree ====================
    server.get("/api/ds/bst", [&sys](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(sys.mtx);
        res.setOk(sys.bst().toJson());
    });
    server.post("/api/ds/bst", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        std::string op = body.getString("op", "search");
        SimTrace trace;
        JsonValue out = JsonValue::object();
        std::lock_guard<std::mutex> lock(sys.mtx);

        if (op == "insert") {
            Employee e = buildEmployeeFromSimBody(body);
            if (e.id <= 0) { res.setError("Key must be a positive integer."); return; }
            out.set("inserted", sys.bst().insert(e, &trace));
        } else if (op == "delete") {
            out.set("deleted", sys.bst().remove(body.getInt("id", 0), &trace));
        } else if (op == "search") {
            const Employee* f = sys.bst().search(body.getInt("id", 0), &trace);
            out.set("found", f != nullptr);
            if (f) out.set("employee", f->toJson());
        } else if (op == "min") {
            const Employee* m = sys.bst().findMin(&trace);
            if (m) out.set("employee", m->toJson());
        } else if (op == "max") {
            const Employee* m = sys.bst().findMax(&trace);
            if (m) out.set("employee", m->toJson());
        } else if (op == "validate") {
            out.set("valid", sys.bst().validate(&trace));
        } else if (op == "left-view") {
            out.set("view", sys.bst().leftView(&trace));
        } else if (op == "right-view") {
            out.set("view", sys.bst().rightView(&trace));
        } else if (op == "reset") {
            sys.syncEmployeeIndexes();
            trace.add("RESET", "Rebuilt BST from employee records.");
        }
        out.set("tree", sys.bst().toJson());
        out.set("steps", trace.toJson());
        res.setOk(out);
    });

    // ==================== Module 8: Balanced Trees (AVL & Red-Black) ====================
    server.get("/api/ds/avl", [&sys](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(sys.mtx);
        res.setOk(sys.avl().toJson());
    });
    server.post("/api/ds/avl", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        std::string op = body.getString("op", "insert");
        int key = body.getInt("key", body.getInt("id", 0));
        SimTrace trace;
        JsonValue out = JsonValue::object();
        std::lock_guard<std::mutex> lock(sys.mtx);

        if (op == "insert") {
            if (key <= 0) { res.setError("Key must be a positive integer."); return; }
            out.set("inserted", sys.avl().insert(key, body.getString("label", "ID " + std::to_string(key)), &trace));
            sys.record("AVL", "Inserted key " + std::to_string(key) + " into AVL tree.");
        } else if (op == "delete") {
            out.set("deleted", sys.avl().remove(key, &trace));
        } else if (op == "search") {
            out.set("found", sys.avl().search(key, &trace));
        } else if (op == "clear") {
            sys.avl().clear();
            trace.add("CLEAR", "Cleared AVL tree.");
        } else if (op == "reset") {
            sys.syncEmployeeIndexes();
            trace.add("RESET", "Rebuilt AVL tree from employee IDs.");
        }
        out.set("tree", sys.avl().toJson());
        out.set("steps", trace.toJson());
        res.setOk(out);
    });

    server.get("/api/ds/rbt", [&sys](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(sys.mtx);
        res.setOk(sys.rbt().toJson());
    });
    server.post("/api/ds/rbt", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        std::string op = body.getString("op", "insert");
        int key = body.getInt("key", body.getInt("id", 0));
        SimTrace trace;
        JsonValue out = JsonValue::object();
        std::lock_guard<std::mutex> lock(sys.mtx);

        if (op == "insert") {
            if (key <= 0) { res.setError("Key must be a positive integer."); return; }
            out.set("inserted", sys.rbt().insert(key, body.getString("label", "ID " + std::to_string(key)), &trace));
            sys.record("RBT", "Inserted key " + std::to_string(key) + " into Red-Black tree.");
        } else if (op == "delete") {
            out.set("deleted", sys.rbt().remove(key, &trace));
        } else if (op == "search") {
            out.set("found", sys.rbt().search(key, &trace));
        } else if (op == "clear") {
            sys.rbt().clear();
            trace.add("CLEAR", "Cleared Red-Black tree.");
        } else if (op == "reset") {
            sys.syncEmployeeIndexes();
            trace.add("RESET", "Rebuilt Red-Black tree from employee IDs.");
        }
        out.set("tree", sys.rbt().toJson());
        out.set("steps", trace.toJson());
        res.setOk(out);
    });

    // ==================== Module 9: Heaps ====================
    server.get("/api/ds/heap/:mode", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        std::string mode = req.getParam("mode");
        std::lock_guard<std::mutex> lock(sys.mtx);
        res.setOk(mode == "max" ? sys.maxHeap().toJson() : sys.minHeap().toJson());
    });
    server.post("/api/ds/heap/:mode", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        std::string mode = req.getParam("mode");
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        std::string op = body.getString("op", "insert");
        SimTrace trace;
        JsonValue out = JsonValue::object();
        std::lock_guard<std::mutex> lock(sys.mtx);
        BinaryHeap& heap = (mode == "max") ? sys.maxHeap() : sys.minHeap();

        if (op == "insert") {
            heap.insert(body.getInt("value", 0), &trace);
        } else if (op == "extract") {
            int val = 0;
            if (!heap.extractRoot(val, err, &trace)) out.set("error", err);
            else out.set("extracted", val);
        } else if (op == "delete") {
            if (!heap.deleteValue(body.getInt("value", 0), err, &trace)) out.set("error", err);
        } else if (op == "heapify") {
            heap.heapifyFrom(parseIntArray(body, "values"), &trace);
        } else if (op == "clear") {
            heap.clear();
            trace.add("CLEAR", "Cleared heap.");
        }
        out.set("heap", heap.toJson());
        out.set("steps", trace.toJson());
        res.setOk(out);
    });

    // ==================== Module 10: Priority Queue & Heap Sort ====================
    server.get("/api/ds/pq", [&sys](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(sys.mtx);
        res.setOk(sys.priorityQueue().toJson());
    });
    server.post("/api/ds/pq", [&sys](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        std::string op = body.getString("op", "dequeue");
        SimTrace trace;
        JsonValue out = JsonValue::object();
        std::lock_guard<std::mutex> lock(sys.mtx);

        if (op == "enqueue") {
            EmployeePriorityQueue::Item item(
                body.getInt("employeeId", 999),
                Employee::trim(body.getString("name", "Task Employee")),
                Employee::trim(body.getString("department", "Operations")),
                body.getDouble("priority", 50.0),
                Employee::trim(body.getString("reason", "Manual Priority")));
            sys.priorityQueue().enqueue(item, &trace);
            sys.record("PQ", "Enqueued " + item.name + " (priority " + std::to_string(item.priority) + ").");
        } else if (op == "dequeue") {
            EmployeePriorityQueue::Item item;
            if (!sys.priorityQueue().dequeue(item, err, &trace)) out.set("error", err);
            else {
                out.set("processed", item.toJson());
                sys.record("PQ", "Processed highest-priority employee: " + item.name);
            }
        } else if (op == "reload") {
            sys.priorityQueue().clear();
            std::string basis = body.getString("basis", "performance");
            const DynamicArray<Employee>& list = sys.employees();
            for (size_t i = 0; i < list.size(); ++i) {
                double p = (basis == "salary") ? (list[i].salary / 1000.0)
                         : (basis == "experience") ? list[i].experience
                         : list[i].performanceScore;
                sys.priorityQueue().enqueue(EmployeePriorityQueue::Item(
                    list[i].id, list[i].name, list[i].department, p, basis));
            }
            trace.add("RELOAD", "Reloaded priority queue from all employees sorted by " + basis + ".");
        }
        out.set("pq", sys.priorityQueue().toJson());
        out.set("steps", trace.toJson());
        res.setOk(out);
    });

    server.post("/api/algo/heapsort", [](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err); return; }
        JsonValue out = HeapSortAlgorithm::sortWithSteps(
            parseIntArray(body, "values"), body.getBool("ascending", true));
        if (out.has("error")) { res.setError(out.getString("error")); return; }
        res.setOk(out);
    });

    int port = 8080;
    if (const char* envPort = std::getenv("PORT")) {
        int p = std::atoi(envPort);
        if (p > 0 && p < 65536) port = p;
    }

    if (!server.listen("0.0.0.0", port)) {
        return 1;
    }
    return 0;
}
