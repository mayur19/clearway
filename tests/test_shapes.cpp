#include "check.h"
#include "model/shapes.h"

using namespace cw;

TEST(box_is_closed_and_outward) {
  Part p = make_box({0, 0, 0}, {2, 3, 4});
  CHECK(p.v.size() == 8);
  CHECK(p.t.size() == 12);
  CHECK(is_closed(p));
  CHECK_NEAR(signed_volume(p), 24.0, 1e-9);
}

TEST(prism_is_closed_and_outward) {
  for (int axis = 0; axis < 3; ++axis) {
    Part p = make_prism(axis, 10, 20, 5, 0, 100);
    CHECK(p.v.size() == 24);
    CHECK(p.t.size() == 44);
    CHECK(is_closed(p));
    // A regular 12-gon of circumradius r has area 3 r^2.
    CHECK_NEAR(signed_volume(p), 3.0 * 25.0 * 100.0, 1e-6);
  }
}

TEST(prism_reaches_radius_exactly) {
  Part p = make_prism(0, 100, 200, 25, 0, 10);
  AABB b = p.bounds();
  CHECK(b.lo.y == 75);
  CHECK(b.hi.y == 125);
  CHECK(b.lo.z == 175);
  CHECK(b.hi.z == 225);
}

TEST(category_names_round_trip) {
  for (int i = 0; i < kCategoryCount; ++i) {
    Category c;
    REQUIRE(parse_category(category_name(static_cast<Category>(i)), &c));
    CHECK(static_cast<int>(c) == i);
  }
  Guid g{0x0123456789abcdefull, 0xfedcba9876543210ull}, h;
  REQUIRE(Guid::parse(g.hex(), &h));
  CHECK(g == h);
  CHECK(!Guid::parse("xyz", &h));
}
