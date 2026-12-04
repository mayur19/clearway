// The in-memory building model. An element is one physical object (a beam,
// a pipe segment, a cable tray run) made of one or more closed convex parts.
// Non-convex objects such as a U-shaped tray are stored as several convex
// parts, which is what the reference clash test relies on (docs/SPEC.md §3).
#pragma once
#include <array>
#include <compare>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "common/vec.h"

namespace cw {

enum class Category : uint8_t { Slab = 0, Column, Beam, Wall, Duct, Pipe, Tray, Hanger };
constexpr int kCategoryCount = 8;

const char* category_name(Category c);
bool parse_category(std::string_view s, Category* out);

struct Guid {
  uint64_t hi = 0, lo = 0;
  std::string hex() const;
  static bool parse(std::string_view s, Guid* out);
  auto operator<=>(const Guid&) const = default;
};

struct Part {
  std::vector<Vec3> v;
  std::vector<std::array<uint32_t, 3>> t;
  AABB bounds() const;
};

struct Element {
  Guid guid;
  Category cat = Category::Slab;
  uint32_t system = 0;  // 0 = structure; services carry their system number
  std::vector<Part> parts;

  AABB bounds() const;
  size_t triangles() const;
};

struct Model {
  std::vector<Element> elements;
  size_t triangles() const;
};

}  // namespace cw
