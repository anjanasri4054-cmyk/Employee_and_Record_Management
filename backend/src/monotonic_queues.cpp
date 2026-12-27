#include "../include/monotonic_queues.hpp"
#include "../include/stacks.hpp"

// ==================== ArrayQueue (Circular Buffer) ====================
ArrayQueue::ArrayQueue(int capacity)
    : data_(nullptr), front_(0), rear_(-1), count_(0), capacity_(capacity < 2 ? 8 : capacity) {
    data_ = new int[capacity_];
    for (int i = 0; i < capacity_; ++i) data_[i] = 0;
}

ArrayQueue::~ArrayQueue() { delete[] data_; }

bool ArrayQueue::enqueue(int value, std::string& error, SimTrace* trace) {
    if (isFull()) {
        error = "Queue Overflow! Circular array queue is full (capacity=" + std::to_string(capacity_) + ").";
        if (trace) trace->add("OVERFLOW", error, value);
        return false;
    }
    rear_ = (rear_ + 1) % capacity_;
    data_[rear_] = value;
    ++count_;
    if (trace) trace->add("ENQUEUE", "Enqueued " + std::to_string(value) + " at rear index " + std::to_string(rear_) + " (front=" + std::to_string(front_) + ")", value);
    return true;
}

bool ArrayQueue::dequeue(int& outVal, std::string& error, SimTrace* trace) {
    if (isEmpty()) {
        error = "Queue Underflow! Array queue is empty.";
        if (trace) trace->add("UNDERFLOW", error);
        return false;
    }
    outVal = data_[front_];
    front_ = (front_ + 1) % capacity_;
    --count_;
    if (trace) trace->add("DEQUEUE", "Dequeued " + std::to_string(outVal) + ". New front index=" + std::to_string(front_), outVal);
    return true;
}

bool ArrayQueue::peekFront(int& outVal, std::string& error) const {
    if (isEmpty()) { error = "Queue is empty."; return false; }
    outVal = data_[front_];
    return true;
}

void ArrayQueue::clear() { front_ = 0; rear_ = -1; count_ = 0; }

JsonValue ArrayQueue::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "array_circular");
    obj.set("capacity", capacity_);
    obj.set("size", count_);
    obj.set("frontIndex", isEmpty() ? -1 : front_);
    obj.set("rearIndex", isEmpty() ? -1 : rear_);
    obj.set("isEmpty", isEmpty());
    obj.set("isFull", isFull());
    if (!isEmpty()) {
        obj.set("front", data_[front_]);
        obj.set("rear", data_[rear_]);
    }
    JsonValue items = JsonValue::array();
    for (int i = 0; i < count_; ++i) {
        items.push(data_[(front_ + i) % capacity_]);
    }
    obj.set("items", items);
    return obj;
}

// ==================== LinkedQueue ====================
LinkedQueue::LinkedQueue() : front_(nullptr), rear_(nullptr), size_(0) {}

LinkedQueue::~LinkedQueue() { clear(); }

void LinkedQueue::enqueue(int value, SimTrace* trace) {
    Node* node = new Node(value);
    if (!rear_) {
        front_ = rear_ = node;
    } else {
        rear_->next = node;
        rear_ = node;
    }
    ++size_;
    if (trace) trace->add("ENQUEUE", "Linked new rear node(" + std::to_string(value) + ").", value);
}

bool LinkedQueue::dequeue(int& outVal, std::string& error, SimTrace* trace) {
    if (!front_) {
        error = "Queue Underflow! Linked queue is empty.";
        if (trace) trace->add("UNDERFLOW", error);
        return false;
    }
    Node* tmp = front_;
    outVal = tmp->value;
    front_ = front_->next;
    if (!front_) rear_ = nullptr;
    delete tmp;
    --size_;
    if (trace) trace->add("DEQUEUE", "Dequeued front node(" + std::to_string(outVal) + ").", outVal);
    return true;
}

bool LinkedQueue::peekFront(int& outVal, std::string& error) const {
    if (!front_) { error = "Queue is empty."; return false; }
    outVal = front_->value;
    return true;
}

