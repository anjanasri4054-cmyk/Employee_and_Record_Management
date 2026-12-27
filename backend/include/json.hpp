#ifndef JSON_HPP
#define JSON_HPP

#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include "dynamic_array.hpp"

// Lightweight self-contained JSON value, parser, and serializer (header-only).
// Supports null, bool, number, string, array, and object without external dependencies.
class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    struct Pair {
        std::string key;
        JsonValue* value;
        Pair() : value(nullptr) {}
        Pair(const std::string& k, JsonValue* v) : key(k), value(v) {}
    };

private:
    Type type_;
    bool boolVal_;
    double numVal_;
    std::string strVal_;
    DynamicArray<JsonValue> arrVal_;
    DynamicArray<Pair> objVal_;

    void copyFrom(const JsonValue& other) {
        type_ = other.type_;
        boolVal_ = other.boolVal_;
        numVal_ = other.numVal_;
        strVal_ = other.strVal_;
        arrVal_ = other.arrVal_;
        objVal_.clear();
        for (size_t i = 0; i < other.objVal_.size(); ++i) {
            objVal_.pushBack(Pair(other.objVal_[i].key, new JsonValue(*other.objVal_[i].value)));
        }
    }

    void freeObj() {
        for (size_t i = 0; i < objVal_.size(); ++i) {
            delete objVal_[i].value;
            objVal_[i].value = nullptr;
        }
        objVal_.clear();
    }

