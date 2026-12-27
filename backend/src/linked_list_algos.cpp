#include "../include/linked_list_algos.hpp"
#include <cctype>
#include <sstream>

namespace {

struct IntNode {
    int val;
    IntNode* next;
    explicit IntNode(int v, IntNode* n = nullptr) : val(v), next(n) {}
};

struct MultiNode {
    int val;
    MultiNode* next;
    MultiNode* child;
    explicit MultiNode(int v) : val(v), next(nullptr), child(nullptr) {}
};

IntNode* buildList(const DynamicArray<int>& vals) {
    IntNode dummy(0);
    IntNode* tail = &dummy;
    for (size_t i = 0; i < vals.size(); ++i) {
        tail->next = new IntNode(vals[i]);
        tail = tail->next;
    }
    return dummy.next;
}

void freeList(IntNode* head) {
    while (head) {
        IntNode* nxt = head->next;
        delete head;
        head = nxt;
    }
}

JsonValue listToJson(IntNode* head) {
    JsonValue arr = JsonValue::array();
    int guard = 0;
    while (head && guard < 200) {
        arr.push(head->val);
        head = head->next;
        ++guard;
    }
    return arr;
}

void insertionSort(DynamicArray<int>& a) {
    for (size_t i = 1; i < a.size(); ++i) {
        int key = a[i];
        int j = static_cast<int>(i) - 1;
        while (j >= 0 && a[j] > key) {
            a[j + 1] = a[j];
            --j;
        }
        a[j + 1] = key;
    }
}

// Parse simple nested spec like: "1,2[7,8[11,12],9],3,4"
MultiNode* parseMultiSpec(const std::string& s, size_t& pos) {
    MultiNode dummy(0);
    MultiNode* tail = &dummy;
    while (pos < s.size()) {
        while (pos < s.size() && (s[pos] == ' ' || s[pos] == ',' || s[pos] == '\t')) ++pos;
        if (pos >= s.size() || s[pos] == ']') break;
        bool neg = false;
        if (s[pos] == '-') { neg = true; ++pos; }
        if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos]))) {
            ++pos;
            continue;
        }
        int val = 0;
        while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) {
            val = val * 10 + (s[pos] - '0');
            ++pos;
        }
        if (neg) val = -val;
        MultiNode* node = new MultiNode(val);
        tail->next = node;
        tail = node;
        while (pos < s.size() && s[pos] == ' ') ++pos;
        if (pos < s.size() && s[pos] == '[') {
            ++pos;
            node->child = parseMultiSpec(s, pos);
            if (pos < s.size() && s[pos] == ']') ++pos;
        }
    }
    return dummy.next;
}

void freeMulti(MultiNode* head) {
    while (head) {
        if (head->child) freeMulti(head->child);
        MultiNode* nxt = head->next;
        delete head;
        head = nxt;
    }
}

JsonValue multiToJson(MultiNode* head) {
    JsonValue arr = JsonValue::array();
    while (head) {
        JsonValue n = JsonValue::object();
        n.set("val", head->val);
        if (head->child) n.set("child", multiToJson(head->child));
        arr.push(n);
        head = head->next;
    }
    return arr;
}

// Custom pointer-based flattening using recursion & tail tracking (no STL stack)
MultiNode* flattenRec(MultiNode* head, SimTrace& trace) {
    MultiNode* cur = head;
    MultiNode* last = head;
    while (cur) {
        MultiNode* nxt = cur->next;
        if (cur->child) {
            trace.add("EXPAND_CHILD", "Node " + std::to_string(cur->val) + " has a child list starting at " + std::to_string(cur->child->val) + ". Flattening child first.", cur->val);
            MultiNode* childHead = cur->child;
            MultiNode* childTail = flattenRec(childHead, trace);
            cur->next = childHead;
            cur->child = nullptr;
            if (childTail) {
                childTail->next = nxt;
                last = childTail;
            }
            trace.add("SPLICE", "Spliced flattened child chain after node " + std::to_string(cur->val) + ".", cur->val);
        } else {
            last = cur;
        }
        cur = nxt;
    }
    return last;
}

} // anonymous namespace

namespace LinkedListAlgorithms {

JsonValue reverseList(const DynamicArray<int>& values) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    IntNode* head = buildList(values);
    res.set("original", listToJson(head));

    IntNode* prev = nullptr;
    IntNode* cur = head;
    while (cur) {
        IntNode* nxt = cur->next;
        std::string prevStr = prev ? std::to_string(prev->val) : "NULL";
        cur->next = prev;
        trace.add("REVERSE_PTR", "Set node(" + std::to_string(cur->val) + ")->next = " + prevStr, cur->val);
        prev = cur;
        cur = nxt;
    }
    head = prev;
    res.set("reversed", listToJson(head));
    res.set("steps", trace.toJson());
    freeList(head);
    return res;
}