void LinkedQueue::clear() {
    while (front_) {
        Node* nxt = front_->next;
        delete front_;
        front_ = nxt;
    }
    rear_ = nullptr;
    size_ = 0;
}

JsonValue LinkedQueue::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "linked");
    obj.set("size", size_);
    obj.set("isEmpty", isEmpty());
    if (front_) obj.set("front", front_->value);
    if (rear_) obj.set("rear", rear_->value);
    JsonValue items = JsonValue::array();
    Node* cur = front_;
    while (cur) { items.push(cur->value); cur = cur->next; }
    obj.set("items", items);
    return obj;
}

// ==================== StackUsingQueues ====================
void StackUsingQueues::push(int value, SimTrace* trace) {
    q2_.enqueue(value);
    if (trace) trace->add("ENQUEUE_Q2", "Enqueued " + std::to_string(value) + " into helper queue Q2.", value);
    std::string err;
    int moved = 0;
    while (!q1_.isEmpty()) {
        q1_.dequeue(moved, err);
        q2_.enqueue(moved);
        if (trace) trace->add("ROTATE", "Moved " + std::to_string(moved) + " from Q1 -> Q2 to keep newest item at front.", moved);
    }
    // Transfer back to q1_ so q1_ always stores stack top at its front
    while (!q2_.isEmpty()) {
        q2_.dequeue(moved, err);
        q1_.enqueue(moved);
    }
    if (trace) trace->add("READY", "Q1 now has newest element " + std::to_string(value) + " at its front (stack top).", value);
}

bool StackUsingQueues::pop(int& outVal, std::string& error, SimTrace* trace) {
    if (q1_.isEmpty()) {
        error = "Stack-via-Queues Underflow! Structure is empty.";
        if (trace) trace->add("UNDERFLOW", error);
        return false;
    }
    bool ok = q1_.dequeue(outVal, error);
    if (ok && trace) trace->add("POP", "Dequeued front of Q1 as LIFO top: " + std::to_string(outVal), outVal);
    return ok;
}

bool StackUsingQueues::top(int& outVal, std::string& error) const {
    return q1_.peekFront(outVal, error);
}

void StackUsingQueues::clear() {
    q1_.clear();
    q2_.clear();
}

JsonValue StackUsingQueues::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "stack_using_queues");
    obj.set("size", size());
    obj.set("q1", q1_.toJson());
    return obj;
}

// ==================== QueueUsingStacks ====================
QueueUsingStacks::QueueUsingStacks() : inTop_(nullptr), outTop_(nullptr), inSize_(0), outSize_(0) {}

QueueUsingStacks::~QueueUsingStacks() { clear(); }

void QueueUsingStacks::pushNode(Node*& top, int& sz, int val) {
    top = new Node(val, top);
    ++sz;
}

bool QueueUsingStacks::popNode(Node*& top, int& sz, int& out) {
    if (!top) return false;
    Node* tmp = top;
    out = tmp->value;
    top = top->next;
    delete tmp;
    --sz;
    return true;
}

void QueueUsingStacks::freeStack(Node*& top, int& sz) {
    while (top) {
        Node* nxt = top->next;
        delete top;
        top = nxt;
    }
    sz = 0;
}

void QueueUsingStacks::transfer(SimTrace* trace) {
    int val = 0;
    while (popNode(inTop_, inSize_, val)) {
        pushNode(outTop_, outSize_, val);
        if (trace) trace->add("TRANSFER", "Moved " + std::to_string(val) + " from In-Stack -> Out-Stack (reverses order to FIFO).", val);
    }
}

void QueueUsingStacks::enqueue(int value, SimTrace* trace) {
    pushNode(inTop_, inSize_, value);
    if (trace) trace->add("ENQUEUE", "Pushed " + std::to_string(value) + " onto In-Stack (O(1)).", value);
}

