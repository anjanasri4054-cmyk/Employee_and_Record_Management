#ifndef ADS_TRACE_EVENT_H
#define ADS_TRACE_EVENT_H

#include <string>
#include <vector>
#include "Json.h"

namespace ads {

// Structured algorithm event returned by real C++ implementations
// so the frontend can replay exact step-by-step execution without faking anything.
struct TraceEvent {
    int step = 0;
    std::string action;      // e.g., VISIT, COMPARE, INSERT, ROTATE_LL, RECOLOR, DELETE, FOUND, VIOLATION
    std::string detail;
    int nodeId = -1;
    std::vector<int> path;
    JsonValue snapshot;      // Optional tree snapshot at this step for accurate replay
    std::string snapshotScope;
    int snapshotTarget = -1;

    JsonValue toJson() const {
        JsonValue obj = JsonValue::object();
        obj.set("step", step);
        obj.set("action", action);
        obj.set("detail", detail);
        if (nodeId >= 0) obj.set("nodeId", nodeId);
        if (!path.empty()) {
            JsonValue p = JsonValue::array();
            for (int v : path) p.push(v);
            obj.set("path", p);
        }
        if (!snapshot.isNull()) obj.set("snapshot", snapshot);
        if (!snapshotScope.empty()) obj.set("snapshotScope", snapshotScope);
        if (snapshotTarget >= 0) obj.set("snapshotTarget", snapshotTarget);
        return obj;
    }
};

struct OperationMetrics {
    bool found = false;
    bool success = false;
    std::string message;
    int comparisons = 0;
    int nodesVisited = 0;
    int rotations = 0;
    int recolorings = 0;
    int heightBefore = 0;
    int heightAfter = 0;
    double elapsedMicros = 0.0;
    std::vector<int> searchPath;
    std::vector<std::string> balancingEvents;
    std::vector<TraceEvent> events;
    bool recordSnapshots = false;

    void addEvent(const std::string& action, const std::string& detail, int nodeId = -1,
                  const JsonValue& snap = JsonValue(nullptr), const std::string& snapScope = "",
                  int snapTarget = -1) {
        TraceEvent ev;
        ev.step = static_cast<int>(events.size()) + 1;
        ev.action = action;
        ev.detail = detail;
        ev.nodeId = nodeId;
        ev.path = searchPath;
        ev.snapshot = snap;
        if (!snap.isNull()) {
            ev.snapshotScope = snapScope;
            ev.snapshotTarget = snapTarget;
        }
        events.push_back(ev);
    }

    JsonValue toJson() const {
        JsonValue obj = JsonValue::object();
        obj.set("found", found);
        obj.set("success", success);
        obj.set("message", message);
        obj.set("comparisons", comparisons);
        obj.set("nodesVisited", nodesVisited);
        obj.set("rotations", rotations);
        obj.set("recolorings", recolorings);
        obj.set("heightBefore", heightBefore);
        obj.set("heightAfter", heightAfter);
        obj.set("elapsedMicros", elapsedMicros);

        JsonValue p = JsonValue::array();
        for (int v : searchPath) p.push(v);
        obj.set("searchPath", p);

        JsonValue be = JsonValue::array();
        for (const auto& s : balancingEvents) be.push(s);
        obj.set("balancingEvents", be);

        JsonValue evs = JsonValue::array();
        for (const auto& e : events) evs.push(e.toJson());
        obj.set("events", evs);
        return obj;
    }
};

struct ValidationResult {
    bool valid = true;
    std::string structure;
    int nodeCount = 0;
    int height = 0;
    int blackHeight = -1; // Used for Red-Black Tree validation
    std::vector<std::string> checks;
    std::vector<std::string> errors;

    JsonValue toJson() const {
        JsonValue obj = JsonValue::object();
        obj.set("valid", valid);
        obj.set("structure", structure);
        obj.set("nodeCount", nodeCount);
        obj.set("height", height);
        if (blackHeight >= 0) obj.set("blackHeight", blackHeight);

        JsonValue c = JsonValue::array();
        for (const auto& s : checks) c.push(s);
        obj.set("checks", c);

        JsonValue e = JsonValue::array();
        for (const auto& s : errors) e.push(s);
        obj.set("errors", e);
        return obj;
    }
};

} // namespace ads

#endif // ADS_TRACE_EVENT_H