JsonValue floydCycleDetection(const DynamicArray<int>& values, int cycleIndex) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    if (values.empty()) {
        res.set("error", "Provide at least one node value.");
        return res;
    }

    int n = static_cast<int>(values.size());
    IntNode** nodes = new IntNode*[n];
    for (int i = 0; i < n; ++i) nodes[i] = new IntNode(values[i]);
    for (int i = 0; i + 1 < n; ++i) nodes[i]->next = nodes[i + 1];

    bool hasCycleInjected = (cycleIndex >= 0 && cycleIndex < n);
    if (hasCycleInjected) {
        nodes[n - 1]->next = nodes[cycleIndex];
        trace.add("SETUP", "Tail node(" + std::to_string(nodes[n - 1]->val) + ")->next points back to index " + std::to_string(cycleIndex) + " (val=" + std::to_string(nodes[cycleIndex]->val) + ").");
    } else {
        trace.add("SETUP", "Constructed acyclic linked list ending at NULL.");
    }

    IntNode* slow = nodes[0];
    IntNode* fast = nodes[0];
    bool detected = false;
    int meetingVal = -1;
    int stepLimit = n * 4 + 5;
    int iter = 0;

    while (fast && fast->next && iter < stepLimit) {
        slow = slow->next;
        fast = fast->next->next;
        ++iter;
        std::string fastStr = fast ? std::to_string(fast->val) : "NULL";
        trace.add("MOVE", "Step " + std::to_string(iter) + ": slow -> " + std::to_string(slow->val) + ", fast -> " + fastStr, slow->val);
        if (slow == fast) {
            detected = true;
            meetingVal = slow->val;
            trace.add("CYCLE_FOUND", "Tortoise (slow) and Hare (fast) met at node " + std::to_string(meetingVal) + "! Cycle confirmed.", meetingVal);
            break;
        }
    }

    int cycleStartIdx = -1;
    if (detected) {
        IntNode* p1 = nodes[0];
        IntNode* p2 = slow;
        while (p1 != p2) {
            p1 = p1->next;
            p2 = p2->next;
        }
        for (int i = 0; i < n; ++i) {
            if (nodes[i] == p1) { cycleStartIdx = i; break; }
        }
        trace.add("CYCLE_START", "Reset one pointer to head and advance both by 1. They meet at cycle entry index " + std::to_string(cycleStartIdx) + " (val=" + std::to_string(p1->val) + ").", p1->val);
    } else {
        trace.add("NO_CYCLE", "Fast pointer reached NULL. No cycle exists in the linked list.");
    }

    JsonValue arr = JsonValue::array();
    for (int i = 0; i < n; ++i) arr.push(values[i]);

    res.set("nodes", arr);
    res.set("cycleIndex", hasCycleInjected ? cycleIndex : -1);
    res.set("cycleDetected", detected);
    if (detected) {
        res.set("meetingValue", meetingVal);
        res.set("entryIndex", cycleStartIdx);
    }
    res.set("steps", trace.toJson());

    for (int i = 0; i < n; ++i) delete nodes[i];
    delete[] nodes;
    return res;
}

JsonValue mergeTwoSorted(const DynamicArray<int>& listA, const DynamicArray<int>& listB) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    DynamicArray<int> sortedA = listA;
    DynamicArray<int> sortedB = listB;
    insertionSort(sortedA);
    insertionSort(sortedB);

    IntNode* a = buildList(sortedA);
    IntNode* b = buildList(sortedB);
    res.set("listA", listToJson(a));
    res.set("listB", listToJson(b));

    IntNode dummy(0);
    IntNode* tail = &dummy;
    while (a && b) {
        if (a->val <= b->val) {
            trace.add("PICK_A", "Compare " + std::to_string(a->val) + " <= " + std::to_string(b->val) + " -> pick from List A.", a->val);
            tail->next = a;
            a = a->next;
        } else {
            trace.add("PICK_B", "Compare " + std::to_string(a->val) + " > " + std::to_string(b->val) + " -> pick from List B.", b->val);
            tail->next = b;
            b = b->next;
        }
        tail = tail->next;
    }
    if (a) {
        trace.add("ATTACH_A", "Attach remaining nodes from List A starting at " + std::to_string(a->val), a->val);
        tail->next = a;
    } else if (b) {
        trace.add("ATTACH_B", "Attach remaining nodes from List B starting at " + std::to_string(b->val), b->val);
        tail->next = b;
    }

    res.set("merged", listToJson(dummy.next));
    res.set("steps", trace.toJson());
    freeList(dummy.next);
    return res;
}