bool QueueUsingStacks::dequeue(int& outVal, std::string& error, SimTrace* trace) {
    if (isEmpty()) {
        error = "Queue-via-Stacks Underflow! Both stacks are empty.";
        if (trace) trace->add("UNDERFLOW", error);
        return false;
    }
    if (!outTop_) transfer(trace);
    popNode(outTop_, outSize_, outVal);
    if (trace) trace->add("DEQUEUE", "Popped " + std::to_string(outVal) + " from Out-Stack (oldest element).", outVal);
    return true;
}

void QueueUsingStacks::clear() {
    freeStack(inTop_, inSize_);
    freeStack(outTop_, outSize_);
}

JsonValue QueueUsingStacks::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "queue_using_stacks");
    obj.set("size", size());
    JsonValue inArr = JsonValue::array();
    for (Node* c = inTop_; c; c = c->next) inArr.push(c->value);
    JsonValue outArr = JsonValue::array();
    for (Node* c = outTop_; c; c = c->next) outArr.push(c->value);
    obj.set("inStackTopFirst", inArr);
    obj.set("outStackTopFirst", outArr);
    return obj;
}

// ==================== Monotonic Stack Algorithms ====================
namespace MonotonicAlgorithms {

JsonValue nextGreaterElement(const DynamicArray<int>& arr) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    int n = static_cast<int>(arr.size());
    if (n == 0) { res.set("error", "Input array cannot be empty."); return res; }

    int* ans = new int[n];
    for (int i = 0; i < n; ++i) ans[i] = -1;

    ArrayStack idxStack(n + 2);
    std::string err;
    for (int i = 0; i < n; ++i) {
        int topIdx = 0;
        while (!idxStack.isEmpty() && idxStack.peek(topIdx, err) && arr[topIdx] < arr[i]) {
            idxStack.pop(topIdx, err);
            ans[topIdx] = arr[i];
            trace.add("RESOLVE", "arr[" + std::to_string(i) + "]=" + std::to_string(arr[i]) + " is the Next Greater Element for arr[" + std::to_string(topIdx) + "]=" + std::to_string(arr[topIdx]));
        }
        idxStack.push(i, err);
        trace.add("PUSH", "Pushed index " + std::to_string(i) + " (value=" + std::to_string(arr[i]) + ") onto monotonic decreasing stack.");
    }

    JsonValue inputJson = JsonValue::array(), ansJson = JsonValue::array();
    for (int i = 0; i < n; ++i) {
        inputJson.push(arr[i]);
        ansJson.push(ans[i]);
    }
    delete[] ans;

    res.set("input", inputJson);
    res.set("result", ansJson);
    res.set("steps", trace.toJson());
    return res;
}

JsonValue nextSmallerElement(const DynamicArray<int>& arr) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    int n = static_cast<int>(arr.size());
    if (n == 0) { res.set("error", "Input array cannot be empty."); return res; }

    int* ans = new int[n];
    for (int i = 0; i < n; ++i) ans[i] = -1;

    ArrayStack idxStack(n + 2);
    std::string err;
    for (int i = 0; i < n; ++i) {
        int topIdx = 0;
        while (!idxStack.isEmpty() && idxStack.peek(topIdx, err) && arr[topIdx] > arr[i]) {
            idxStack.pop(topIdx, err);
            ans[topIdx] = arr[i];
            trace.add("RESOLVE", "arr[" + std::to_string(i) + "]=" + std::to_string(arr[i]) + " is the Next Smaller Element for arr[" + std::to_string(topIdx) + "]=" + std::to_string(arr[topIdx]));
        }
        idxStack.push(i, err);
        trace.add("PUSH", "Pushed index " + std::to_string(i) + " (value=" + std::to_string(arr[i]) + ") onto monotonic increasing stack.");
    }

    JsonValue inputJson = JsonValue::array(), ansJson = JsonValue::array();
    for (int i = 0; i < n; ++i) {
        inputJson.push(arr[i]);
        ansJson.push(ans[i]);
    }
    delete[] ans;

    res.set("input", inputJson);
    res.set("result", ansJson);
    res.set("steps", trace.toJson());
    return res;
}

} // namespace MonotonicAlgorithms
