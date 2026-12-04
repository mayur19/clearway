// Bounding volume hierarchy over element parts, built in parallel and kept
// on disk-friendly flat arrays so the 50 million triangle model fits in
// memory. Not built yet.
#pragma once
#include <cstdint>
#include <vector>

#include "model/element.h"

namespace cw {

struct BvhNode {
  AABB box;
  uint32_t first = 0, count = 0;  // leaf range, or child index when count == 0
};

class Bvh {
 public:
  static Bvh build(const Model& m, int threads);
  // Pairs of element indices whose boxes are within `reach` of each other.
  std::vector<std::pair<uint32_t, uint32_t>> candidate_pairs(double reach) const;

 private:
  std::vector<BvhNode> nodes_;
  std::vector<uint32_t> items_;
};

}  // namespace cw
