#include "../include/stacks.hpp"
#include <cctype>
#include <cmath>
#include <sstream>

// ==================== ArrayStack ====================
ArrayStack::ArrayStack(int capacity)
    : data_(nullptr), top_(-1), capacity_(capacity < 2 ? 8 : capacity) {
    data_ = new int[capacity_];
}

ArrayStack::~ArrayStack() { delete[] data_; }

bool ArrayStack::push(int value, std::string& error, SimTrace* trace) {
    if (isFull()) {
        error = "Stack Overflow! Array stack reached maximum capacity (" + std::to_string(capacity_) + ").";
        if (trace) trace->add("OVERFLOW", error, value);
        return false;
    }
    data_[++top_] = value;
    if (trace) trace->add("PUSH", "Pushed " + std::to_string(value) + " at index top=" + std::to_string(top_), value);
    return true;
}

bool ArrayStack::pop(int& popped, std::string& error, SimTrace* trace) {
    if (isEmpty()) {
        error = "Stack Underflow! Cannot pop from an empty stack.";
        if (trace) trace->add("UNDERFLOW", error);
        return false;
    }
    popped = data_[top_--];
    if (trace) trace->add("POP", "Popped " + std::to_string(popped) + ". New top index=" + std::to_string(top_), popped);
    return true;
}

bool ArrayStack::peek(int& topVal, std::string& error) const {
    if (isEmpty()) {
        error = "Stack is empty.";
        return false;
    }
    topVal = data_[top_];
    return true;
}

void ArrayStack::clear() { top_ = -1; }

JsonValue ArrayStack::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "array");
    obj.set("capacity", capacity_);
    obj.set("size", size());
    obj.set("topIndex", top_);
    obj.set("isEmpty", isEmpty());
    obj.set("isFull", isFull());
    if (!isEmpty()) obj.set("top", data_[top_]);
    JsonValue arr = JsonValue::array();
    for (int i = 0; i <= top_; ++i) arr.push(data_[i]);
    obj.set("items", arr);
    return obj;
}

// ==================== LinkedStack ====================
LinkedStack::LinkedStack() : top_(nullptr), size_(0) {}

LinkedStack::~LinkedStack() { clear(); }

void LinkedStack::push(int value, SimTrace* trace) {
    top_ = new Node(value, top_);
    ++size_;
    if (trace) trace->add("PUSH", "Allocated new node(" + std::to_string(value) + ") and linked to previous top.", value);
}

bool LinkedStack::pop(int& popped, std::string& error, SimTrace* trace) {
    if (!top_) {
        error = "Stack Underflow! Linked stack is empty.";
        if (trace) trace->add("UNDERFLOW", error);
        return false;
    }
    Node* tmp = top_;
    popped = tmp->value;
    top_ = top_->next;
    delete tmp;
    --size_;
    if (trace) trace->add("POP", "Popped and freed node(" + std::to_string(popped) + ").", popped);
    return true;
}

bool LinkedStack::peek(int& topVal, std::string& error) const {
    if (!top_) { error = "Stack is empty."; return false; }
    topVal = top_->value;
    return true;
}

void LinkedStack::clear() {
    while (top_) {
        Node* nxt = top_->next;
        delete top_;
        top_ = nxt;
    }
    size_ = 0;
}

JsonValue LinkedStack::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "linked");
    obj.set("size", size_);
    obj.set("isEmpty", isEmpty());
    if (top_) obj.set("top", top_->value);
    JsonValue arr = JsonValue::array();
    Node* cur = top_;
    while (cur) { arr.push(cur->value); cur = cur->next; }
    obj.set("itemsTopFirst", arr);
    return obj;
}

// ==================== MinStack ====================
MinStack::MinStack() : top_(nullptr), size_(0) {}

MinStack::~MinStack() { clear(); }

void MinStack::push(int value, SimTrace* trace) {
    int curMin = (!top_ || value < top_->currentMin) ? value : top_->currentMin;
    top_ = new Node(value, curMin, top_);
    ++size_;
    if (trace) trace->add("PUSH", "Pushed " + std::to_string(value) + " | tracked min = " + std::to_string(curMin), value);
}

bool MinStack::pop(int& popped, std::string& error, SimTrace* trace) {
    if (!top_) {
        error = "Min Stack Underflow! Stack is empty.";
        if (trace) trace->add("UNDERFLOW", error);
        return false;
    }
    Node* tmp = top_;
    popped = tmp->value;
    top_ = top_->next;
    delete tmp;
    --size_;
    if (trace) {
        std::string mStr = top_ ? std::to_string(top_->currentMin) : "none";
        trace->add("POP", "Popped " + std::to_string(popped) + " | new O(1) min = " + mStr, popped);
    }
    return true;
}

bool MinStack::top(int& val, std::string& error) const {
    if (!top_) { error = "Min Stack is empty."; return false; }
    val = top_->value;
    return true;
}

