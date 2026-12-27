#ifndef ADS_JSON_H
#define ADS_JSON_H

#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace ads {

// Header-only JSON library used ONLY for HTTP data exchange between C++ backend and JS frontend.
// Does NOT replace any assessed data structure.
class JsonValue {
public:
    enum class Type { Null, Bool, Number, String, Array, Object };

    struct Field {
        std::string key;
        JsonValue* value;
        Field() : value(nullptr) {}
        Field(const std::string& k, JsonValue* v) : key(k), value(v) {}
    };

private:
    Type type_ = Type::Null;
    bool boolVal_ = false;
    double numVal_ = 0.0;
    std::string strVal_;
    std::vector<JsonValue> arrVal_;
    std::vector<Field> objVal_;

    void copyFrom(const JsonValue& other) {
        type_ = other.type_;
        boolVal_ = other.boolVal_;
        numVal_ = other.numVal_;
        strVal_ = other.strVal_;
        arrVal_ = other.arrVal_;
        objVal_.clear();
        objVal_.reserve(other.objVal_.size());
        for (const auto& f : other.objVal_) {
            objVal_.emplace_back(f.key, new JsonValue(*f.value));
        }
    }

    void freeObj() {
        for (auto& f : objVal_) {
            delete f.value;
            f.value = nullptr;
        }
        objVal_.clear();
    }

public:
    JsonValue() = default;
    JsonValue(std::nullptr_t) : type_(Type::Null) {}
    JsonValue(bool b) : type_(Type::Bool), boolVal_(b) {}
    JsonValue(int n) : type_(Type::Number), numVal_(static_cast<double>(n)) {}
    JsonValue(long long n) : type_(Type::Number), numVal_(static_cast<double>(n)) {}
    JsonValue(size_t n) : type_(Type::Number), numVal_(static_cast<double>(n)) {}
    JsonValue(double n) : type_(Type::Number), numVal_(n) {}
    JsonValue(const char* s) : type_(Type::String), strVal_(s ? s : "") {}
    JsonValue(const std::string& s) : type_(Type::String), strVal_(s) {}

    JsonValue(const JsonValue& other) { copyFrom(other); }
    JsonValue(JsonValue&& other) noexcept
        : type_(other.type_), boolVal_(other.boolVal_), numVal_(other.numVal_),
          strVal_(std::move(other.strVal_)), arrVal_(std::move(other.arrVal_)),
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

    ~JsonValue() { freeObj(); }

    static JsonValue object() { JsonValue v; v.type_ = Type::Object; return v; }
    static JsonValue array() { JsonValue v; v.type_ = Type::Array; return v; }

    bool isNull() const { return type_ == Type::Null; }
    bool isBool() const { return type_ == Type::Bool; }
    bool isNumber() const { return type_ == Type::Number; }
    bool isString() const { return type_ == Type::String; }
    bool isArray() const { return type_ == Type::Array; }
    bool isObject() const { return type_ == Type::Object; }

    bool asBool(bool fb = false) const { return isBool() ? boolVal_ : fb; }
    double asDouble(double fb = 0.0) const { return isNumber() ? numVal_ : fb; }
    int asInt(int fb = 0) const { return isNumber() ? static_cast<int>(std::llround(numVal_)) : fb; }
    std::string asString(const std::string& fb = "") const { return isString() ? strVal_ : fb; }

    void push(const JsonValue& v) {
        if (type_ != Type::Array) { freeObj(); type_ = Type::Array; }
        arrVal_.push_back(v);
    }

    size_t size() const {
        if (type_ == Type::Array) return arrVal_.size();
        if (type_ == Type::Object) return objVal_.size();
        return 0;
    }

    const JsonValue& at(size_t i) const { return arrVal_.at(i); }

    bool has(const std::string& key) const {
        for (const auto& f : objVal_) if (f.key == key) return true;
        return false;
    }

    const JsonValue& get(const std::string& key) const {
        static const JsonValue nullVal;
        for (const auto& f : objVal_) if (f.key == key) return *f.value;
        return nullVal;
    }

    void set(const std::string& key, const JsonValue& v) {
        if (type_ != Type::Object) { arrVal_.clear(); type_ = Type::Object; }
        for (auto& f : objVal_) {
            if (f.key == key) { *f.value = v; return; }
        }
        objVal_.emplace_back(key, new JsonValue(v));
    }

    int getInt(const std::string& key, int fb = 0) const {
        const JsonValue& v = get(key);
        if (v.isNumber()) return v.asInt();
        if (v.isString()) { try { return std::stoi(v.asString()); } catch (...) { return fb; } }
        return fb;
    }

    double getDouble(const std::string& key, double fb = 0.0) const {
        const JsonValue& v = get(key);
        if (v.isNumber()) return v.asDouble();
        if (v.isString()) { try { return std::stod(v.asString()); } catch (...) { return fb; } }
        return fb;
    }

    std::string getString(const std::string& key, const std::string& fb = "") const {
        const JsonValue& v = get(key);
        if (v.isString()) return v.asString();
        if (v.isNumber()) {
            std::ostringstream oss;
            double d = v.asDouble();
            if (std::floor(d) == d) oss << static_cast<long long>(d);
            else oss << d;
            return oss.str();
        }
        return fb;
    }

    bool getBool(const std::string& key, bool fb = false) const {
        const JsonValue& v = get(key);
        if (v.isBool()) return v.asBool();
        if (v.isString()) return v.asString() == "true" || v.asString() == "1";
        return fb;
    }