JsonValue findIntersection(const DynamicArray<int>& prefixA,
                           const DynamicArray<int>& prefixB,
                           const DynamicArray<int>& sharedTail) {
    JsonValue res = JsonValue::object();
    SimTrace trace;

    IntNode* shared = buildList(sharedTail);
    IntNode* headA = buildList(prefixA);
    IntNode* headB = buildList(prefixB);

    if (!headA) headA = shared;
    else {
        IntNode* t = headA;
        while (t->next) t = t->next;
        t->next = shared;
    }

    if (!headB) headB = shared;
    else {
        IntNode* t = headB;
        while (t->next) t = t->next;
        t->next = shared;
    }

    res.set("listA", listToJson(headA));
    res.set("listB", listToJson(headB));

    IntNode* pA = headA;
    IntNode* pB = headB;
    int steps = 0;
    while (pA != pB && steps < 200) {
        std::string aStr = pA ? std::to_string(pA->val) : "NULL->headB";
        std::string bStr = pB ? std::to_string(pB->val) : "NULL->headA";
        trace.add("ADVANCE", "pA=" + aStr + ", pB=" + bStr);
        pA = pA ? pA->next : headB;
        pB = pB ? pB->next : headA;
        ++steps;
    }

    bool found = (pA != nullptr && pA == pB);
    if (found) {
        trace.add("FOUND", "Pointers reference the exact same node address (value=" + std::to_string(pA->val) + ")!", pA->val);
    } else {
        trace.add("NOT_FOUND", "Both pointers reached NULL with no shared node.");
    }

    res.set("found", found);
    if (found) res.set("intersectionValue", pA->val);
    res.set("steps", trace.toJson());

    // Free prefixes carefully without double-freeing shared tail
    IntNode* cur = headA;
    while (cur && cur != shared) { IntNode* n = cur->next; delete cur; cur = n; }
    cur = headB;
    while (cur && cur != shared) { IntNode* n = cur->next; delete cur; cur = n; }
    freeList(shared);
    return res;
}

JsonValue addTwoNumbers(const DynamicArray<int>& digitsA, const DynamicArray<int>& digitsB) {
    JsonValue res = JsonValue::object();
    SimTrace trace;

    // Input is most-significant first for readability; reverse into linked lists (LSD first)
    DynamicArray<int> revA = digitsA;
    DynamicArray<int> revB = digitsB;
    revA.reverse();
    revB.reverse();

    IntNode* origA = buildList(revA);
    IntNode* origB = buildList(revB);
    IntNode* a = origA;
    IntNode* b = origB;
    IntNode dummy(0);
    IntNode* tail = &dummy;
    int carry = 0;
    int place = 1;

    while (a || b || carry > 0) {
        int da = a ? a->val : 0;
        int db = b ? b->val : 0;
        int sum = da + db + carry;
        int digit = sum % 10;
        carry = sum / 10;
        tail->next = new IntNode(digit);
        tail = tail->next;
        trace.add("ADD_DIGIT", "Place " + std::to_string(place) + ": " + std::to_string(da) + " + " + std::to_string(db) + " -> digit=" + std::to_string(digit) + ", carry=" + std::to_string(carry), digit);
        if (a) a = a->next;
        if (b) b = b->next;
        place *= 10;
    }

    // Collect result MSB first
    DynamicArray<int> resultDigits;
    IntNode* cur = dummy.next;
    while (cur) { resultDigits.pushBack(cur->val); cur = cur->next; }

    JsonValue aJson = JsonValue::array(), bJson = JsonValue::array(), lsdJson = JsonValue::array(), msbJson = JsonValue::array();
    for (size_t i = 0; i < digitsA.size(); ++i) aJson.push(digitsA[i]);
    for (size_t i = 0; i < digitsB.size(); ++i) bJson.push(digitsB[i]);
    for (size_t i = 0; i < resultDigits.size(); ++i) lsdJson.push(resultDigits[i]);
    for (int i = static_cast<int>(resultDigits.size()) - 1; i >= 0; --i) msbJson.push(resultDigits[i]);

    res.set("digitsA", aJson);
    res.set("digitsB", bJson);
    res.set("resultLSD", lsdJson);
    res.set("resultMSB", msbJson);
    res.set("steps", trace.toJson());

    freeList(dummy.next);
    freeList(origA);
    freeList(origB);
    return res;
}

JsonValue flattenMultilevel(const std::string& spec) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    std::string input = spec.empty() ? "1,2[7,8[11,12],9],3,4[13,14]" : spec;
    size_t pos = 0;
    MultiNode* head = parseMultiSpec(input, pos);
    if (!head) {
        res.set("error", "Invalid multilevel list specification.");
        return res;
    }

    res.set("spec", input);
    res.set("nested", multiToJson(head));
    flattenRec(head, trace);

    JsonValue flat = JsonValue::array();
    MultiNode* cur = head;
    while (cur) {
        flat.push(cur->val);
        cur = cur->next;
    }
    res.set("flattened", flat);
    res.set("steps", trace.toJson());
    freeMulti(head);
    return res;
}

} // namespace LinkedListAlgorithms
