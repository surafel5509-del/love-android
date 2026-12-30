// LOVE3D — minimal JSON parser (no external dependencies).
// Zlib license.
#pragma once

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace love3d
{
namespace json
{

class Value;
using Array = std::vector<Value>;
using Object = std::map<std::string, Value>;

enum class Type
{
    NUL,
    BOOL,
    NUMBER,
    STRING,
    ARRAY,
    OBJECT,
};

class Value
{
public:
    Value();                          // NUL
    Value(bool b);
    Value(double n);
    Value(const char *s);
    Value(std::string s);
    Value(Array a);
    Value(Object o);

    Type type() const { return type_; }
    bool isNull() const { return type_ == Type::NUL; }
    bool isBool() const { return type_ == Type::BOOL; }
    bool isNumber() const { return type_ == Type::NUMBER; }
    bool isString() const { return type_ == Type::STRING; }
    bool isArray() const { return type_ == Type::ARRAY; }
    bool isObject() const { return type_ == Type::OBJECT; }

    bool asBool(bool def = false) const;
    double asNumber(double def = 0) const;
    const std::string &asString(const std::string &def = "") const;
    const Array &asArray() const;
    const Object &asObject() const;

    // Convenience lookups.
    bool has(const std::string &key) const;
    const Value &operator[](const std::string &key) const; // object lookup (NUL if absent)
    const Value &at(size_t i) const;                       // array lookup (NUL if OOB)

private:
    Type type_ = Type::NUL;
    bool bool_ = false;
    double num_ = 0;
    std::string str_;
    Array arr_;
    Object obj_;
};

// Parse a JSON document. Returns true on success. On failure, `error` is filled.
bool parse(const std::string &text, Value &out, std::string &error);

} // namespace json
} // namespace love3d