    static std::string escape(const std::string& s) {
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
                        std::ostringstream h;
                        h << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c);
                        out += h.str();
                    } else out.push_back(static_cast<char>(c));
            }
        }
        return out;
    }

    void writeTo(std::ostream& os) const {
        switch (type_) {
            case Type::Null: os << "null"; break;
            case Type::Bool: os << (boolVal_ ? "true" : "false"); break;
            case Type::Number:
                if (std::isnan(numVal_) || std::isinf(numVal_)) os << "null";
                else if (std::fabs(numVal_) < 1e15 && std::floor(numVal_) == numVal_) os << static_cast<long long>(numVal_);
                else os << std::setprecision(10) << numVal_;
                break;
            case Type::String: os << '\"' << escape(strVal_) << '\"'; break;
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
                    os << '\"' << escape(objVal_[i].key) << "\":";
                    objVal_[i].value->writeTo(os);
                }
                os << '}';
                break;
        }
    }

    std::string stringify() const {
        std::ostringstream oss;
        writeTo(oss);
        return oss.str();
    }

    static bool tryParse(const std::string& input, JsonValue& out, std::string& error) {
        try {
            size_t pos = 0;
            skipWs(input, pos);
            if (pos >= input.size()) throw std::runtime_error("Empty JSON");
            out = parseVal(input, pos);
            skipWs(input, pos);
            if (pos != input.size()) throw std::runtime_error("Trailing characters in JSON");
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

    static JsonValue parseVal(const std::string& s, size_t& pos) {
        skipWs(s, pos);
        if (pos >= s.size()) throw std::runtime_error("Unexpected end of JSON");
        char c = s[pos];
        if (c == '{') return parseObj(s, pos);
        if (c == '[') return parseArr(s, pos);
        if (c == '\"') return JsonValue(parseStr(s, pos));
        if (s.compare(pos, 4, "true") == 0) { pos += 4; return JsonValue(true); }
        if (s.compare(pos, 5, "false") == 0) { pos += 5; return JsonValue(false); }
        if (s.compare(pos, 4, "null") == 0) { pos += 4; return JsonValue(nullptr); }
        if (c == '-' || std::isdigit(static_cast<unsigned char>(c))) return parseNum(s, pos);
        throw std::runtime_error("Invalid JSON value");
    }

    static std::string parseStr(const std::string& s, size_t& pos) {
        if (s[pos] != '\"') throw std::runtime_error("Expected string quote");
        ++pos;
        std::string out;
        while (pos < s.size()) {
            char c = s[pos++];
            if (c == '\"') return out;
            if (c == '\\') {
                if (pos >= s.size()) throw std::runtime_error("Unterminated escape");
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
                        unsigned int code = static_cast<unsigned int>(std::strtoul(s.substr(pos, 4).c_str(), nullptr, 16));
                        pos += 4;
                        if (code < 0x80) out.push_back(static_cast<char>(code));
                        else if (code < 0x800) {
                            out.push_back(static_cast<char>(0xC0 | (code >> 6)));
                            out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                        } else {
                            out.push_back(static_cast<char>(0xE0 | (code >> 12)));
                            out.push_back(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                            out.push_back(static_cast<char>(0x80 | (code & 0x3F)));
                        }
                        break;
                    }
                    default: throw std::runtime_error("Invalid escape sequence");
                }
            } else out.push_back(c);
        }
        throw std::runtime_error("Unterminated string");
    }

    static JsonValue parseNum(const std::string& s, size_t& pos) {
        size_t start = pos;
        if (s[pos] == '-') ++pos;
        while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
        if (pos < s.size() && s[pos] == '.') {
            ++pos;
            while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
        }
        if (pos < s.size() && (s[pos] == 'e' || s[pos] == 'E')) {
            ++pos;
            if (pos < s.size() && (s[pos] == '+' || s[pos] == '-')) ++pos;
            while (pos < s.size() && std::isdigit(static_cast<unsigned char>(s[pos]))) ++pos;
        }
        return JsonValue(std::strtod(s.substr(start, pos - start).c_str(), nullptr));
    }

    static JsonValue parseArr(const std::string& s, size_t& pos) {
        ++pos;
        JsonValue arr = JsonValue::array();
        skipWs(s, pos);
        if (pos < s.size() && s[pos] == ']') { ++pos; return arr; }
        while (true) {
            arr.push(parseVal(s, pos));
            skipWs(s, pos);
            if (pos >= s.size()) throw std::runtime_error("Unterminated array");
            if (s[pos] == ']') { ++pos; return arr; }
            if (s[pos] != ',') throw std::runtime_error("Expected ','");
            ++pos;
        }
    }

    static JsonValue parseObj(const std::string& s, size_t& pos) {
        ++pos;
        JsonValue obj = JsonValue::object();
        skipWs(s, pos);
        if (pos < s.size() && s[pos] == '}') { ++pos; return obj; }
        while (true) {
            skipWs(s, pos);
            if (pos >= s.size() || s[pos] != '\"') throw std::runtime_error("Expected object key");
            std::string key = parseStr(s, pos);
            skipWs(s, pos);
            if (pos >= s.size() || s[pos] != ':') throw std::runtime_error("Expected ':'");
            ++pos;
            obj.set(key, parseVal(s, pos));
            skipWs(s, pos);
            if (pos >= s.size()) throw std::runtime_error("Unterminated object");
            if (s[pos] == '}') { ++pos; return obj; }
            if (s[pos] != ',') throw std::runtime_error("Expected ','");
            ++pos;
        }
    }
};

} // namespace ads

#endif // ADS_JSON_H
