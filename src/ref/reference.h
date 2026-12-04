// The reference clash checker: every pair of elements whose boxes come
// close enough to matter, tested part by part with the exact convex
// routines. Correct by construction and far too slow for full scale; the
// tools refuse to run it above the "medium" profile.
#pragma once
#include <vector>

#include "model/clash.h"
#include "rules/rules.h"

namespace cw {

// Classify one pair. Returns false when there is no clash.
bool reference_pair(const Element& a, const Element& b, const Rules& rules, Clash* out);

std::vector<Clash> reference_check(const Model& m, const Rules& rules);

}  // namespace cw
