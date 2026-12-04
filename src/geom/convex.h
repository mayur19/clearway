// Exact, slow geometry for closed convex parts. This is the reference the
// real engine is graded against, so it favours obviously-correct over fast.
#pragma once
#include "model/element.h"

namespace cw {

// Separating-axis test over every face normal and every cross product of
// edge directions of both parts. Returns the minimum overlap over all axes:
// for convex parts that overlap, this is the penetration depth (the
// shortest move that separates them). A value <= 0 means they only touch
// or are apart.
double sat_overlap(const Part& a, const Part& b);

// Exact minimum distance between two convex parts that do not overlap,
// taken over every pair of triangles. Returns 0 if they touch.
double part_distance(const Part& a, const Part& b);

double point_triangle_distance2(Vec3 p, Vec3 a, Vec3 b, Vec3 c);
double segment_segment_distance2(Vec3 p1, Vec3 q1, Vec3 p2, Vec3 q2);
double triangle_triangle_distance2(const Vec3* t1, const Vec3* t2);

}  // namespace cw
