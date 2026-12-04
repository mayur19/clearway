#pragma once
#include <string_view>

#include "model/element.h"

namespace cw {

enum class ClashKind : uint8_t { Hard = 0, Clearance = 1 };

inline const char* clash_kind_name(ClashKind k) { return k == ClashKind::Hard ? "hard" : "clearance"; }
inline bool parse_clash_kind(std::string_view s, ClashKind* out) {
  if (s == "hard") *out = ClashKind::Hard;
  else if (s == "clearance") *out = ClashKind::Clearance;
  else return false;
  return true;
}

// A clash between two elements. a < b always, so a pair has one spelling.
struct Clash {
  Guid a, b;
  ClashKind kind = ClashKind::Hard;
  double value = 0;  // penetration depth for hard clashes, distance for clearance clashes (mm)
};

inline void order_pair(Guid& a, Guid& b) {
  if (b < a) std::swap(a, b);
}

}  // namespace cw
