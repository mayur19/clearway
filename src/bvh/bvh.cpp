#include "bvh/bvh.h"

#include "common/notimpl.h"

namespace cw {

Bvh Bvh::build(const Model&, int) { not_implemented("CW-401", "BVH build"); }

std::vector<std::pair<uint32_t, uint32_t>> Bvh::candidate_pairs(double) const {
  not_implemented("CW-404", "BVH pair traversal");
}

}  // namespace cw