public:
    JsonValue() : type_(Type::Null), boolVal_(false), numVal_(0.0) {}
    JsonValue(std::nullptr_t) : type_(Type::Null), boolVal_(false), numVal_(0.0) {}
    JsonValue(bool b) : type_(Type::Bool), boolVal_(b), numVal_(0.0) {}
    JsonValue(int n) : type_(Type::Number), boolVal_(false), numVal_(static_cast<double>(n)) {}
    JsonValue(long long n) : type_(Type::Number), boolVal_(false), numVal_(static_cast<double>(n)) {}
    JsonValue(size_t n) : type_(Type::Number), boolVal_(false), numVal_(static_cast<double>(n)) {}
    JsonValue(double n) : type_(Type::Number), boolVal_(false), numVal_(n) {}
    JsonValue(const char* s) : type_(Type::String), boolVal_(false), numVal_(0.0), strVal_(s ? s : "") {}
    JsonValue(const std::string& s) : type_(Type::String), boolVal_(false), numVal_(0.0), strVal_(s) {}

    JsonValue(const JsonValue& other) : type_(Type::Null), boolVal_(false), numVal_(0.0) {
        copyFrom(other);
    }

    JsonValue(JsonValue&& other) noexcept
        : type_(other.type_),
          boolVal_(other.boolVal_),
          numVal_(other.numVal_),
          strVal_(std::move(other.strVal_)),
          arrVal_(std::move(other.arrVal_)),
          objVal_(std::move(other.objVal_)) {
        other.type_ = Type::Null;
    }

    JsonValue& operator=(const JsonValue& other) {
        if (this == &other) return *this;
        freeObj();
        arrVal_.clear();
        copyFrom(other);
        return *this;
    }

    JsonValue& operator=(JsonValue&& other) noexcept {
        if (this == &other) return *this;
        freeObj();
        type_ = other.type_;
        boolVal_ = other.boolVal_;
        numVal_ = other.numVal_;
        strVal_ = std::move(other.strVal_);
        arrVal_ = std::move(other.arrVal_);
        objVal_ = std::move(other.objVal_);
        other.type_ = Type::Null;
        return *this;
    }

    ~JsonValue() {
        freeObj();
    }

    static JsonValue object() {
        JsonValue v;
        v.type_ = Type::Object;
        return v;
    }

    static JsonValue array() {
        JsonValue v;
        v.type_ = Type::Array;
        return v;
    }

    Type type() const { return type_; }
    bool isNull() const { return type_ == Type::Null; }
    bool isBool() const { return type_ == Type::Bool; }
    bool isNumber() const { return type_ == Type::Number; }
    bool isString() const { return type_ == Type::String; }
    bool isArray() const { return type_ == Type::Array; }
    bool isObject() const { return type_ == Type::Object; }

    bool asBool(bool fallback = false) const { return isBool() ? boolVal_ : fallback; }
    double asDouble(double fallback = 0.0) const { return isNumber() ? numVal_ : fallback; }
    int asInt(int fallback = 0) const { return isNumber() ? static_cast<int>(std::llround(numVal_)) : fallback; }
    std::string asString(const std::string& fallback = "") const { return isString() ? strVal_ : fallback; }

    void push(const JsonValue& val) {
        if (type_ != Type::Array) {
            freeObj();
            type_ = Type::Array;
        }
        arrVal_.pushBack(val);
    }

    size_t size() const {
        if (type_ == Type::Array) return arrVal_.size();
        if (type_ == Type::Object) return objVal_.size();
        return 0;
    }

    const JsonValue& at(size_t i) const { return arrVal_.at(i); }
    JsonValue& at(size_t i) { return arrVal_.at(i); }

    bool has(const std::string& key) const {
        if (type_ != Type::Object) return false;
        for (size_t i = 0; i < objVal_.size(); ++i) {
            if (objVal_[i].key == key) return true;
        }
        return false;
    }

    const JsonValue& get(const std::string& key) const {
        static const JsonValue nullVal;
        if (type_ != Type::Object) return nullVal;
        for (size_t i = 0; i < objVal_.size(); ++i) {
            if (objVal_[i].key == key) return *objVal_[i].value;
        }
        return nullVal;
    }

    void set(const std::string& key, const JsonValue& val) {
        if (type_ != Type::Object) {
            arrVal_.clear();
            type_ = Type::Object;
        }
        for (size_t i = 0; i < objVal_.size(); ++i) {
            if (objVal_[i].key == key) {
                *objVal_[i].value = val;
                return;
            }
        }
        objVal_.pushBack(Pair(key, new JsonValue(val)));
    }

    // Convenience typed getters with fallbacks
    int getInt(const std::string& key, int fallback = 0) const {
        const JsonValue& v = get(key);
        if (v.isNumber()) return v.asInt();
        if (v.isString()) {
            try { return std::stoi(v.asString()); } catch (...) { return fallback; }
        }
        return fallback;
    }

    double getDouble(const std::string& key, double fallback = 0.0) const {
        const JsonValue& v = get(key);
        if (v.isNumber()) return v.asDouble();
        if (v.isString()) {
            try { return std::stod(v.asString()); } catch (...) { return fallback; }
        }
        return fallback;
    }

    std::string getString(const std::string& key, const std::string& fallback = "") const {
        const JsonValue& v = get(key);
        if (v.isString()) return v.asString();
        if (v.isNumber()) {
            std::ostringstream oss;
            double d = v.asDouble();
            if (std::floor(d) == d) oss << static_cast<long long>(d);
            else oss << d;
            return oss.str();
        }
        return fallback;
    }

    bool getBool(const std::string& key, bool fallback = false) const {
        const JsonValue& v = get(key);
        if (v.isBool()) return v.asBool();
        if (v.isString()) return v.asString() == "true" || v.asString() == "1";
        return fallback;
    }

    static std::string escapeString(const std::string& s) {
        std::string out;
        out.reserve(s.size() + 4);
        for (unsigned char c : s) {
            switch (c) {
                case '\"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\b': out += "\\b"; break;
                case '\f': out += "\\f"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default:
                    if (c < 0x20) {
                        std::ostringstream hex;
                        hex << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c);
                        out += hex.str();
                    } else {
                        out.push_back(static_cast<char>(c));
                    }
                    break;
            }
        }
        return out;
    }

    std::string stringify() const {
        std::ostringstream oss;
        writeTo(oss);
        return oss.str();
    }

    void writeTo(std::ostream& os) const {
        switch (type_) {
            case Type::Null:
                os << "null";
                break;
            case Type::Bool:
                os << (boolVal_ ? "true" : "false");
                break;
            case Type::Number:
                if (std::isnan(numVal_) || std::isinf(numVal_)) {
                    os << "null";
                } else if (std::fabs(numVal_) < 1e15 && std::floor(numVal_) == numVal_) {
                    os << static_cast<long long>(numVal_);
                } else {
                    os << std::setprecision(10) << numVal_;
                }
                break;
            case Type::String:
                os << '\"' << escapeString(strVal_) << '\"';
                break;
            case Type::Array:
                os << '[';
                for (size_t i = 0; i < arrVal_.size(); ++i) {
                    if (i > 0) os << ',';
                    arrVal_[i].writeTo(os);
                }
                os << ']';
                break;
            case Type::Object:
                os << '{';
                for (size_t i = 0; i < objVal_.size(); ++i) {
                    if (i > 0) os << ',';
                    os << '\"' << escapeString(objVal_[i].key) << "\":";
                    objVal_[i].value->writeTo(os);
                }
                os << '}';
                break;
        }
    }

    // Recursive-descent JSON parser
    static JsonValue parse(const std::string& input) {
        size_t pos = 0;
        skipWs(input, pos);
        if (pos >= input.size()) throw std::runtime_error("Empty JSON input");
        JsonValue result = parseValue(input, pos);
        skipWs(input, pos);
        if (pos != input.size()) throw std::runtime_error("Unexpected trailing characters in JSON");
        return result;
    }

    static bool tryParse(const std::string& input, JsonValue& out, std::string& error) {
        try {
            out = parse(input);
            return true;
        } catch (const std::exception& ex) {
            error = ex.what();
            return false;
        }
    }

