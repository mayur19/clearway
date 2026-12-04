#include "ref/reference.h"

#include <algorithm>
#include <limits>
#include <numeric>

#include "geom/convex.h"

namespace cw {

bool reference_pair(const Element& a, const Element& b, const Rules& rules, Clash* out) {
  const AABB ba = a.bounds(), bb = b.bounds();
  // Hard clash: some pair of convex parts overlaps by more than the
  // tolerance. If the boxes overlap by no more than the tolerance on some
  // axis, sliding that far separates them, so no part pair can exceed it.
  if (aabb_min_overlap(ba, bb) > rules.hard_tolerance) {
    double depth = -std::numeric_limits<double>::infinity();
    for (const auto& pa : a.parts) {
      for (const auto& pb : b.parts) {
        if (aabb_min_overlap(pa.bounds(), pb.bounds()) <= rules.hard_tolerance) continue;
        depth = std::max(depth, sat_overlap(pa, pb));
      }
    }
    if (depth > rules.hard_tolerance) {
      *out = {a.guid, b.guid, ClashKind::Hard, depth};
      order_pair(out->a, out->b);
      return true;
    }
  }
  // Clearance clash: elements of different systems closer than the rule
  // for their categories (strictly less).
  const double need = rules.clearance_for(a.cat, b.cat);
  if (need <= 0 || a.system == b.system) return false;
  if (aabb_gap(ba, bb) >= need) return false;
  double dist = std::numeric_limits<double>::infinity();
  for (const auto& pa : a.parts) {
    for (const auto& pb : b.parts) {
      if (aabb_gap(pa.bounds(), pb.bounds()) >= std::min(need, dist)) continue;
      double d = sat_overlap(pa, pb) >= 0 ? 0.0 : part_distance(pa, pb);
      dist = std::min(dist, d);
    }
  }
  if (dist < need) {
    *out = {a.guid, b.guid, ClashKind::Clearance, dist};
    order_pair(out->a, out->b);
    return true;
  }
  return false;
}

std::vector<Clash> reference_check(const Model& m, const Rules& rules) {
  const size_t n = m.elements.size();
  std::vector<AABB> boxes(n);
  for (size_t i = 0; i < n; ++i) boxes[i] = m.elements[i].bounds();
  std::vector<size_t> order(n);
  std::iota(order.begin(), order.end(), 0);
  std::sort(order.begin(), order.end(), [&](size_t x, size_t y) { return boxes[x].lo.x < boxes[y].lo.x; });
  const double reach = std::max(rules.max_clearance(), rules.hard_tolerance);
  std::vector<Clash> out;
  for (size_t ii = 0; ii < n; ++ii) {
    const size_t i = order[ii];
    for (size_t jj = ii + 1; jj < n; ++jj) {
      const size_t j = order[jj];
      if (boxes[j].lo.x > boxes[i].hi.x + reach) break;
      if (aabb_gap(boxes[i], boxes[j]) >= reach) continue;
      Clash c;
      if (reference_pair(m.elements[i], m.elements[j], rules, &c)) out.push_back(c);
    }
  }
  std::sort(out.begin(), out.end(), [](const Clash& x, const Clash& y) {
    return x.a != y.a ? x.a < y.a : x.b < y.b;
  });
  return out;
}

}  // namespace cw