bool MinStack::getMin(int& minVal, std::string& error) const {
    if (!top_) { error = "Min Stack is empty."; return false; }
    minVal = top_->currentMin;
    return true;
}

void MinStack::clear() {
    while (top_) {
        Node* nxt = top_->next;
        delete top_;
        top_ = nxt;
    }
    size_ = 0;
}

JsonValue MinStack::toJson() const {
    JsonValue obj = JsonValue::object();
    obj.set("type", "min_stack");
    obj.set("size", size_);
    obj.set("isEmpty", isEmpty());
    if (top_) {
        obj.set("top", top_->value);
        obj.set("min", top_->currentMin);
    }
    JsonValue arr = JsonValue::array();
    Node* cur = top_;
    while (cur) {
        JsonValue n = JsonValue::object();
        n.set("value", cur->value);
        n.set("minAtNode", cur->currentMin);
        arr.push(n);
        cur = cur->next;
    }
    obj.set("itemsTopFirst", arr);
    return obj;
}

// ==================== StackAlgorithms ====================
namespace {

struct CharNode {
    char c;
    CharNode* next;
    CharNode(char ch, CharNode* n = nullptr) : c(ch), next(n) {}
};

class CharStack {
    CharNode* top_ = nullptr;
public:
    ~CharStack() { while (top_) { CharNode* n = top_->next; delete top_; top_ = n; } }
    bool empty() const { return top_ == nullptr; }
    void push(char c) { top_ = new CharNode(c, top_); }
    char top() const { return top_->c; }
    char pop() { char c = top_->c; CharNode* n = top_; top_ = top_->next; delete n; return c; }
    std::string dump() const {
        std::string s;
        for (CharNode* cur = top_; cur; cur = cur->next) s.push_back(cur->c);
        return s;
    }
};

struct DoubleNode {
    double val;
    DoubleNode* next;
    DoubleNode(double v, DoubleNode* n = nullptr) : val(v), next(n) {}
};

class DoubleStack {
    DoubleNode* top_ = nullptr;
    int size_ = 0;
public:
    ~DoubleStack() { while (top_) { DoubleNode* n = top_->next; delete top_; top_ = n; } }
    bool empty() const { return top_ == nullptr; }
    int size() const { return size_; }
    void push(double v) { top_ = new DoubleNode(v, top_); ++size_; }
    double pop() { double v = top_->val; DoubleNode* n = top_; top_ = top_->next; delete n; --size_; return v; }
};

int precedence(char op) {
    if (op == '^') return 3;
    if (op == '*' || op == '/' || op == '%') return 2;
    if (op == '+' || op == '-') return 1;
    return 0;
}

bool isOperator(char c) {
    return c == '+' || c == '-' || c == '*' || c == '/' || c == '^' || c == '%';
}

bool isRightAssoc(char c) { return c == '^'; }

} // anonymous namespace

namespace StackAlgorithms {

JsonValue infixToPostfix(const std::string& expr) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    CharStack ops;
    std::string output;

    for (size_t i = 0; i < expr.size(); ++i) {
        char c = expr[i];
        if (std::isspace(static_cast<unsigned char>(c))) continue;

        if (std::isalnum(static_cast<unsigned char>(c))) {
            while (i < expr.size() && std::isalnum(static_cast<unsigned char>(expr[i]))) {
                output.push_back(expr[i]);
                ++i;
            }
            --i;
            output.push_back(' ');
            trace.add("OPERAND", "Added operand to output -> \"" + output + "\"");
        } else if (c == '(') {
            ops.push(c);
            trace.add("PUSH", "Pushed '(' onto operator stack. Stack=" + ops.dump());
        } else if (c == ')') {
            while (!ops.empty() && ops.top() != '(') {
                output.push_back(ops.pop());
                output.push_back(' ');
            }
            if (ops.empty()) {
                res.set("error", "Mismatched closing parenthesis ')'.");
                return res;
            }
            ops.pop();
            trace.add("POP_PAREN", "Popped operators until '('. Output=\"" + output + "\"");
        } else if (isOperator(c)) {
            while (!ops.empty() && ops.top() != '(' &&
                   (precedence(ops.top()) > precedence(c) ||
                    (precedence(ops.top()) == precedence(c) && !isRightAssoc(c)))) {
                char popped = ops.pop();
                output.push_back(popped);
                output.push_back(' ');
                trace.add("POP_OP", std::string("Popped higher-precedence operator '") + popped + "' to output.");
            }
            ops.push(c);
            trace.add("PUSH_OP", std::string("Pushed operator '") + c + "'. Stack=" + ops.dump());
        } else {
            res.set("error", std::string("Unsupported character '") + c + "' in expression.");
            return res;
        }
    }

    while (!ops.empty()) {
        if (ops.top() == '(') {
            res.set("error", "Mismatched opening parenthesis '('.");
            return res;
        }
        char p = ops.pop();
        output.push_back(p);
        output.push_back(' ');
        trace.add("DRAIN", std::string("Drained remaining operator '") + p + "'.");
    }

