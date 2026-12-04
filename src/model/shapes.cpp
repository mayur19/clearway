#include "model/shapes.h"

#include <cmath>
#include <map>
#include <utility>

namespace cw {

namespace {

// cos and sin of k * 30 degrees, built from 0, 1/2 and sqrt(3)/2 only.
void unit_circle(double* c, double* s) {
  const double h = std::sqrt(3.0) / 2.0;
  const double cs[kPrismSides] = {1, h, 0.5, 0, -0.5, -h, -1, -h, -0.5, 0, 0.5, h};
  const double sn[kPrismSides] = {0, 0.5, h, 1, h, 0.5, 0, -0.5, -h, -1, -h, -0.5};
  for (int k = 0; k < kPrismSides; ++k) {
    c[k] = cs[k];
    s[k] = sn[k];
  }
}

Vec3 place(int axis, double along, double c1, double c2) {
  switch (axis) {
    case 0: return {along, c1, c2};
    case 1: return {c1, along, c2};
    default: return {c1, c2, along};
  }
}

}  // namespace

void orient_outward(Part& p) {
  Vec3 c{};
  for (const auto& v : p.v) c = c + v;
  c = c * (1.0 / static_cast<double>(p.v.size()));
  for (auto& t : p.t) {
    Vec3 a = p.v[t[0]], b = p.v[t[1]], d = p.v[t[2]];
    Vec3 n = cross(b - a, d - a);
    Vec3 m = (a + b + d) * (1.0 / 3.0);
    if (dot(n, m - c) < 0) std::swap(t[1], t[2]);
  }
}

Part make_box(Vec3 lo, Vec3 hi) {
  Part p;
  for (int i = 0; i < 8; ++i) {
    p.v.push_back({(i & 1) ? hi.x : lo.x, (i & 2) ? hi.y : lo.y, (i & 4) ? hi.z : lo.z});
  }
  // Each face as a quad of corner indices, split along one diagonal.
  const uint32_t q[6][4] = {{0, 2, 6, 4}, {1, 5, 7, 3}, {0, 4, 5, 1},
                            {2, 3, 7, 6}, {0, 1, 3, 2}, {4, 6, 7, 5}};
  for (const auto& f : q) {
    p.t.push_back({f[0], f[1], f[2]});
    p.t.push_back({f[0], f[2], f[3]});
  }
  orient_outward(p);
  return p;
}

Part make_prism(int axis, double c1, double c2, double r, double a0, double a1) {
  double c[kPrismSides], s[kPrismSides];
  unit_circle(c, s);
  Part p;
  for (int ring = 0; ring < 2; ++ring) {
    double along = ring == 0 ? a0 : a1;
    for (int k = 0; k < kPrismSides; ++k) p.v.push_back(place(axis, along, c1 + r * c[k], c2 + r * s[k]));
  }
  const uint32_t n = kPrismSides;
  for (uint32_t k = 0; k < n; ++k) {
    uint32_t k1 = (k + 1) % n;
    p.t.push_back({k, k1, n + k1});
    p.t.push_back({k, n + k1, n + k});
  }
  for (uint32_t k = 1; k + 1 < n; ++k) {
    p.t.push_back({0, k, k + 1});
    p.t.push_back({n, n + k, n + k + 1});
  }
  orient_outward(p);
  return p;
}

double signed_volume(const Part& p) {
  double v = 0;
  for (const auto& t : p.t) v += dot(p.v[t[0]], cross(p.v[t[1]], p.v[t[2]]));
  return v / 6.0;
}

bool is_closed(const Part& p) {
  // Every directed edge must appear exactly once and its reverse exactly once.
  std::map<std::pair<uint32_t, uint32_t>, int> edges;
  for (const auto& t : p.t) {
    for (int i = 0; i < 3; ++i) edges[{t[i], t[(i + 1) % 3]}]++;
  }
  for (const auto& [e, n] : edges) {
    if (n != 1) return false;
    auto it = edges.find({e.second, e.first});
    if (it == edges.end() || it->second != 1) return false;
  }
  return true;
}

}  // namespace cw
