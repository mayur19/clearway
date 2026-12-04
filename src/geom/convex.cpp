#include "geom/convex.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace cw {

namespace {

void add_unique_dir(std::vector<Vec3>& dirs, Vec3 d) {
  double n = length(d);
  if (n < 1e-12) return;
  d = d * (1.0 / n);
  for (const auto& e : dirs) {
    if (std::fabs(dot(e, d)) > 1.0 - 1e-12) return;
  }
  dirs.push_back(d);
}

void collect(const Part& p, std::vector<Vec3>& normals, std::vector<Vec3>& edges) {
  for (const auto& t : p.t) {
    Vec3 a = p.v[t[0]], b = p.v[t[1]], c = p.v[t[2]];
    add_unique_dir(normals, cross(b - a, c - a));
    add_unique_dir(edges, b - a);
    add_unique_dir(edges, c - b);
    add_unique_dir(edges, a - c);
  }
}

void project(const Part& p, Vec3 axis, double* lo, double* hi) {
  double mn = std::numeric_limits<double>::infinity(), mx = -mn;
  for (const auto& v : p.v) {
    double d = dot(v, axis);
    mn = std::min(mn, d);
    mx = std::max(mx, d);
  }
  *lo = mn;
  *hi = mx;
}

double clamp01(double x) { return std::min(1.0, std::max(0.0, x)); }

}  // namespace

double sat_overlap(const Part& a, const Part& b) {
  std::vector<Vec3> axes, ea, eb;
  collect(a, axes, ea);
  collect(b, axes, eb);
  for (const auto& u : ea) {
    for (const auto& w : eb) add_unique_dir(axes, cross(u, w));
  }
  double best = std::numeric_limits<double>::infinity();
  for (const auto& ax : axes) {
    double alo, ahi, blo, bhi;
    project(a, ax, &alo, &ahi);
    project(b, ax, &blo, &bhi);
    double overlap = std::min(ahi - blo, bhi - alo);
    best = std::min(best, overlap);
  }
  return best;
}

double point_triangle_distance2(Vec3 p, Vec3 a, Vec3 b, Vec3 c) {
  // Closest point on a triangle by Voronoi region, after the classic
  // textbook formulation.
  Vec3 ab = b - a, ac = c - a, ap = p - a;
  double d1 = dot(ab, ap), d2 = dot(ac, ap);
  if (d1 <= 0 && d2 <= 0) return norm2(p - a);
  Vec3 bp = p - b;
  double d3 = dot(ab, bp), d4 = dot(ac, bp);
  if (d3 >= 0 && d4 <= d3) return norm2(p - b);
  double vc = d1 * d4 - d3 * d2;
  if (vc <= 0 && d1 >= 0 && d3 <= 0) {
    double v = d1 / (d1 - d3);
    return norm2(p - (a + ab * v));
  }
  Vec3 cp = p - c;
  double d5 = dot(ab, cp), d6 = dot(ac, cp);
  if (d6 >= 0 && d5 <= d6) return norm2(p - c);
  double vb = d5 * d2 - d1 * d6;
  if (vb <= 0 && d2 >= 0 && d6 <= 0) {
    double w = d2 / (d2 - d6);
    return norm2(p - (a + ac * w));
  }
  double va = d3 * d6 - d5 * d4;
  if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) {
    double w = (d4 - d3) / ((d4 - d3) + (d5 - d6));
    return norm2(p - (b + (c - b) * w));
  }
  double denom = 1.0 / (va + vb + vc);
  double v = vb * denom, w = vc * denom;
  return norm2(p - (a + ab * v + ac * w));
}

double segment_segment_distance2(Vec3 p1, Vec3 q1, Vec3 p2, Vec3 q2) {
  Vec3 d1 = q1 - p1, d2 = q2 - p2, r = p1 - p2;
  double a = norm2(d1), e = norm2(d2), f = dot(d2, r);
  double s, t;
  const double eps = 1e-18;
  if (a <= eps && e <= eps) return norm2(r);
  if (a <= eps) {
    s = 0;
    t = clamp01(f / e);
  } else {
    double c = dot(d1, r);
    if (e <= eps) {
      t = 0;
      s = clamp01(-c / a);
    } else {
      double b = dot(d1, d2);
      double denom = a * e - b * b;
      s = denom != 0 ? clamp01((b * f - c * e) / denom) : 0;
      t = (b * s + f) / e;
      if (t < 0) {
        t = 0;
        s = clamp01(-c / a);
      } else if (t > 1) {
        t = 1;
        s = clamp01((b - c) / a);
      }
    }
  }
  return norm2((p1 + d1 * s) - (p2 + d2 * t));
}

double triangle_triangle_distance2(const Vec3* t1, const Vec3* t2) {
  double best = std::numeric_limits<double>::infinity();
  for (int i = 0; i < 3; ++i) {
    best = std::min(best, point_triangle_distance2(t1[i], t2[0], t2[1], t2[2]));
    best = std::min(best, point_triangle_distance2(t2[i], t1[0], t1[1], t1[2]));
    for (int j = 0; j < 3; ++j) {
      best = std::min(best, segment_segment_distance2(t1[i], t1[(i + 1) % 3], t2[j], t2[(j + 1) % 3]));
    }
  }
  return best;
}

double part_distance(const Part& a, const Part& b) {
  double best = std::numeric_limits<double>::infinity();
  for (const auto& ta : a.t) {
    const Vec3 A[3] = {a.v[ta[0]], a.v[ta[1]], a.v[ta[2]]};
    for (const auto& tb : b.t) {
      const Vec3 B[3] = {b.v[tb[0]], b.v[tb[1]], b.v[tb[2]]};
      best = std::min(best, triangle_triangle_distance2(A, B));
    }
  }
  return std::sqrt(best);
}

}  // namespace cw
