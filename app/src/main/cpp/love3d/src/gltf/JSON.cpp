// LOVE3D — JSON parser implementation.
// Zlib license.
#include "love3d/gltf/JSON.h"

#include <cmath>
#include <cstdlib>
#include <sstream>

namespace love3d
{
namespace json
{

Value::Value() = default;
Value::Value(bool b) : type_(Type::BOOL), bool_(b) {}
Value::Value(double n) : type_(Type::NUMBER), num_(n) {}
Value::Value(const char *s) : type_(Type::STRING), str_(s) {}
Value::Value(std::string s) : type_(Type::STRING), str_(std::move(s)) {}
Value::Value(Array a) : type_(Type::ARRAY), arr_(std::move(a)) {}
Value::Value(Object o) : type_(Type::OBJECT), obj_(std::move(o)) {}

bool Value::asBool(bool def) const
{
    if (type_ == Type::BOOL) return bool_;
    return def;
}
double Value::asNumber(double def) const
{
    if (type_ == Type::NUMBER) return num_;
    return def;
}
const std::string &Value::asString(const std::string &def) const
{
    if (type_ == Type::STRING) return str_;
    static const std::string empty;
    return empty;
}
const Array &Value::asArray() const
{
    static const Array empty;
    if (type_ == Type::ARRAY) return arr_;
    return empty;
}
const Object &Value::asObject() const
{
    static const Object empty;
    if (type_ == Type::OBJECT) return obj_;
    return empty;
}

bool Value::has(const std::string &key) const
{
    if (type_ != Type::OBJECT) return false;
    return obj_.find(key) != obj_.end();
}

const Value &Value::operator[](const std::string &key) const
{
    static const Value nullVal;
    if (type_ != Type::OBJECT) return nullVal;
    auto it = obj_.find(key);
    if (it == obj_.end()) return nullVal;
    return it->second;
}

const Value &Value::at(size_t i) const
{
    static const Value nullVal;
    if (type_ != Type::ARRAY || i >= arr_.size()) return nullVal;
    return arr_[i];
}

namespace
{
struct Parser
{
    const std::string &s;
    size_t i = 0;
    std::string &error;

    explicit Parser(const std::string &str, std::string &err)
        : s(str), error(err) {}

    void skipWhite()
    {
        while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r'))
            ++i;
    }

    bool fail(const std::string &msg)
    {
        error = msg + " at offset " + std::to_string(i);
        return false;
    }

    bool parseValue(Value &out)
    {
        skipWhite();
        if (i >= s.size()) return fail("unexpected end of input");
        char c = s[i];
        if (c == '{') return parseObject(out);
        if (c == '[') return parseArray(out);
        if (c == '"') { std::string str; if (!parseString(str)) return false; out = Value(str); return true; }
        if (c == 't' || c == 'f') return parseBool(out);
        if (c == 'n') return parseNull(out);
        if (c == '-' || (c >= '0' && c <= '9')) return parseNumber(out);
        return fail("unexpected character");
    }

    bool parseObject(Value &out)
    {
        Object obj;
        ++i; // {
        skipWhite();
        if (i < s.size() && s[i] == '}') { ++i; out = Value(std::move(obj)); return true; }
        while (i < s.size())
        {
            skipWhite();
            std::string key;
            if (!parseString(key)) return false;
            skipWhite();
            if (i >= s.size() || s[i] != ':') return fail("expected ':'");
            ++i;
            Value v;
            if (!parseValue(v)) return false;
            obj[key] = std::move(v);
            skipWhite();
            if (i < s.size() && s[i] == ',') { ++i; continue; }
            if (i < s.size() && s[i] == '}') { ++i; out = Value(std::move(obj)); return true; }
            return fail("expected ',' or '}'");
        }
        return fail("unterminated object");
    }

    bool parseArray(Value &out)
    {
        Array arr;
        ++i; // [
        skipWhite();
        if (i < s.size() && s[i] == ']') { ++i; out = Value(std::move(arr)); return true; }
        while (i < s.size())
        {
            Value v;
            if (!parseValue(v)) return false;
            arr.push_back(std::move(v));
            skipWhite();
            if (i < s.size() && s[i] == ',') { ++i; continue; }
            if (i < s.size() && s[i] == ']') { ++i; out = Value(std::move(arr)); return true; }
            return fail("expected ',' or ']'");
        }
        return fail("unterminated array");
    }

    bool parseString(std::string &out)
    {
        if (i >= s.size() || s[i] != '"') return fail("expected string");
        ++i;
        out.clear();
        while (i < s.size() && s[i] != '"')
        {
            char c = s[i];
            if (c == '\\')
            {
                ++i;
                if (i >= s.size()) return fail("bad escape");
                char e = s[i];
                switch (e)
                {
                    case '"': out += '"'; break;
                    case '\\': out += '\\'; break;
                    case '/': out += '/'; break;
                    case 'b': out += '\b'; break;
                    case 'f': out += '\f'; break;
                    case 'n': out += '\n'; break;
                    case 'r': out += '\r'; break;
                    case 't': out += '\t'; break;
                    case 'u':
                    {
                        if (i + 4 >= s.size()) return fail("bad unicode escape");
                        unsigned cp = std::stoul(s.substr(i + 1, 4), nullptr, 16);
                        i += 4;
                        // Encode as UTF-8 (basic; assumes BMP for simplicity).
                        if (cp < 0x80) out += (char)cp;
                        else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 0x3F)); }
                        else { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 0x3F)); out += (char)(0x80 | (cp & 0x3F)); }
                        continue;
                    }
                    default: return fail("unknown escape");
                }
                ++i;
            }
            else
            {
                out += c;
                ++i;
            }
        }
        if (i >= s.size()) return fail("unterminated string");
        ++i; // closing quote
        return true;
    }

    bool parseBool(Value &out)
    {
        if (s.compare(i, 4, "true") == 0) { i += 4; out = Value(true); return true; }
        if (s.compare(i, 5, "false") == 0) { i += 5; out = Value(false); return true; }
        return fail("invalid literal");
    }

    bool parseNull(Value &out)
    {
        if (s.compare(i, 4, "null") == 0) { i += 4; out = Value(); return true; }
        return fail("invalid literal");
    }

    bool parseNumber(Value &out)
    {
        size_t start = i;
        if (i < s.size() && s[i] == '-') ++i;
        while (i < s.size() && ((s[i] >= '0' && s[i] <= '9') || s[i] == '.' ||
               s[i] == 'e' || s[i] == 'E' || s[i] == '+' || s[i] == '-'))
            ++i;
        out = Value(std::stod(s.substr(start, i - start)));
        return true;
    }
};
} // namespace

bool parse(const std::string &text, Value &out, std::string &error)
{
    error.clear();
    Parser p(text, error);
    if (!p.parseValue(out))
        return false;
    p.skipWhite();
    if (p.i != text.size())
    {
        error = "trailing characters at offset " + std::to_string(p.i);
        return false;
    }
    return true;
}

} // namespace json
} // namespace love3d
