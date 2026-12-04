#include "rules/rules.h"

#include <algorithm>

#include "common/notimpl.h"

namespace cw {

void Rules::set_clearance(Category a, Category b, double mm) {
  clearance[static_cast<int>(a)][static_cast<int>(b)] = mm;
  clearance[static_cast<int>(b)][static_cast<int>(a)] = mm;
}

double Rules::max_clearance() const {
  double m = 0;
  for (const auto& row : clearance) {
    for (double v : row) m = std::max(m, v);
  }
  return m;
}

Rules default_rules() {
  Rules r;
  r.set_clearance(Category::Pipe, Category::Tray, 50);
  r.set_clearance(Category::Duct, Category::Tray, 100);
  r.set_clearance(Category::Pipe, Category::Duct, 25);
  r.set_clearance(Category::Pipe, Category::Pipe, 25);
  return r;
}

Rules load_rules_file(const std::string&) { not_implemented("CW-602", "project rule files"); }

}  // namespace cw