    if (!output.empty() && output.back() == ' ') output.pop_back();
    res.set("input", expr);
    res.set("result", output);
    res.set("steps", trace.toJson());
    return res;
}

JsonValue infixToPrefix(const std::string& expr) {
    JsonValue res = JsonValue::object();
    std::string rev;
    for (int i = static_cast<int>(expr.size()) - 1; i >= 0; --i) {
        char c = expr[i];
        if (c == '(') rev.push_back(')');
        else if (c == ')') rev.push_back('(');
        else rev.push_back(c);
    }

    JsonValue post = infixToPostfix(rev);
    if (post.has("error")) return post;

    // Reverse tokens of postfix string
    std::istringstream iss(post.getString("result"));
    DynamicArray<std::string> tokens;
    std::string tok;
    while (iss >> tok) tokens.pushBack(tok);
    tokens.reverse();

    std::string prefix;
    for (size_t i = 0; i < tokens.size(); ++i) {
        if (i > 0) prefix.push_back(' ');
        prefix += tokens[i];
    }

    SimTrace trace;
    trace.add("REVERSE_INPUT", "Reversed expression & swapped brackets: \"" + rev + "\"");
    trace.add("TO_POSTFIX", "Converted reversed expression to postfix: \"" + post.getString("result") + "\"");
    trace.add("REVERSE_OUTPUT", "Reversed postfix tokens to obtain prefix: \"" + prefix + "\"");

    res.set("input", expr);
    res.set("reversedInput", rev);
    res.set("result", prefix);
    res.set("steps", trace.toJson());
    return res;
}

JsonValue evaluatePostfix(const std::string& expr) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    DoubleStack st;
    std::istringstream iss(expr);
    std::string tok;

    while (iss >> tok) {
        if (tok.size() == 1 && isOperator(tok[0])) {
            if (st.size() < 2) {
                res.set("error", "Invalid postfix expression: insufficient operands for '" + tok + "'.");
                return res;
            }
            double b = st.pop();
            double a = st.pop();
            double r = 0.0;
            switch (tok[0]) {
                case '+': r = a + b; break;
                case '-': r = a - b; break;
                case '*': r = a * b; break;
                case '/':
                    if (std::fabs(b) < 1e-12) { res.set("error", "Division by zero."); return res; }
                    r = a / b;
                    break;
                case '%':
                    if (std::fabs(b) < 1e-12) { res.set("error", "Modulo by zero."); return res; }
                    r = std::fmod(a, b);
                    break;
                case '^': r = std::pow(a, b); break;
            }
            st.push(r);
            std::ostringstream oss;
            oss << a << " " << tok << " " << b << " = " << r << " (pushed result)";
            trace.add("COMPUTE", oss.str());
        } else {
            try {
                double num = std::stod(tok);
                st.push(num);
                trace.add("PUSH", "Pushed operand " + tok);
            } catch (...) {
                res.set("error", "Invalid numeric token '" + tok + "'. Use space-separated numbers and operators.");
                return res;
            }
        }
    }

    if (st.size() != 1) {
        res.set("error", "Invalid postfix expression: stack ended with " + std::to_string(st.size()) + " values.");
        return res;
    }

    double finalVal = st.pop();
    res.set("input", expr);
    res.set("result", finalVal);
    res.set("steps", trace.toJson());
    return res;
}

JsonValue checkBalancedParentheses(const std::string& expr) {
    JsonValue res = JsonValue::object();
    SimTrace trace;
    CharStack st;
    bool balanced = true;
    std::string reason = "All brackets matched properly.";

    auto matches = [](char open, char close) {
        return (open == '(' && close == ')') ||
               (open == '[' && close == ']') ||
               (open == '{' && close == '}');
    };

    for (size_t i = 0; i < expr.size(); ++i) {
        char c = expr[i];
        if (c == '(' || c == '[' || c == '{') {
            st.push(c);
            trace.add("PUSH", std::string("Index ") + std::to_string(i) + ": pushed opening '" + c + "'");
        } else if (c == ')' || c == ']' || c == '}') {
            if (st.empty()) {
                balanced = false;
                reason = std::string("Unmatched closing bracket '") + c + "' at index " + std::to_string(i);
                trace.add("ERROR", reason);
                break;
            }
            char open = st.pop();
            if (!matches(open, c)) {
                balanced = false;
                reason = std::string("Mismatched pair '") + open + "' and '" + c + "' at index " + std::to_string(i);
                trace.add("ERROR", reason);
                break;
            }
            trace.add("MATCH", std::string("Matched '") + open + "' with '" + c + "' at index " + std::to_string(i));
        }
    }

    if (balanced && !st.empty()) {
        balanced = false;
        reason = std::string("Unclosed opening bracket '") + st.top() + "' remaining on stack.";
        trace.add("ERROR", reason);
    }

    res.set("input", expr);
    res.set("balanced", balanced);
    res.set("reason", reason);
    res.set("steps", trace.toJson());
    return res;
}

} // namespace StackAlgorithms
