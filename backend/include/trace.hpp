#ifndef TRACE_HPP
#define TRACE_HPP

#include <string>
#include "dynamic_array.hpp"
#include "json.hpp"

// Structured step record returned by every C++ simulation endpoint.
struct SimStep {
    int stepNumber;
    std::string action;
    std::string detail;
    int highlightId;
    JsonValue snapshot;

    SimStep() : stepNumber(0), highlightId(-1), snapshot(nullptr) {}
    SimStep(int num, const std::string& act, const std::string& det,
            int hl = -1, const JsonValue& snap = JsonValue(nullptr))
        : stepNumber(num), action(act), detail(det), highlightId(hl), snapshot(snap) {}

    JsonValue toJson() const {
        JsonValue obj = JsonValue::object();
        obj.set("step", stepNumber);
        obj.set("action", action);
        obj.set("detail", detail);
        if (highlightId >= 0) obj.set("highlightId", highlightId);
        if (!snapshot.isNull()) obj.set("snapshot", snapshot);
        return obj;
    }
};

// Accumulator for step-by-step execution traces.
class SimTrace {
private:
    DynamicArray<SimStep> steps_;

public:
    void add(const std::string& action, const std::string& detail,
             int highlightId = -1, const JsonValue& snapshot = JsonValue(nullptr)) {
        steps_.pushBack(SimStep(static_cast<int>(steps_.size()) + 1, action, detail, highlightId, snapshot));
    }

    void clear() { steps_.clear(); }
    size_t size() const { return steps_.size(); }
    const SimStep& operator[](size_t i) const { return steps_[i]; }

    JsonValue toJson() const {
        JsonValue arr = JsonValue::array();
        for (size_t i = 0; i < steps_.size(); ++i) {
            arr.push(steps_[i].toJson());
        }
        return arr;
    }
};

#endif // TRACE_HPP
