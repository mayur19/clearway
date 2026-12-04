#pragma once
#include <algorithm>
#include <cmath>
#include <limits>

namespace cw {

struct Vec3 {
  double x = 0, y = 0, z = 0;
};

inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline double dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b) {
  return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline double norm2(Vec3 a) { return dot(a, a); }
inline double length(Vec3 a) { return std::sqrt(norm2(a)); }

struct AABB {
  Vec3 lo{std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity(),
          std::numeric_limits<double>::infinity()};
  Vec3 hi{-std::numeric_limits<double>::infinity(), -std::numeric_limits<double>::infinity(),
          -std::numeric_limits<double>::infinity()};

  void add(Vec3 p) {
    lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
    hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
  }
  void add(const AABB& b) {
    add(b.lo);
    add(b.hi);
  }
  bool empty() const { return lo.x > hi.x; }
};

// Euclidean distance between two boxes, 0 when they touch or overlap.
inline double aabb_gap(const AABB& a, const AABB& b) {
  double dx = std::max(0.0, std::max(a.lo.x - b.hi.x, b.lo.x - a.hi.x));
  double dy = std::max(0.0, std::max(a.lo.y - b.hi.y, b.lo.y - a.hi.y));
  double dz = std::max(0.0, std::max(a.lo.z - b.hi.z, b.lo.z - a.hi.z));
  return std::sqrt(dx * dx + dy * dy + dz * dz);
}

// Smallest per-axis overlap of two boxes. Negative means apart on that axis.
inline double aabb_min_overlap(const AABB& a, const AABB& b) {
  double ox = std::min(a.hi.x, b.hi.x) - std::max(a.lo.x, b.lo.x);
  double oy = std::min(a.hi.y, b.hi.y) - std::max(a.lo.y, b.lo.y);
  double oz = std::min(a.hi.z, b.hi.z) - std::max(a.lo.z, b.lo.z);
  return std::min(ox, std::min(oy, oz));
}

}  // namespace cw
