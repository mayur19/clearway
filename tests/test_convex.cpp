#include "check.h"
#include "geom/convex.h"
#include "model/shapes.h"

using namespace cw;

TEST(sat_depth_of_overlapping_boxes) {
  Part a = make_box({0, 0, 0}, {10, 10, 10});
  Part b = make_box({7, 2, 2}, {20, 8, 8});
  CHECK_NEAR(sat_overlap(a, b), 3.0, 1e-9);
}

TEST(sat_touching_boxes_have_zero_depth) {
  Part a = make_box({0, 0, 0}, {10, 10, 10});
  Part b = make_box({10, 0, 0}, {20, 10, 10});
  CHECK(sat_overlap(a, b) == 0.0);
}

TEST(sat_contained_box) {
  Part a = make_box({0, 0, 0}, {100, 100, 100});
  Part b = make_box({40, 45, 30}, {60, 55, 70});
  // Shortest way out is along y: 55 - 0 = 55 or 100 - 45 = 55.
  CHECK_NEAR(sat_overlap(a, b), 55.0, 1e-9);
}

TEST(sat_separated_on_a_diagonal_axis) {
  // Two boxes rotated 45 degrees apart only on an edge-edge axis would be
  // a harder case; here a prism near a box corner, apart by a clear gap.
  Part a = make_box({0, 0, 0}, {10, 10, 10});
  Part b = make_prism(2, 20, 20, 5, 0, 10);
  CHECK(sat_overlap(a, b) < 0);
  // Corner (10,10) to the circle centre (20,20) is 10*sqrt2; minus the
  // nearest 12-gon edge, which lies at r*cos(15deg) from the centre.
  double d = part_distance(a, b);
  CHECK(d > 14.142135 - 5.0 - 1e-9);
  CHECK(d < 14.142136 - 5.0 * 0.9659258 + 1e-6);
}

TEST(distance_between_boxes) {
  Part a = make_box({0, 0, 0}, {10, 10, 10});
  Part b = make_box({13, 14, 0}, {20, 20, 10});
  CHECK_NEAR(part_distance(a, b), 5.0, 1e-9);
}

TEST(point_and_segment_distances) {
  CHECK_NEAR(point_triangle_distance2({0, 0, 5}, {-1, -1, 0}, {1, -1, 0}, {0, 1, 0}), 25.0, 1e-12);
  CHECK_NEAR(point_triangle_distance2({5, 0, 0}, {-1, -1, 0}, {1, -1, 0}, {0, 1, 0}), 17.0, 1e-12);
  CHECK_NEAR(segment_segment_distance2({0, 0, 0}, {10, 0, 0}, {5, 3, -1}, {5, 3, 1}), 9.0, 1e-12);
  CHECK_NEAR(segment_segment_distance2({0, 0, 0}, {1, 0, 0}, {3, 0, 0}, {4, 0, 0}), 4.0, 1e-12);
}
