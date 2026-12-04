// Clash rules: the hard-clash tolerance and the clearance each pair of
// categories needs. The defaults are fixed in docs/SPEC.md §2 and are what
// the generator's ground truth is built against.
#pragma once
#include <array>
#include <string>

#include "model/element.h"

namespace cw {

struct Rules {
  double hard_tolerance = 1.0;  // mm; overlap must be strictly greater to count
  std::array<std::array<double, kCategoryCount>, kCategoryCount> clearance{};  // mm, 0 = no rule

  double clearance_for(Category a, Category b) const {
    return clearance[static_cast<int>(a)][static_cast<int>(b)];
  }
  void set_clearance(Category a, Category b, double mm);
  double max_clearance() const;
};

Rules default_rules();

// Project rule files (per-discipline tolerances, exclusions, element-level
// overrides). Not built yet.
Rules load_rules_file(const std::string& path);

}  // namespace cw
