#ifndef EMPLOYEE_HPP
#define EMPLOYEE_HPP

#include <algorithm>
#include <cctype>
#include <sstream>
#include <string>
#include "dynamic_array.hpp"
#include "json.hpp"

struct Employee {
    int id;
    std::string name;
    std::string department;
    std::string role;
    double salary;
    double experience;
    double performanceScore;
    std::string joiningDate;

    Employee()
        : id(0), salary(0.0), experience(0.0), performanceScore(0.0) {}

    Employee(int id_, const std::string& name_, const std::string& dept_,
             const std::string& role_, double sal_, double exp_,
             double perf_, const std::string& join_)
        : id(id_), name(name_), department(dept_), role(role_),
          salary(sal_), experience(exp_), performanceScore(perf_), joiningDate(join_) {}

    static std::string trim(const std::string& s) {
        size_t a = 0;
        while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
        size_t b = s.size();
        while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
        return s.substr(a, b - a);
    }

    static bool isValidDate(const std::string& d) {
        if (d.size() != 10) return false;
        if (d[4] != '-' || d[7] != '-') return false;
        for (size_t i = 0; i < 10; ++i) {
            if (i == 4 || i == 7) continue;
            if (!std::isdigit(static_cast<unsigned char>(d[i]))) return false;
        }
        int m = std::stoi(d.substr(5, 2));
        int day = std::stoi(d.substr(8, 2));
        return m >= 1 && m <= 12 && day >= 1 && day <= 31;
    }

    bool validate(std::string& error) const {
        if (id <= 0) { error = "Employee ID must be a positive integer."; return false; }
        if (trim(name).empty()) { error = "Employee name is required."; return false; }
        if (trim(department).empty()) { error = "Department is required."; return false; }
        if (trim(role).empty()) { error = "Job role is required."; return false; }
        if (salary < 0.0 || salary > 100000000.0) { error = "Salary must be between 0 and 100,000,000."; return false; }
        if (experience < 0.0 || experience > 60.0) { error = "Experience must be between 0 and 60 years."; return false; }
        if (performanceScore < 0.0 || performanceScore > 100.0) { error = "Performance score must be between 0 and 100."; return false; }
        if (!isValidDate(joiningDate)) { error = "Joining date must be in YYYY-MM-DD format."; return false; }
        return true;
    }

    JsonValue toJson() const {
        JsonValue obj = JsonValue::object();
        obj.set("id", id);
        obj.set("name", name);
        obj.set("department", department);
        obj.set("role", role);
        obj.set("salary", salary);
        obj.set("experience", experience);
        obj.set("performanceScore", performanceScore);
        obj.set("joiningDate", joiningDate);
        return obj;
    }

    static Employee fromJson(const JsonValue& j) {
        Employee e;
        e.id = j.getInt("id", 0);
        e.name = trim(j.getString("name", ""));
        e.department = trim(j.getString("department", ""));
        e.role = trim(j.getString("role", ""));
        e.salary = j.getDouble("salary", 0.0);
        e.experience = j.getDouble("experience", 0.0);
        e.performanceScore = j.getDouble("performanceScore", 0.0);
        e.joiningDate = trim(j.getString("joiningDate", ""));
        return e;
    }

    static std::string escapeCsvField(const std::string& field) {
        bool needsQuote = false;
        for (char c : field) {
            if (c == ',' || c == '\"' || c == '\n' || c == '\r') { needsQuote = true; break; }
        }
        if (!needsQuote) return field;
        std::string out = "\"";
        for (char c : field) {
            if (c == '\"') out += "\"\"";
            else out.push_back(c);
        }
        out.push_back('\"');
        return out;
    }

    std::string toCsvRow() const {
        std::ostringstream oss;
        oss << id << ','
            << escapeCsvField(name) << ','
            << escapeCsvField(department) << ','
            << escapeCsvField(role) << ','
            << salary << ','
            << experience << ','
            << performanceScore << ','
            << escapeCsvField(joiningDate);
        return oss.str();
    }

    static DynamicArray<std::string> splitCsvLine(const std::string& line) {
        DynamicArray<std::string> cols;
        std::string cur;
        bool inQuotes = false;
        for (size_t i = 0; i < line.size(); ++i) {
            char c = line[i];
            if (inQuotes) {
                if (c == '\"') {
                    if (i + 1 < line.size() && line[i + 1] == '\"') {
                        cur.push_back('\"');
                        ++i;
                    } else {
                        inQuotes = false;
                    }
                } else {
                    cur.push_back(c);
                }
            } else {
                if (c == '\"') {
                    inQuotes = true;
                } else if (c == ',') {
                    cols.pushBack(cur);
                    cur.clear();
                } else if (c != '\r') {
                    cur.push_back(c);
                }
            }
        }
        cols.pushBack(cur);
        return cols;
    }

    static bool fromCsvRow(const std::string& line, Employee& out, std::string& error) {
        DynamicArray<std::string> cols = splitCsvLine(line);
        if (cols.size() < 8) {
            error = "CSV row has fewer than 8 columns.";
            return false;
        }
        try {
            out.id = std::stoi(trim(cols[0]));
            out.name = trim(cols[1]);
            out.department = trim(cols[2]);
            out.role = trim(cols[3]);
            out.salary = std::stod(trim(cols[4]));
            out.experience = std::stod(trim(cols[5]));
            out.performanceScore = std::stod(trim(cols[6]));
            out.joiningDate = trim(cols[7]);
        } catch (...) {
            error = "Failed to parse numeric field in CSV row.";
            return false;
        }
        return out.validate(error);
    }
};

#endif // EMPLOYEE_HPP
