#include "../include/ApiServer.h"
#include <mutex>

namespace ads {

ApiServer::ApiServer(EmployeeManager& manager, const std::string& staticFrontendDir)
    : manager_(manager) {
    server_.setStaticDir(staticFrontendDir);
    registerRoutes();
}

static bool parseId(const std::string& s, int& out) {
    try {
        size_t idx = 0;
        int v = std::stoi(s, &idx);
        if (idx != s.size()) return false;
        out = v;
        return true;
    } catch (...) { return false; }
}

void ApiServer::registerRoutes() {
    server_.get("/api/health", [](const HttpServer::Request&, HttpServer::Response& res) {
        JsonValue d = JsonValue::object();
        d.set("status", "online");
        d.set("project", "Balanced-Tree Employee & Record Management Index");
        res.setOk(d);
    });

    server_.get("/api/employees", [this](const HttpServer::Request& req, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.getEmployees(req.getQuery("order", "asc"), req.getQuery("department", "")));
    });

    server_.get("/api/employees/:id", [this](const HttpServer::Request& req, HttpServer::Response& res) {
        int id = 0;
        if (!parseId(req.getParam("id"), id) || id <= 0) { res.setError("Invalid Employee ID.", 400); return; }
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.searchEmployee(id));
    });

    server_.post("/api/employees", [this](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError("Invalid JSON: " + err, 400); return; }
        std::lock_guard<std::mutex> lock(manager_.mtx);
        JsonValue out = manager_.addEmployee(Employee::fromJson(body), true);
        if (!out.getBool("success", false)) { res.setError(out.getString("error"), 400); return; }
        res.setOk(out, 201);
    });

    server_.put("/api/employees/:id", [this](const HttpServer::Request& req, HttpServer::Response& res) {
        int id = 0;
        if (!parseId(req.getParam("id"), id) || id <= 0) { res.setError("Invalid Employee ID.", 400); return; }
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError("Invalid JSON: " + err, 400); return; }
        std::lock_guard<std::mutex> lock(manager_.mtx);
        JsonValue out = manager_.updateEmployee(id, Employee::fromJson(body), true);
        if (!out.getBool("success", false)) { res.setError(out.getString("error"), 400); return; }
        res.setOk(out);
    });

    server_.del("/api/employees/:id", [this](const HttpServer::Request& req, HttpServer::Response& res) {
        int id = 0;
        if (!parseId(req.getParam("id"), id) || id <= 0) { res.setError("Invalid Employee ID.", 400); return; }
        std::lock_guard<std::mutex> lock(manager_.mtx);
        JsonValue out = manager_.deleteEmployee(id, true);
        if (!out.getBool("success", false)) { res.setError(out.getString("error"), 404); return; }
        res.setOk(out);
    });

    server_.get("/api/avl", [this](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.getAvlState());
    });

    server_.post("/api/avl/preset", [this](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err, 400); return; }
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.runAvlPreset(body.getString("preset", "LL")));
    });

    server_.get("/api/redblack", [this](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.getRbtState());
    });

    server_.post("/api/redblack/preset", [this](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err, 400); return; }
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.runRbtPreset(body.getString("preset", "RED_UNCLE")));
    });

    server_.get("/api/bst", [this](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.getBstState());
    });

    server_.get("/api/hash", [this](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.getHashState());
    });

    server_.get("/api/history", [this](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.getHistoryState());
    });

    server_.get("/api/range", [this](const HttpServer::Request& req, HttpServer::Response& res) {
        int minId = 0, maxId = 0;
        if (!parseId(req.getQuery("min", "0"), minId) || !parseId(req.getQuery("max", "999999"), maxId)) {
            res.setError("Invalid min or max query parameter.", 400);
            return;
        }
        std::lock_guard<std::mutex> lock(manager_.mtx);
        JsonValue out = manager_.rangeQuery(minId, maxId);
        if (!out.getBool("success", false)) { res.setError(out.getString("error"), 400); return; }
        res.setOk(out);
    });

    server_.get("/api/departments", [this](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.getDepartmentReport());
    });

    server_.get("/api/batch", [this](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.getQueueState());
    });

    server_.post("/api/batch", [this](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err, 400); return; }
        std::lock_guard<std::mutex> lock(manager_.mtx);
        std::string action = body.getString("action", "enqueue");
        if (action == "process") {
            res.setOk(manager_.processBatchQueue());
        } else if (action == "clear") {
            res.setOk(manager_.clearBatchQueue());
        } else {
            JsonValue out = manager_.enqueueBatchOp(
                body.getString("type", "INSERT"),
                body.getInt("targetId", 0),
                Employee::fromJson(body.has("employee") ? body.get("employee") : body));
            if (!out.getBool("success", false)) { res.setError(out.getString("error"), 400); return; }
            res.setOk(out, 201);
        }
    });

    server_.get("/api/metrics", [this](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.getMetrics());
    });

    server_.post("/api/benchmark", [this](const HttpServer::Request& req, HttpServer::Response& res) {
        JsonValue body; std::string err;
        if (!req.parseJson(body, err)) { res.setError(err, 400); return; }
        int count = body.getInt("count", 1000);
        std::string pattern = body.getString("pattern", "random");
        res.setOk(manager_.runBenchmark(count, pattern));
    });

    server_.post("/api/reset", [this](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(manager_.mtx);
        manager_.loadSampleDataset(true);
        res.setOk(manager_.getMetrics());
    });

    server_.get("/api/validate", [this](const HttpServer::Request&, HttpServer::Response& res) {
        std::lock_guard<std::mutex> lock(manager_.mtx);
        res.setOk(manager_.getValidation());
    });

    server_.get("/api/tests", [this](const HttpServer::Request&, HttpServer::Response& res) {
        res.setOk(manager_.runTestSuite());
    });
}

bool ApiServer::start(const std::string& host, int port) {
    return server_.listen(host, port);
}

} // namespace ads
