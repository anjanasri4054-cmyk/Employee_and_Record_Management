#ifndef ADS_EMPLOYEE_H
#define ADS_EMPLOYEE_H

#include <cctype>
#include <string>
#include "Json.h"

namespace ads {

// Core Employee Record for Project 18:
// Primary key across AVL Tree, Red-Black Tree, BST, and Hash Table is `id`.
struct Employee {
    int id = 0;
    std::string name;
    std::string department;
    std::string designation;
    double salary = 0.0;
    int age = 0;
    double experience = 0.0;

    Employee() = default;
    Employee(int id_, const std::string& name_, const std::string& dept_,
             const std::string& desig_, double salary_, int age_, double exp_)
        : id(id_), name(name_), department(dept_), designation(desig_),
          salary(salary_), age(age_), experience(exp_) {}

    static std::string trim(const std::string& s) {
        size_t a = 0;
        while (a < s.size() && std::isspace(static_cast<unsigned char>(s[a]))) ++a;
        size_t b = s.size();
        while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1]))) --b;
        return s.substr(a, b - a);
    }

    // Strict validation enforcing all Project 18 record rules
    bool validate(std::string& error) const {
        if (id <= 0) {
            error = "Employee ID must be a positive integer.";
            return false;
        }
        if (trim(name).empty()) {
            error = "Employee name is required.";
            return false;
        }
        if (trim(department).empty()) {
            error = "Department is required.";
            return false;
        }
        if (trim(designation).empty()) {
            error = "Designation is required.";
            return false;
        }
        if (salary < 0.0 || salary > 1e9) {
            error = "Salary cannot be negative and must be realistic.";
            return false;
        }
        if (age < 18 || age > 75) {
            error = "Age must be between 18 and 75.";
            return false;
        }
        if (experience < 0.0 || experience > static_cast<double>(age - 16)) {
            error = "Experience must be non-negative and consistent with age (at most age - 16 years).";
            return false;
        }
        return true;
    }

    JsonValue toJson() const {
        JsonValue obj = JsonValue::object();
        obj.set("id", id);
        obj.set("name", name);
        obj.set("department", department);
        obj.set("designation", designation);
        obj.set("salary", salary);
        obj.set("age", age);
        obj.set("experience", experience);
        return obj;
    }

    static Employee fromJson(const JsonValue& j) {
        Employee e;
        e.id = j.getInt("id", 0);
        e.name = trim(j.getString("name", ""));
        e.department = trim(j.getString("department", ""));
        e.designation = trim(j.getString("designation", ""));
        e.salary = j.getDouble("salary", -1.0);
        e.age = j.getInt("age", 0);
        e.experience = j.getDouble("experience", -1.0);
        return e;
    }
};

} // namespace ads

#endif // ADS_EMPLOYEE_H
