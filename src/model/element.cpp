#include "model/element.h"

#include <cstdio>

namespace cw {

namespace {
constexpr const char* kNames[kCategoryCount] = {"slab", "column", "beam", "wall",
                                                "duct", "pipe",   "tray", "hanger"};

int hexval(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}
}  // namespace

const char* category_name(Category c) {
  auto i = static_cast<int>(c);
  return i >= 0 && i < kCategoryCount ? kNames[i] : "?";
}

bool parse_category(std::string_view s, Category* out) {
  for (int i = 0; i < kCategoryCount; ++i) {
    if (s == kNames[i]) {
      *out = static_cast<Category>(i);
      return true;
    }
  }
  return false;
}

std::string Guid::hex() const {
  char buf[33];
  std::snprintf(buf, sizeof buf, "%016llx%016llx", static_cast<unsigned long long>(hi),
                static_cast<unsigned long long>(lo));
  return buf;
}

bool Guid::parse(std::string_view s, Guid* out) {
  if (s.size() != 32) return false;
  uint64_t parts[2] = {0, 0};
  for (size_t i = 0; i < 32; ++i) {
    int v = hexval(s[i]);
    if (v < 0) return false;
    parts[i / 16] = (parts[i / 16] << 4) | static_cast<uint64_t>(v);
  }
  out->hi = parts[0];
  out->lo = parts[1];
  return true;
}

AABB Part::bounds() const {
  AABB b;
  for (const auto& p : v) b.add(p);
  return b;
}

AABB Element::bounds() const {
  AABB b;
  for (const auto& p : parts) b.add(p.bounds());
  return b;
}

size_t Element::triangles() const {
  size_t n = 0;
  for (const auto& p : parts) n += p.t.size();
  return n;
}

size_t Model::triangles() const {
  size_t n = 0;
  for (const auto& e : elements) n += e.triangles();
  return n;
}

}  // namespace cw
