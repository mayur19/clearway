// Closed convex parts used by the generator: boxes and 12-sided prisms.
// Vertex positions use only exact constants and a correctly rounded square
// root, so the same input gives the same bits on every platform.
#pragma once
#include "model/element.h"

namespace cw {

constexpr int kPrismSides = 12;

Part make_box(Vec3 lo, Vec3 hi);

// A 12-sided prism along `axis` (0 = x, 1 = y, 2 = z) between a0 and a1.
// (c1, c2) is the centre in the other two axes, in x-y-z order. Vertices sit
// on the circle of radius r, with one vertex at each of the four extremes.
Part make_prism(int axis, double c1, double c2, double r, double a0, double a1);

// Flip triangles so their normals point away from the part's centroid.
// Only valid for convex parts.
void orient_outward(Part& p);

double signed_volume(const Part& p);
bool is_closed(const Part& p);

}  // namespace cw