private:
    static void skipWs(const std::string& s, size_t& pos) {
        while (pos < s.size() && std::isspace(static_cast<unsigned char>(s[pos]))) ++pos;
    }

    static JsonValue parseValue(const std::string& s, size_t& pos) {
        skipWs(s, pos);
        if (pos >= s.size()) throw std::runtime_error("Unexpected end of JSON");
        char c = s[pos];
        if (c == '{') return parseObject(s, pos);
        if (c == '[') return parseArray(s, pos);
        if (c == '\"') return JsonValue(parseString(s, pos));
        if (c == 't' && s.compare(pos, 4, "true") == 0) { pos += 4; return JsonValue(true); }
        if (c == 'f' && s.compare(pos, 5, "false") == 0) { pos += 5; return JsonValue(false); }
        if (c == 'n' && s.compare(pos, 4, "null") == 0) { pos += 4; return JsonValue(nullptr); }
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) return parseNumber(s, pos);
        throw std::runtime_error(std::string("Invalid JSON token starting with '") + c + "'");
    }

    static std::string parseString(const std::string& s, size_t& pos) {
        if (s[pos] != '\"') throw std::runtime_error("Expected '\"'");
        ++pos;
        std::string out;
        while (pos < s.size()) {
            char c = s[pos++];
            if (c == '\"') return out;
            if (c == '\\') {
                if (pos >= s.size()) throw std::runtime_error("Unterminated escape sequence");
                char e = s[pos++];
                switch (e) {
                    case '\"': out.push_back('\"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    case 'u': {
                        if (pos + 4 > s.size()) throw std::runtime_error("Invalid unicode escape");
                        std::string hex = s.substr(pos, 4);
                        pos += 4;
                        unsigned int code = static_cast<unsigned int>(std::strtoul(hex.c_str(), nullptr, 16));
                        if (code < 0x80) {
                            out.push_back(static_cast<char>(code));
                        } else if (code < 0x800) {
                            out.push_back(static_cast<char>(0xC0 | (code >> 6)));
                            out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                        } else {
                            out.push_back(static_cast<char>(0xE0 | (code >> 12)));
                            out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                            out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                        }
                        break;
                    }
                    default: throw std::runtime_error("Invalid escape character");
                }
            } else {
                out.push_back(c);
            }
        }
        throw std::runtime_error("Unterminated string literal");
    }

    static JsonValue parseNumber(const std::string& s, size_t& pos) {
        size_t start = pos;
        if (s[pos] == '-') ++pos;
        if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos])))
            throw std::runtime_error("Invalid number");
        while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
        if (pos < s.size() && s[pos] == '.') {
            ++pos;
            if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos])))
                throw std::runtime_error("Invalid fractional number");
            while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
        }
        if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) {
            ++pos;
            if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) ++pos;
            if (pos >= s.size() || !std::isdigit(static_cast<unsigned char>(s[pos])))
                throw std::runtime_error("Invalid exponent");
            while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
        }
        double val = std::strtod(s.substr(start, pos - start).c_str(), nullptr);
        return JsonValue(val);
    }

    static JsonValue parseArray(const std::string& s, size_t& pos) {
        ++pos; // skip '['
        JsonValue arr = JsonValue::array();
        skipWs(s, pos);
        if (pos < s.size() && s[pos] == ']') { ++pos; return arr; }
        while (true) {
            arr.push(parseValue(s, pos));
            skipWs(s, pos);
            if (pos >= s.size()) throw std::runtime_error("Unterminated array");
            if (s[pos] == ']') { ++pos; return arr; }
            if (s[pos] != ',') throw std::runtime_error("Expected ',' or ']' in array");
            ++pos;
        }
    }

    static JsonValue parseObject(const std::string& s, size_t& pos) {
        ++pos; // skip '{'
        JsonValue obj = JsonValue::object();
        skipWs(s, pos);
        if (pos < s.size() && s[pos] == '}') { ++pos; return obj; }
        while (true) {
            skipWs(s, pos);
            if (pos >= s.size() || s[pos] != '\"') throw std::runtime_error("Expected string key in object");
            std::string key = parseString(s, pos);
            skipWs(s, pos);
            if (pos >= s.size() || s[pos] != ':') throw std::runtime_error("Expected ':' after object key");
            ++pos;
            obj.set(key, parseValue(s, pos));
            skipWs(s, pos);
            if (pos >= s.size()) throw std::runtime_error("Unterminated object");
            if (s[pos] == '}') { ++pos; return obj; }
            if (s[pos] != ',') throw std::runtime_error("Expected ',' or '}' in object");
            ++pos;
        }
    }
};

#endif // JSON_HPP
