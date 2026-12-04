// A small JSON reader for config files such as bench/budgets.json, plus a
// string escaper for writers. Not a general-purpose library.
#pragma once
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace cw::json {

struct Value {
  enum class Kind { Null, Bool, Number, String, Array, Object } kind = Kind::Null;
  bool b = false;
  double num = 0;
  std::string str;
  std::vector<Value> arr;
  std::map<std::string, Value> obj;

  const Value& at(const std::string& key) const;
  bool has(const std::string& key) const { return kind == Kind::Object && obj.count(key) != 0; }
  std::string string_or(const std::string& key, const std::string& fallback) const;
  double number_or(const std::string& key, double fallback) const;
};

struct ParseError : std::runtime_error {
  using std::runtime_error::runtime_error;
};

Value parse(const std::string& text);
Value parse_file(const std::string& path);
std::string escape(const std::string& s);

}  // namespace cw::json
