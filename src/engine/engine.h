// The production clash engine: BVH broad phase, exact narrow phase on
// convex parts, parallel over 4 cores, and incremental re-checks between
// revisions. It must agree with ref/reference.h on every generated model.
#pragma once
#include <vector>

#include "model/clash.h"
#include "rules/rules.h"

namespace cw {

struct EngineOptions {
  int threads = 4;
};

std::vector<Clash> engine_check(const Model& m, const Rules& rules, const EngineOptions& opt);

// Re-check only what changed between two revisions.
std::vector<Clash> engine_recheck(const Model& before, const Model& after, const std::vector<Clash>& before_clashes,
                                  const Rules& rules, const EngineOptions& opt);

}  // namespace cw
