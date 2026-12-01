#pragma once
#include <map>
#include <string>
#include <vector>
#include <optional>
#include <cstdint>

namespace ssd::json {
struct Value {
    enum Kind { Null, Bool, Number, String, Object, Array } kind{Null};
    std::string scalar;
    std::map<std::string, Value> object;
    std::vector<Value> array;
    const Value& at(const std::string& key) const;
    const Value& at(std::size_t index) const;
    std::optional<std::string> str() const;
    std::optional<std::uint64_t> u64() const;
    std::optional<std::int64_t> i64() const;
    bool isNull() const { return kind == Null; }
};
std::optional<Value> parse(const std::string& text, std::string* error = nullptr);
}
